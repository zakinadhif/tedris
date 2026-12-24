/*
 * File: src/input.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Implements:
 *   - 16-entry circular FIFO event queue with IRQ-safe critical sections
 *   - 3-state button debouncing state machine (Released / Debouncing / Pressed)
 *     with 20 ms stability window driven by TIM4 1 ms update interrupt
 */

#include "stm32f4xx.h"
#include "gpio.h"
#include "input.h"

typedef enum {
    BTN_RELEASED = 0,
    BTN_DEBOUNCING,
    BTN_PRESSED
} DebounceState_t;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin_mask;
    uint8_t       exti_line;
    GameInput_t   input;
    bool          repeatable;
} ButtonConfig_t;

typedef struct {
    DebounceState_t state;
    uint8_t         low_ms;
    uint8_t         high_ms;
    uint16_t        hold_ms;
    bool            repeating;
} ButtonRuntime_t;

#define BTN_NO_EXTI 0xFFU

static const ButtonConfig_t s_btn_cfg[BTN_COUNT] = {
    [BTN_IDX_UP]     = { BTN_UP_PORT,     (uint16_t)(1U << BTN_UP_PIN),     0U,          INPUT_UP,     false },
    [BTN_IDX_LEFT]   = { BTN_LEFT_PORT,   (uint16_t)(1U << BTN_LEFT_PIN),   1U,          INPUT_LEFT,   false },
    [BTN_IDX_START]  = { BTN_START_PORT,  (uint16_t)(1U << BTN_START_PIN),  BTN_NO_EXTI, INPUT_START,  false },
    [BTN_IDX_RIGHT]  = { BTN_RIGHT_PORT,  (uint16_t)(1U << BTN_RIGHT_PIN),  4U,          INPUT_RIGHT,  false },
    [BTN_IDX_B]      = { BTN_B_PORT,      (uint16_t)(1U << BTN_B_PIN),      5U,          INPUT_B,      false },
    [BTN_IDX_DOWN]   = { BTN_DOWN_PORT,   (uint16_t)(1U << BTN_DOWN_PIN),   6U,          INPUT_DOWN,   true  },
    [BTN_IDX_SELECT] = { BTN_SELECT_PORT, (uint16_t)(1U << BTN_SELECT_PIN), 7U,          INPUT_SELECT, false },
    [BTN_IDX_A]      = { BTN_A_PORT,      (uint16_t)(1U << BTN_A_PIN),      9U,          INPUT_A,      false },
};

static volatile ButtonRuntime_t s_btn_rt[BTN_COUNT];

static volatile GameInput_t s_queue[INPUT_QUEUE_SIZE];
static volatile uint8_t s_q_head = 0U;
static volatile uint8_t s_q_tail = 0U;

