/*
 * File: src/buzzer.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * TIM1 clock: APB2 = 100 MHz
 * PSC = 99 -> 100 MHz / (99 + 1) = 1 MHz (1 us resolution)
 * PWM Mode 1 on CH1 (PA8, AF1) with 50% duty cycle for passive piezo buzzer.
 */

#include <stdint.h>
#include "stm32f4xx.h"
#include "buzzer.h"

typedef struct {
    uint16_t freq_hz;
    uint16_t duration_ms;
} Note_t;

typedef struct {
    const Note_t *notes;
    uint8_t       priority;
} SfxDef_t;

static const Note_t SFX_SEQ_MOVE[]       = { {660U, 15U}, {0U, 0U} };
static const Note_t SFX_SEQ_ROTATE[]     = { {880U, 18U}, {1175U, 22U}, {0U, 0U} };
static const Note_t SFX_SEQ_HOLD[]       = { {523U, 22U}, {784U, 30U}, {0U, 0U} };
static const Note_t SFX_SEQ_HARD_DROP[]  = { {240U, 22U}, {150U, 32U}, {0U, 0U} };
static const Note_t SFX_SEQ_LOCK[]       = { {330U, 18U}, {0U, 0U} };
static const Note_t SFX_SEQ_START[]      = { {523U, 55U}, {659U, 55U}, {784U, 55U}, {1047U, 90U}, {0U, 0U} };
static const Note_t SFX_SEQ_LINE_CLEAR[] = { {523U, 45U}, {659U, 45U}, {784U, 45U}, {1047U, 85U}, {0U, 0U} };
static const Note_t SFX_SEQ_TETRIS[]     = { {523U, 45U}, {659U, 45U}, {784U, 45U}, {1047U, 50U}, {1319U, 50U}, {1568U, 120U}, {0U, 0U} };
static const Note_t SFX_SEQ_LEVEL_UP[]   = { {784U, 45U}, {988U, 45U}, {1175U, 45U}, {1568U, 100U}, {0U, 0U} };
static const Note_t SFX_SEQ_GAMEOVER[]   = { {440U, 90U}, {392U, 90U}, {349U, 90U}, {330U, 90U}, {262U, 180U}, {0U, 0U} };

static const SfxDef_t s_sfx_table[] = {
    [SFX_NONE]       = { 0,                  0U },
    [SFX_MOVE]       = { SFX_SEQ_MOVE,       0U },
    [SFX_ROTATE]     = { SFX_SEQ_ROTATE,     0U },
    [SFX_HOLD]       = { SFX_SEQ_HOLD,       0U },
    [SFX_HARD_DROP]  = { SFX_SEQ_HARD_DROP,  0U },
    [SFX_LOCK]       = { SFX_SEQ_LOCK,       0U },
    [SFX_START]      = { SFX_SEQ_START,      1U },
    [SFX_LINE_CLEAR] = { SFX_SEQ_LINE_CLEAR, 1U },
    [SFX_TETRIS]     = { SFX_SEQ_TETRIS,     1U },
    [SFX_LEVEL_UP]   = { SFX_SEQ_LEVEL_UP,   1U },
    [SFX_GAMEOVER]   = { SFX_SEQ_GAMEOVER,   1U },
};

static const Note_t *volatile s_active_seq = 0;
static volatile uint8_t       s_active_prio = 0U;
static volatile uint16_t      s_note_idx = 0U;
static volatile uint16_t      s_remaining_ms = 0U;

static void buzzer_set_freq(uint16_t freq_hz) {
    if (freq_hz == 0U) {
        TIM1->CCR1 = 0U;
        return;
    }
    uint32_t period = 1000000UL / (uint32_t)freq_hz;
    if (period < 2UL) {
        period = 2UL;
    } else if (period > 65536UL) {
        period = 65536UL;
    }
    TIM1->ARR  = (uint16_t)(period - 1U);
    TIM1->CCR1 = (uint16_t)(period / 2U); /* 50% duty cycle */
    TIM1->EGR  = TIM_EGR_UG;              /* Load ARR & CCR1 immediately */
}

void Buzzer_Init(void) {
    /* Enable TIM1 clock on APB2 (100 MHz) */
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    TIM1->CR1   = 0U;
    TIM1->PSC   = 99U;   /* 100 MHz / 100 = 1 MHz tick */
    TIM1->ARR   = 999U;
    TIM1->CCR1  = 0U;    /* Silent initially */
    /* PWM Mode 1 on CH1 (OC1M = 110b), preload enabled */
    TIM1->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE;
    /* Enable CH1 output */
    TIM1->CCER  = TIM_CCER_CC1E;
    /* Main Output Enable required for Advanced Timer TIM1 */
    TIM1->BDTR  = TIM_BDTR_MOE;
    TIM1->EGR   = TIM_EGR_UG;
    TIM1->CR1   = TIM_CR1_ARPE | TIM_CR1_CEN;

    s_active_seq = 0;
    s_active_prio = 0U;
    s_note_idx = 0U;
    s_remaining_ms = 0U;
}

void Buzzer_Play(SfxId_t sfx) {
    if (sfx == SFX_NONE || (uint32_t)sfx >= (sizeof(s_sfx_table) / sizeof(s_sfx_table[0]))) {
        return;
    }

    const SfxDef_t *def = &s_sfx_table[sfx];
    if (def->notes == 0) {
        return;
    }

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    /* Do not let low-priority clicks cut off an active high-priority fanfare */
    if (s_active_seq != 0 && def->priority < s_active_prio) {
        if (primask == 0U) {
            __enable_irq();
        }
        return;
    }

    s_active_seq   = def->notes;
    s_active_prio  = def->priority;
    s_note_idx     = 0U;
    s_remaining_ms = def->notes[0].duration_ms;
    buzzer_set_freq(def->notes[0].freq_hz);

    if (primask == 0U) {
        __enable_irq();
    }
}

void Buzzer_Stop(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    s_active_seq   = 0;
    s_active_prio  = 0U;
    s_note_idx     = 0U;
    s_remaining_ms = 0U;
    TIM1->CCR1     = 0U;
    if (primask == 0U) {
        __enable_irq();
    }
}

void Buzzer_Tick1ms(void) {
    if (s_active_seq == 0) {
        return;
    }

    if (s_remaining_ms > 0U) {
        s_remaining_ms--;
    }

    if (s_remaining_ms == 0U) {
        s_note_idx++;
        const Note_t *next = &s_active_seq[s_note_idx];
        if (next->duration_ms == 0U) {
            s_active_seq  = 0;
            s_active_prio = 0U;
            TIM1->CCR1    = 0U;
        } else {
            s_remaining_ms = next->duration_ms;
            buzzer_set_freq(next->freq_hz);
        }
    }
}
