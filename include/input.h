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
    BTN_IDX_A = 0,      /* PB2 - EXTI2 */
    BTN_IDX_SELECT,     /* PA3 - EXTI3 */
    BTN_IDX_B,          /* PA4 - EXTI4 */
    BTN_IDX_LEFT,       /* PB5 - EXTI5 */
    BTN_IDX_DOWN,       /* PB6 - EXTI6 */
    BTN_IDX_UP,         /* PB7 - EXTI7 */
    BTN_IDX_RIGHT,      /* PB8 - EXTI8 */
    BTN_IDX_START,      /* PB9 - EXTI9 */
    BTN_COUNT
} ButtonIndex_t;

#define DEBOUNCE_STABLE_MS  20U
#define INPUT_QUEUE_SIZE    16U

void Input_Init(void);
void Input_Clear(void);
bool Input_Push(GameInput_t input);
bool Input_Pop(GameInput_t *out);

void Input_OnExtiTrigger(uint8_t btn_idx);
void Input_DebounceTick1ms(void);

#endif /* INPUT_H */
