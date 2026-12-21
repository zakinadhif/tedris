/*
 * File: include/board.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>
#include <stdbool.h>
#include "tetromino.h"

#define BOARD_WIDTH  10
#define BOARD_HEIGHT 20

typedef struct {
    uint8_t type;
    uint8_t rot;
    int8_t  x;
    int8_t  y;
} ActivePiece_t;

void     Board_Clear(uint8_t board[BOARD_HEIGHT][BOARD_WIDTH]);
bool     Board_CheckCollision(const uint8_t board[BOARD_HEIGHT][BOARD_WIDTH],
                              uint8_t type, uint8_t rot, int8_t px, int8_t py);
void     Board_LockPiece(uint8_t board[BOARD_HEIGHT][BOARD_WIDTH],
                         const ActivePiece_t *piece);
uint32_t Board_ClearFullLines(uint8_t board[BOARD_HEIGHT][BOARD_WIDTH]);
int8_t   Board_GetGhostY(const uint8_t board[BOARD_HEIGHT][BOARD_WIDTH],
                         const ActivePiece_t *piece);

#endif /* BOARD_H */
