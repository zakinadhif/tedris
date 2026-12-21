/*
 * File: include/game.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <stdbool.h>
#include "board.h"
#include "input.h"

typedef enum {
    STATE_MENU = 0,
    STATE_PLAYING,
    STATE_PAUSE,
    STATE_GAMEOVER
} GameState_t;

typedef struct {
    GameState_t   state;
    uint8_t       board[BOARD_HEIGHT][BOARD_WIDTH]; /* 0 = empty, 1..7 = type + 1 */
    ActivePiece_t current;
    uint8_t       next_piece;
    int8_t        hold_piece;   /* -1 when empty */
    bool          hold_used;

    uint8_t       bag[TETROMINO_COUNT];
    uint8_t       bag_index;
    uint32_t      rng_state;    /* Lightweight xorshift32 PRNG */

    uint32_t      score;
    uint32_t      lines;
    uint32_t      level;
    uint32_t      drop_interval_ms;

    bool          dirty;
} TetrisGame_t;

void   Tetris_Init(TetrisGame_t *game, uint32_t seed);
void   Tetris_Reseed(TetrisGame_t *game, uint32_t seed);
void   Tetris_Reset(TetrisGame_t *game);
void   Tetris_HandleInput(TetrisGame_t *game, GameInput_t input);
void   Tetris_GravityTick(TetrisGame_t *game);
int8_t Tetris_GetGhostY(const TetrisGame_t *game);

#endif /* GAME_H */
