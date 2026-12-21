/*
 * File: src/exti.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Configures EXTI0, EXTI2, EXTI4..EXTI8 for falling-edge detection on the 7 active-low buttons:
 *   EXTI0 -> PA0 (On-board KEY / SELECT)
 *   EXTI2 -> PB2 (Button A)
 *   EXTI4 -> PA4 (Button B)
 *   EXTI5 -> PB5 (D-Pad LEFT)
 *   EXTI6 -> PB6 (D-Pad DOWN)
 *   EXTI7 -> PB7 (D-Pad UP)
 *   EXTI8 -> PB8 (D-Pad RIGHT)
 */

#include "stm32f4xx.h"
#include "exti.h"
#include "input.h"

#define EXTI_LINES_MASK 0x01F5UL /* Bits 0, 2, 4, 5, 6, 7, 8 */

static inline void exti_handle_button(uint32_t exti_line, uint8_t btn_idx) {
    uint32_t bit = (1UL << exti_line);
    if ((EXTI->PR & bit) != 0U) {
        /* Mask this line while TIM4 performs 20 ms debouncing */
        EXTI->IMR &= ~bit;
        /* Clear pending flag by writing 1 */
        EXTI->PR = bit;
        Input_OnExtiTrigger(btn_idx);
    }
}

void EXTI_Config(void) {
    /* Enable SYSCFG clock */
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;

    /* EXTICR[0]: EXTI0 -> PA (0x0), EXTI2 -> PB (0x1) */
    SYSCFG->EXTICR[0] &= ~(SYSCFG_EXTICR1_EXTI0 | SYSCFG_EXTICR1_EXTI2);
    SYSCFG->EXTICR[0] |=  (SYSCFG_EXTICR1_EXTI0_PA | SYSCFG_EXTICR1_EXTI2_PB);

    /* EXTICR[1]: EXTI4 -> PA (0x0), EXTI5/6/7 -> PB (0x1) */
    SYSCFG->EXTICR[1] &= ~(SYSCFG_EXTICR2_EXTI4
                         | SYSCFG_EXTICR2_EXTI5
                         | SYSCFG_EXTICR2_EXTI6
                         | SYSCFG_EXTICR2_EXTI7);
    SYSCFG->EXTICR[1] |=  (SYSCFG_EXTICR2_EXTI4_PA
                         | SYSCFG_EXTICR2_EXTI5_PB
                         | SYSCFG_EXTICR2_EXTI6_PB
                         | SYSCFG_EXTICR2_EXTI7_PB);

    /* EXTICR[2]: EXTI8 -> PB (0x1) */
    SYSCFG->EXTICR[2] &= ~(SYSCFG_EXTICR3_EXTI8);
    SYSCFG->EXTICR[2] |=  (SYSCFG_EXTICR3_EXTI8_PB);

    /* Falling-edge trigger only (active-low buttons with internal pull-up) */
    EXTI->FTSR |=  EXTI_LINES_MASK;
    EXTI->RTSR &= ~EXTI_LINES_MASK;

    /* Clear any stale pending flags and unmask lines 0, 2, 4..8 */
    EXTI->PR   = EXTI_LINES_MASK;
    EXTI->IMR |= EXTI_LINES_MASK;

    /* Configure NVIC priorities (lower number = higher priority) */
    NVIC_SetPriority(EXTI0_IRQn, 2U);
    NVIC_SetPriority(EXTI2_IRQn, 2U);
    NVIC_SetPriority(EXTI4_IRQn, 2U);
    NVIC_SetPriority(EXTI9_5_IRQn, 2U);

    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI2_IRQn);
    NVIC_EnableIRQ(EXTI4_IRQn);
    NVIC_EnableIRQ(EXTI9_5_IRQn);
}

void EXTI0_IRQHandler(void) {
    exti_handle_button(0U, BTN_IDX_SELECT);
}

void EXTI2_IRQHandler(void) {
    exti_handle_button(2U, BTN_IDX_A);
}

void EXTI4_IRQHandler(void) {
    exti_handle_button(4U, BTN_IDX_B);
}

void EXTI9_5_IRQHandler(void) {
    exti_handle_button(5U, BTN_IDX_LEFT);
    exti_handle_button(6U, BTN_IDX_DOWN);
    exti_handle_button(7U, BTN_IDX_UP);
    exti_handle_button(8U, BTN_IDX_RIGHT);
}
