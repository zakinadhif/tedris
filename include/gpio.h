/*
 * File: include/gpio.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Pin mapping (Printed PCB Layout):
 *   PA5  -> TFT SCK    (SPI1_SCK, AF5)
 *   PA7  -> TFT MOSI   (SPI1_MOSI, AF5)
 *   PA1  -> TFT A0/DC  (GPIO output)
 *   PA2  -> TFT RESET  (GPIO output)
 *   PA3  -> TFT CS     (GPIO output)
 *   PA8  -> Buzzer PWM (TIM1_CH1, AF1 - flying wire)
 *   PB0  -> D-Pad UP    (EXTI0, active-low pull-up)
 *   PB1  -> D-Pad LEFT  (EXTI1, active-low pull-up)
 *   PA0  -> On-board KEY / START (TIM4 1 ms debounced polling; PB0 uses EXTI0)
 *   PA4  -> D-Pad RIGHT (EXTI4, active-low pull-up; SPI1 NSS unused via SSM/SSI)
 *   PB5  -> Button B    (EXTI5, active-low pull-up)
 *   PA6  -> D-Pad DOWN  (EXTI6, active-low pull-up; SPI1 MISO unused, kept as GPIO input)
 *   PB7  -> SELECT      (EXTI7, active-low pull-up)
 *   PB9  -> Button A    (EXTI9, active-low pull-up)
 *
 * Reserved/untouched pins: PA11-PA12 (USB), PA13-PA14 (SWD), PB3-PB4 (JTAG).
 */

#ifndef GPIO_H
#define GPIO_H

#include "stm32f4xx.h"

/* TFT control pins on GPIOA (Printed PCB) */
#define TFT_DC_PORT     GPIOA
#define TFT_DC_PIN      1U
#define TFT_RST_PORT    GPIOA
#define TFT_RST_PIN     2U
#define TFT_CS_PORT     GPIOA
#define TFT_CS_PIN      3U

#define TFT_DC_LOW()    (TFT_DC_PORT->BSRR  = (1UL << (TFT_DC_PIN + 16U)))
#define TFT_DC_HIGH()   (TFT_DC_PORT->BSRR  = (1UL << TFT_DC_PIN))

#define TFT_RST_LOW()   (TFT_RST_PORT->BSRR = (1UL << (TFT_RST_PIN + 16U)))
#define TFT_RST_HIGH()  (TFT_RST_PORT->BSRR = (1UL << TFT_RST_PIN))

#define TFT_CS_LOW()    (TFT_CS_PORT->BSRR  = (1UL << (TFT_CS_PIN + 16U)))
#define TFT_CS_HIGH()   (TFT_CS_PORT->BSRR  = (1UL << TFT_CS_PIN))

/* Button pins (Printed PCB) */
#define BTN_UP_PORT     GPIOB
#define BTN_UP_PIN      0U
#define BTN_LEFT_PORT   GPIOB
#define BTN_LEFT_PIN    1U
#define BTN_START_PORT  GPIOA   /* BlackPill on-board KEY button (active-low) */
#define BTN_START_PIN   0U
#define BTN_RIGHT_PORT  GPIOA
#define BTN_RIGHT_PIN   4U
#define BTN_B_PORT      GPIOB
#define BTN_B_PIN       5U
#define BTN_DOWN_PORT   GPIOA
#define BTN_DOWN_PIN    6U
#define BTN_SELECT_PORT GPIOB
#define BTN_SELECT_PIN  7U
#define BTN_A_PORT      GPIOB
#define BTN_A_PIN       9U

/* Buzzer PWM output (TIM1_CH1, AF1 - flying wire) */
#define BUZZER_PORT     GPIOA
#define BUZZER_PIN      8U

void GPIO_Config(void);

#endif /* GPIO_H */
