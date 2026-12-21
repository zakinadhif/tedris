/*
 * File: include/tim.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#ifndef TIM_H
#define TIM_H

#include <stdint.h>
#include <stdbool.h>

void Timer_Config(void);

uint32_t TIM4_GetTicks(void);
void TIM4_DelayMs(uint32_t ms);

void TIM3_SetGravityEnabled(bool enabled);
void TIM3_SetGravityInterval(uint32_t interval_ms);
void TIM3_ResetGravityCounter(void);
bool TIM3_ConsumeGravityFlag(void);

#endif /* TIM_H */
