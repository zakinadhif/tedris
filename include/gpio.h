/*
 * File: include/gpio.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Pin mapping (STM32F411CEU6 BlackPill):
 *   PA5  -> TFT SCK  (SPI1_SCK, AF5)
 *   PA7  -> TFT MOSI (SPI1_MOSI, AF5)
 *   PB0  -> TFT DC/A0 (GPIO output)
 *   PB1  -> TFT RESET (GPIO output)
 *   PB10 -> TFT CS    (GPIO output)
 *   PB7  -> D-Pad UP    (EXTI7, active-low pull-up)
 *   PB6  -> D-Pad DOWN  (EXTI6, active-low pull-up)
 *   PB5  -> D-Pad LEFT  (EXTI5, active-low pull-up)
 *   PB8  -> D-Pad RIGHT (EXTI8, active-low pull-up)
 *   PA2  -> Button A    (EXTI2, active-low pull-up)
 *   PA4  -> Button B    (EXTI4, active-low pull-up; SPI1 NSS unused via SSM/SSI)
 *   PA0  -> On-board KEY / SELECT (EXTI0, active-low pull-up)
 *   PA8  -> Buzzer PWM  (TIM1_CH1, AF1)
 *
 * Reserved/untouched pins: PA11-PA12 (USB), PA13-PA14 (SWD), PB3-PB4 (JTAG).
 */

#ifndef GPIO_H
#define GPIO_H

#include "stm32f4xx.h"

/* TFT control pins on GPIOB */
#define TFT_DC_PORT     GPIOB
#define TFT_DC_PIN      0U
#define TFT_RST_PORT    GPIOB
#define TFT_RST_PIN     1U
#define TFT_CS_PORT     GPIOB
#define TFT_CS_PIN      10U

#define TFT_DC_LOW()    (TFT_DC_PORT->BSRR  = (1UL << (TFT_DC_PIN + 16U)))
#define TFT_DC_HIGH()   (TFT_DC_PORT->BSRR  = (1UL << TFT_DC_PIN))

#define TFT_RST_LOW()   (TFT_RST_PORT->BSRR = (1UL << (TFT_RST_PIN + 16U)))
#define TFT_RST_HIGH()  (TFT_RST_PORT->BSRR = (1UL << TFT_RST_PIN))

#define TFT_CS_LOW()    (TFT_CS_PORT->BSRR  = (1UL << (TFT_CS_PIN + 16U)))
#define TFT_CS_HIGH()   (TFT_CS_PORT->BSRR  = (1UL << TFT_CS_PIN))

/* Button pins */
#define BTN_UP_PORT     GPIOB
#define BTN_UP_PIN      7U
#define BTN_DOWN_PORT   GPIOB
#define BTN_DOWN_PIN    6U
#define BTN_LEFT_PORT   GPIOB
#define BTN_LEFT_PIN    5U
#define BTN_RIGHT_PORT  GPIOB
#define BTN_RIGHT_PIN   8U
#define BTN_A_PORT      GPIOA
#define BTN_A_PIN       2U
#define BTN_B_PORT      GPIOA
#define BTN_B_PIN       4U
#define BTN_SELECT_PORT GPIOA   /* BlackPill on-board KEY button (active-low) */
#define BTN_SELECT_PIN  0U

/* Buzzer PWM output (TIM1_CH1, AF1) */
#define BUZZER_PORT     GPIOA
#define BUZZER_PIN      8U

void GPIO_Config(void);

#endif /* GPIO_H */
