/*
 * File: src/main.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Integrates:
 *   - 100 MHz PLL clock (25 MHz HSE -> PLLM=25, PLLN=200, PLLP=2)
 *   - GPIOA/GPIOB configuration (Printed PCB: SPI1 + TFT PA1-PA3 + 8 buttons + PA8 buzzer)
 *   - SPI1 @ 12.5 MHz for ST7735 128x160 TFT with dirty-cell rendering
 *   - TIM4 1 ms tick & 20 ms button debouncing
 *   - TIM3 level-dependent gravity timer
 *   - TIM1_CH1 PWM buzzer SFX on PA8 (flying wire)
 *   - EXTI0, EXTI1, EXTI4, EXTI5..7, EXTI9 falling-edge button interrupts
 *   - On-board KEY (PA0) polled every 1 ms in TIM4 for START/PAUSE
 *   - Main state machine: MENU -> PLAYING <-> PAUSE -> GAMEOVER
 */

#include "stm32f4xx.h"
#include "rcc.h"
#include "gpio.h"
#include "tft.h"
#include "tim.h"
#include "input.h"
#include "exti.h"
#include "buzzer.h"
#include "game.h"
#include "ui.h"

static TetrisGame_t g_game;

static void dispatch_game_sfx(TetrisGame_t *game) {
    uint16_t evt = game->events;
    if (evt == 0U) {
        return;
    }
    game->events = 0U;

    if (evt & GAME_EVT_GAMEOVER) {
        Buzzer_Play(SFX_GAMEOVER);
    } else if (evt & GAME_EVT_LEVEL_UP) {
        Buzzer_Play(SFX_LEVEL_UP);
    } else if (evt & GAME_EVT_TETRIS) {
        Buzzer_Play(SFX_TETRIS);
    } else if (evt & GAME_EVT_LINE_CLEAR) {
        Buzzer_Play(SFX_LINE_CLEAR);
    } else if (evt & GAME_EVT_START) {
        Buzzer_Play(SFX_START);
    } else if (evt & GAME_EVT_HARD_DROP) {
        Buzzer_Play(SFX_HARD_DROP);
    } else if (evt & GAME_EVT_HOLD) {
        Buzzer_Play(SFX_HOLD);
    } else if (evt & GAME_EVT_ROTATE) {
        Buzzer_Play(SFX_ROTATE);
    } else if (evt & GAME_EVT_LOCK) {
        Buzzer_Play(SFX_LOCK);
    } else if (evt & GAME_EVT_MOVE) {
        Buzzer_Play(SFX_MOVE);
    }
}

int main(void) {
    /* Bare-metal register peripheral initialization */
    RCC_Init();
    GPIO_Config();
    Buzzer_Init();
    SPI1_Config();
    Timer_Config();
    Input_Init();
    EXTI_Config();

    /* ST7735 TFT initialization */
    ST7735_Init();
    ST7735_FillScreen(COLOR_BG);

    Tetris_Init(&g_game, 1U);

    /* Force initial STATE_MENU render on first loop iteration */
    GameState_t prev_state = (GameState_t)0xFF;

    while (1) {
        /* 1. Drain debounced input events from EXTI/TIM4 queue */
        GameInput_t in = INPUT_NONE;
        while (Input_Pop(&in)) {
            GameState_t state_before = g_game.state;

            /* Reseed 7-bag PRNG using free-running timer entropy when starting a game */
            if (state_before == STATE_MENU && (in == INPUT_START || in == INPUT_SELECT)) {
                Tetris_Reseed(&g_game, TIM4_GetTicks() ^ (TIM3->CNT << 10U) ^ 0xA5A5A5A5UL);
            }

            Tetris_HandleInput(&g_game, in);

            /* Synchronize TIM3 gravity timer with game state and drop interval */
            if (g_game.state == STATE_PLAYING) {
                TIM3_SetGravityInterval(g_game.drop_interval_ms);
                TIM3_SetGravityEnabled(true);
                if (state_before != STATE_PLAYING || in == INPUT_SELECT || in == INPUT_DOWN) {
                    TIM3_ResetGravityCounter();
                }
            } else {
                TIM3_SetGravityEnabled(false);
            }
        }

        /* 2. Apply gravity tick when TIM3 interval elapses */
        if (g_game.state == STATE_PLAYING && TIM3_ConsumeGravityFlag()) {
            Tetris_GravityTick(&g_game);
            if (g_game.state == STATE_PLAYING) {
                TIM3_SetGravityInterval(g_game.drop_interval_ms);
            } else {
                TIM3_SetGravityEnabled(false);
            }
        }

        /* Play highest-priority sound effect emitted this iteration */
        dispatch_game_sfx(&g_game);

        /* 3. Render state transitions (full/overlay) or dirty-cell gameplay updates */
        if (g_game.state != prev_state) {
            switch (g_game.state) {
                case STATE_MENU:
                    UI_RenderMenu();
                    break;
                case STATE_PLAYING:
                    UI_RenderPlayingFull(&g_game);
                    break;
                case STATE_PAUSE:
                    UI_RenderPauseOverlay();
                    break;
                case STATE_GAMEOVER:
                    UI_RenderGameOver(&g_game);
                    break;
            }
            prev_state = g_game.state;
            g_game.dirty = false;
        } else if (g_game.state == STATE_PLAYING && g_game.dirty) {
            UI_RenderPlayingDirty(&g_game);
            g_game.dirty = false;
        }
    }
}