static inline uint32_t enter_critical(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static inline void exit_critical(uint32_t primask) {
    if (primask == 0U) {
        __enable_irq();
    }
}

void Input_Init(void) {
    uint32_t key = enter_critical();
    s_q_head = 0U;
    s_q_tail = 0U;
    for (uint8_t i = 0U; i < BTN_COUNT; i++) {
        s_btn_rt[i].state = BTN_RELEASED;
        s_btn_rt[i].low_ms = 0U;
        s_btn_rt[i].high_ms = 0U;
        s_btn_rt[i].hold_ms = 0U;
        s_btn_rt[i].repeating = false;
    }
    exit_critical(key);
}

void Input_Clear(void) {
    uint32_t key = enter_critical();
    s_q_head = 0U;
    s_q_tail = 0U;
    exit_critical(key);
}

bool Input_Push(GameInput_t input) {
    if (input == INPUT_NONE) {
        return false;
    }
    uint32_t key = enter_critical();
    uint8_t next = (uint8_t)((s_q_head + 1U) % INPUT_QUEUE_SIZE);
    if (next == s_q_tail) {
        exit_critical(key);
        return false; /* Queue full */
    }
    s_queue[s_q_head] = input;
    s_q_head = next;
    exit_critical(key);
    return true;
}

bool Input_Pop(GameInput_t *out) {
    if (out == 0) {
        return false;
    }
    uint32_t key = enter_critical();
    if (s_q_head == s_q_tail) {
        exit_critical(key);
        return false; /* Queue empty */
    }
    *out = s_queue[s_q_tail];
    s_q_tail = (uint8_t)((s_q_tail + 1U) % INPUT_QUEUE_SIZE);
    exit_critical(key);
    return true;
}

void Input_OnExtiTrigger(uint8_t btn_idx) {
    if (btn_idx >= BTN_COUNT) {
        return;
    }
    uint32_t key = enter_critical();
    if (s_btn_rt[btn_idx].state == BTN_RELEASED) {
        s_btn_rt[btn_idx].state = BTN_DEBOUNCING;
        s_btn_rt[btn_idx].low_ms = 0U;
        s_btn_rt[btn_idx].high_ms = 0U;
    }
    exit_critical(key);
}

void Input_DebounceTick1ms(void) {
    for (uint8_t i = 0U; i < BTN_COUNT; i++) {
        DebounceState_t st = s_btn_rt[i].state;
        const ButtonConfig_t *cfg = &s_btn_cfg[i];
        bool is_pressed = ((cfg->port->IDR & cfg->pin_mask) == 0U); /* Active-low */

        if (st == BTN_RELEASED) {
            if (cfg->exti_line == BTN_NO_EXTI && is_pressed) {
                s_btn_rt[i].state = BTN_DEBOUNCING;
                s_btn_rt[i].low_ms = 1U;
                s_btn_rt[i].high_ms = 0U;
            }
            continue;
        }

        if (st == BTN_DEBOUNCING) {
            if (is_pressed) {
                s_btn_rt[i].high_ms = 0U;
                s_btn_rt[i].low_ms++;
                if (s_btn_rt[i].low_ms >= DEBOUNCE_STABLE_MS) {
                    s_btn_rt[i].state = BTN_PRESSED;
                    s_btn_rt[i].high_ms = 0U;
                    s_btn_rt[i].hold_ms = 0U;
                    s_btn_rt[i].repeating = false;
                    (void)Input_Push(cfg->input);
                }
            } else {
                s_btn_rt[i].low_ms = 0U;
                s_btn_rt[i].high_ms++;
                if (s_btn_rt[i].high_ms >= DEBOUNCE_STABLE_MS) {
                    s_btn_rt[i].state = BTN_RELEASED;
                    s_btn_rt[i].high_ms = 0U;
                    if (cfg->exti_line != BTN_NO_EXTI) {
                        uint32_t bit = (1UL << cfg->exti_line);
                        EXTI->PR = bit;
                        EXTI->IMR |= bit;
                    }
                }
            }
        } else if (st == BTN_PRESSED) {
            if (!is_pressed) {
                s_btn_rt[i].high_ms++;
                if (s_btn_rt[i].high_ms >= DEBOUNCE_STABLE_MS) {
                    s_btn_rt[i].state = BTN_RELEASED;
                    s_btn_rt[i].low_ms = 0U;
                    s_btn_rt[i].high_ms = 0U;
                    s_btn_rt[i].hold_ms = 0U;
                    s_btn_rt[i].repeating = false;
                    if (cfg->exti_line != BTN_NO_EXTI) {
                        uint32_t bit = (1UL << cfg->exti_line);
                        EXTI->PR = bit;
                        EXTI->IMR |= bit;
                    }
                }
            } else {
                s_btn_rt[i].high_ms = 0U;
                if (cfg->repeatable) {
                    s_btn_rt[i].hold_ms++;
                    uint16_t threshold = s_btn_rt[i].repeating
                                       ? BTN_REPEAT_RATE_MS
                                       : BTN_REPEAT_DELAY_MS;
                    if (s_btn_rt[i].hold_ms >= threshold) {
                        s_btn_rt[i].hold_ms = 0U;
                        s_btn_rt[i].repeating = true;
                        (void)Input_Push(cfg->input);
                    }
                }
            }
        }
    }
}
