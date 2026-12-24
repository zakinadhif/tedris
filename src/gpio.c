/*
 * File: src/gpio.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#include "gpio.h"

static void gpio_set_output(GPIO_TypeDef *port, uint32_t pin) {
    /* MODER = 01b (General purpose output) */
    port->MODER &= ~(3UL << (pin * 2U));
    port->MODER |=  (1UL << (pin * 2U));
    /* OTYPER = 0 (Push-pull) */
    port->OTYPER &= ~(1UL << pin);
    /* OSPEEDR = 10b (High speed) */
    port->OSPEEDR &= ~(3UL << (pin * 2U));
    port->OSPEEDR |=  (2UL << (pin * 2U));
    /* PUPDR = 00b (No pull-up / pull-down) */
    port->PUPDR &= ~(3UL << (pin * 2U));
}

static void gpio_set_af(GPIO_TypeDef *port, uint32_t pin, uint32_t af) {
    /* MODER = 10b (Alternate function) */
    port->MODER &= ~(3UL << (pin * 2U));
    port->MODER |=  (2UL << (pin * 2U));
    /* OTYPER = 0 (Push-pull) */
    port->OTYPER &= ~(1UL << pin);
    /* OSPEEDR = 11b (Very high speed for SPI1) */
    port->OSPEEDR &= ~(3UL << (pin * 2U));
    port->OSPEEDR |=  (3UL << (pin * 2U));
    /* PUPDR = 00b (No pull-up / pull-down) */
    port->PUPDR &= ~(3UL << (pin * 2U));
    /* AFR selection */
    uint32_t idx = pin >> 3U;
    uint32_t shift = (pin & 7U) * 4U;
    port->AFR[idx] &= ~(0xFUL << shift);
    port->AFR[idx] |=  ((af & 0xFUL) << shift);
}

static void gpio_set_input_pullup(GPIO_TypeDef *port, uint32_t pin) {
    /* MODER = 00b (Input) */
    port->MODER &= ~(3UL << (pin * 2U));
    /* PUPDR = 01b (Internal pull-up for active-low button) */
    port->PUPDR &= ~(3UL << (pin * 2U));
    port->PUPDR |=  (1UL << (pin * 2U));
}

void GPIO_Config(void) {
    /* Enable GPIOA and GPIOB clocks */
    RCC->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN);
    (void)RCC->AHB1ENR;

    /* SPI1 pins: PA5 (SCK), PA7 (MOSI) -> AF5 */
    gpio_set_af(GPIOA, 5U, 5U);
    gpio_set_af(GPIOA, 7U, 5U);

    /* Buzzer PWM output: PA8 (TIM1_CH1) -> AF1 (flying wire) */
    gpio_set_af(BUZZER_PORT, BUZZER_PIN, 1U);

    /* TFT control outputs on Printed PCB: PA1 (A0/DC), PA2 (RESET), PA3 (CS) */
    gpio_set_output(TFT_DC_PORT, TFT_DC_PIN);
    gpio_set_output(TFT_RST_PORT, TFT_RST_PIN);
    gpio_set_output(TFT_CS_PORT, TFT_CS_PIN);

    /* Idle levels: CS = HIGH, RESET = HIGH, DC = HIGH */
    TFT_CS_HIGH();
    TFT_RST_HIGH();
    TFT_DC_HIGH();

    /* 8 Button inputs on Printed PCB (active-low with internal pull-up) */
    gpio_set_input_pullup(BTN_UP_PORT, BTN_UP_PIN);         /* PB0 - EXTI0 */
    gpio_set_input_pullup(BTN_LEFT_PORT, BTN_LEFT_PIN);     /* PB1 - EXTI1 */
    gpio_set_input_pullup(BTN_START_PORT, BTN_START_PIN);   /* PA0 - BlackPill on-board KEY (TIM4 polled; EXTI0 used by PB0 UP) */
    /* PA4 is SPI1_NSS in hardware, safe here because SPI1 uses SSM=1, SSI=1. */
    gpio_set_input_pullup(BTN_RIGHT_PORT, BTN_RIGHT_PIN);   /* PA4 - EXTI4 */
    gpio_set_input_pullup(BTN_B_PORT, BTN_B_PIN);           /* PB5 - EXTI5 */
    /* PA6 is SPI1_MISO in hardware, safe here because ST7735 is write-only (MODER=00). */
    gpio_set_input_pullup(BTN_DOWN_PORT, BTN_DOWN_PIN);     /* PA6 - EXTI6 */
    gpio_set_input_pullup(BTN_SELECT_PORT, BTN_SELECT_PIN); /* PB7 - EXTI7 */
    gpio_set_input_pullup(BTN_A_PORT, BTN_A_PIN);           /* PB9 - EXTI9 */
}
