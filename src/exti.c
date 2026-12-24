/*
 * File: src/exti.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Configures EXTI0, EXTI1, EXTI2, EXTI4, EXTI5, EXTI6, EXTI7, EXTI9 for
 * falling-edge detection on the 8 active-low buttons (Printed PCB):
 *   EXTI0 -> PB0 (D-Pad UP)
 *   EXTI1 -> PB1 (D-Pad LEFT)
 *   EXTI2 -> PB2 (START)
 *   EXTI4 -> PA4 (D-Pad RIGHT)
 *   EXTI5 -> PB5 (Button B)
 *   EXTI6 -> PA6 (D-Pad DOWN)
 *   EXTI7 -> PB7 (SELECT)
 *   EXTI9 -> PB9 (Button A)
 */

#include "stm32f4xx.h"
#include "exti.h"
#include "input.h"

#define EXTI_LINES_MASK 0x02F7UL /* Bits 0, 1, 2, 4, 5, 6, 7, 9 */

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

    /* EXTICR[0]: EXTI0 -> PB, EXTI1 -> PB, EXTI2 -> PB */
    SYSCFG->EXTICR[0] &= ~(SYSCFG_EXTICR1_EXTI0
                         | SYSCFG_EXTICR1_EXTI1
                         | SYSCFG_EXTICR1_EXTI2);
    SYSCFG->EXTICR[0] |=  (SYSCFG_EXTICR1_EXTI0_PB
                         | SYSCFG_EXTICR1_EXTI1_PB
                         | SYSCFG_EXTICR1_EXTI2_PB);

    /* EXTICR[1]: EXTI4 -> PA, EXTI5 -> PB, EXTI6 -> PA, EXTI7 -> PB */
    SYSCFG->EXTICR[1] &= ~(SYSCFG_EXTICR2_EXTI4
                         | SYSCFG_EXTICR2_EXTI5
                         | SYSCFG_EXTICR2_EXTI6
                         | SYSCFG_EXTICR2_EXTI7);
    SYSCFG->EXTICR[1] |=  (SYSCFG_EXTICR2_EXTI4_PA
                         | SYSCFG_EXTICR2_EXTI5_PB
                         | SYSCFG_EXTICR2_EXTI6_PA
                         | SYSCFG_EXTICR2_EXTI7_PB);

    /* EXTICR[2]: EXTI9 -> PB */
    SYSCFG->EXTICR[2] &= ~(SYSCFG_EXTICR3_EXTI9);
    SYSCFG->EXTICR[2] |=  (SYSCFG_EXTICR3_EXTI9_PB);

    /* Falling-edge trigger only (active-low buttons with internal pull-up) */
    EXTI->FTSR |=  EXTI_LINES_MASK;
    EXTI->RTSR &= ~EXTI_LINES_MASK;

    /* Clear any stale pending flags and unmask lines 0, 1, 2, 4..7, 9 */
    EXTI->PR   = EXTI_LINES_MASK;
    EXTI->IMR |= EXTI_LINES_MASK;

    /* Configure NVIC priorities (lower number = higher priority) */
    NVIC_SetPriority(EXTI0_IRQn, 2U);
    NVIC_SetPriority(EXTI1_IRQn, 2U);
    NVIC_SetPriority(EXTI2_IRQn, 2U);
    NVIC_SetPriority(EXTI4_IRQn, 2U);
    NVIC_SetPriority(EXTI9_5_IRQn, 2U);

    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI1_IRQn);
    NVIC_EnableIRQ(EXTI2_IRQn);
    NVIC_EnableIRQ(EXTI4_IRQn);
    NVIC_EnableIRQ(EXTI9_5_IRQn);
}

void EXTI0_IRQHandler(void) {
    exti_handle_button(0U, BTN_IDX_UP);
}

void EXTI1_IRQHandler(void) {
    exti_handle_button(1U, BTN_IDX_LEFT);
}

void EXTI2_IRQHandler(void) {
    exti_handle_button(2U, BTN_IDX_START);
}

void EXTI4_IRQHandler(void) {
    exti_handle_button(4U, BTN_IDX_RIGHT);
}

void EXTI9_5_IRQHandler(void) {
    exti_handle_button(5U, BTN_IDX_B);
    exti_handle_button(6U, BTN_IDX_DOWN);
    exti_handle_button(7U, BTN_IDX_SELECT);
    exti_handle_button(9U, BTN_IDX_A);
}
