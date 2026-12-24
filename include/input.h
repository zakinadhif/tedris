/*
 * File: include/input.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    INPUT_NONE = 0,
    INPUT_UP,       /* Hard Drop */
    INPUT_DOWN,     /* Soft Drop */
    INPUT_LEFT,     /* Move Left */
    INPUT_RIGHT,    /* Move Right */
    INPUT_A,        /* Rotate CW */
    INPUT_B,        /* Hold Piece */
    INPUT_START,    /* Start / Pause */
    INPUT_SELECT    /* Reset */
} GameInput_t;

typedef enum {
    BTN_IDX_UP = 0,     /* PB0 - EXTI0 */
    BTN_IDX_LEFT,       /* PB1 - EXTI1 */
    BTN_IDX_START,      /* PA0 - on-board KEY (TIM4 polled) */
    BTN_IDX_RIGHT,      /* PA4 - EXTI4 */
    BTN_IDX_B,          /* PB5 - EXTI5 */
    BTN_IDX_DOWN,       /* PA6 - EXTI6 */
    BTN_IDX_SELECT,     /* PB7 - EXTI7 */
    BTN_IDX_A,          /* PB9 - EXTI9 */
    BTN_COUNT
} ButtonIndex_t;

#define DEBOUNCE_STABLE_MS  20U
#define BTN_REPEAT_DELAY_MS 150U /* Initial hold delay before auto-repeat */
#define BTN_REPEAT_RATE_MS  60U  /* Repeat interval while held (~16.7 Hz) */
#define INPUT_QUEUE_SIZE    16U

void Input_Init(void);
void Input_Clear(void);
bool Input_Push(GameInput_t input);
bool Input_Pop(GameInput_t *out);

void Input_OnExtiTrigger(uint8_t btn_idx);
void Input_DebounceTick1ms(void);

#endif /* INPUT_H */
