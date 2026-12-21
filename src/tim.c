/*
 * File: src/tim.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Timer clocks:
 *   APB1 = 50 MHz with prescaler /2 -> TIM3 & TIM4 clock = 2 * 50 MHz = 100 MHz
 *   PSC = 99  -> 100 MHz / (99 + 1) = 1 MHz (1 us resolution)
 *   ARR = 999 -> 1 MHz / (999 + 1) = 1 kHz (1 ms update interrupt)
 *
 * TIM4 (priority 1): 1 ms system tick and button debouncing
 * TIM3 (priority 3): 1 ms counter accumulating level-dependent gravity interval
 */

#include "stm32f4xx.h"
#include "tim.h"
#include "input.h"
#include "buzzer.h"

static volatile uint32_t g_ms_ticks = 0U;

static volatile bool     g_gravity_enabled = false;
static volatile uint32_t g_gravity_interval_ms = 1000U;
static volatile uint32_t g_gravity_elapsed_ms = 0U;
static volatile bool     g_gravity_flag = false;

static void timer_init_1ms(TIM_TypeDef *tim) {
    tim->CR1  = 0U;
    tim->PSC  = 99U;   /* 100 MHz / 100 = 1 MHz (1 us tick) */
    tim->ARR  = 999U;  /* 1000 us = 1 ms update period */
    tim->CNT  = 0U;
    tim->EGR  = TIM_EGR_UG; /* Load PSC and ARR immediately */
    tim->SR   = 0U;         /* Clear update flag raised by UG */
    tim->DIER = TIM_DIER_UIE;
    tim->CR1  = (TIM_CR1_ARPE | TIM_CR1_CEN);
}

void Timer_Config(void) {
    /* Enable TIM3 and TIM4 peripheral clocks on APB1 */
    RCC->APB1ENR |= (RCC_APB1ENR_TIM3EN | RCC_APB1ENR_TIM4EN);
    (void)RCC->APB1ENR;

    g_ms_ticks = 0U;
    g_gravity_enabled = false;
    g_gravity_interval_ms = 1000U;
    g_gravity_elapsed_ms = 0U;
    g_gravity_flag = false;

    timer_init_1ms(TIM4);
    timer_init_1ms(TIM3);

    NVIC_SetPriority(TIM4_IRQn, 1U);
    NVIC_SetPriority(TIM3_IRQn, 3U);
    NVIC_EnableIRQ(TIM4_IRQn);
    NVIC_EnableIRQ(TIM3_IRQn);
}

uint32_t TIM4_GetTicks(void) {
    return g_ms_ticks;
}

void TIM4_DelayMs(uint32_t ms) {
    uint32_t start = g_ms_ticks;
    while ((uint32_t)(g_ms_ticks - start) < ms) {
        __NOP();
    }
}

void TIM3_SetGravityEnabled(bool enabled) {
    g_gravity_enabled = enabled;
    if (!enabled) {
        g_gravity_flag = false;
    }
}

void TIM3_SetGravityInterval(uint32_t interval_ms) {
    if (interval_ms < 50U) {
        interval_ms = 50U;
    }
    g_gravity_interval_ms = interval_ms;
}

void TIM3_ResetGravityCounter(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    g_gravity_elapsed_ms = 0U;
    g_gravity_flag = false;
    if (primask == 0U) {
        __enable_irq();
    }
}

bool TIM3_ConsumeGravityFlag(void) {
    bool fired = false;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (g_gravity_flag) {
        g_gravity_flag = false;
        fired = true;
    }
    if (primask == 0U) {
        __enable_irq();
    }
    return fired;
}

void TIM4_IRQHandler(void) {
    if ((TIM4->SR & TIM_SR_UIF) != 0U) {
        TIM4->SR &= ~TIM_SR_UIF;
        g_ms_ticks++;
        Input_DebounceTick1ms();
        Buzzer_Tick1ms();
    }
}

void TIM3_IRQHandler(void) {
    if ((TIM3->SR & TIM_SR_UIF) != 0U) {
        TIM3->SR &= ~TIM_SR_UIF;
        if (g_gravity_enabled) {
            g_gravity_elapsed_ms++;
            if (g_gravity_elapsed_ms >= g_gravity_interval_ms) {
                g_gravity_elapsed_ms = 0U;
                g_gravity_flag = true;
            }
        }
    }
}
