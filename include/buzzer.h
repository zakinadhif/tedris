/*
 * File: include/buzzer.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Non-blocking passive buzzer SFX driver using TIM1_CH1 PWM on PA8 (AF1),
 * stepped every 1 ms from TIM4_IRQHandler.
 */

#ifndef BUZZER_H
#define BUZZER_H

typedef enum {
    SFX_NONE = 0,
    SFX_MOVE,
    SFX_ROTATE,
    SFX_HOLD,
    SFX_HARD_DROP,
    SFX_LOCK,
    SFX_START,
    SFX_LINE_CLEAR,
    SFX_TETRIS,
    SFX_LEVEL_UP,
    SFX_GAMEOVER
} SfxId_t;

void Buzzer_Init(void);
void Buzzer_Play(SfxId_t sfx);
void Buzzer_Stop(void);
void Buzzer_Tick1ms(void);

#endif /* BUZZER_H */
