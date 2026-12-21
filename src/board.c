/*
 * File: src/board.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#include <string.h>
#include "board.h"

void Board_Clear(uint8_t board[BOARD_HEIGHT][BOARD_WIDTH]) {
    memset(board, 0, BOARD_HEIGHT * BOARD_WIDTH);
}

bool Board_CheckCollision(const uint8_t board[BOARD_HEIGHT][BOARD_WIDTH],
                          uint8_t type, uint8_t rot, int8_t px, int8_t py) {
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (TETROMINO_SHAPES[type][rot][r][c] == 0U) {
                continue;
            }
            int nx = (int)px + c;
            int ny = (int)py + r;
            if (nx < 0 || nx >= BOARD_WIDTH || ny >= BOARD_HEIGHT) {
                return true;
            }
            if (ny >= 0 && board[ny][nx] != 0U) {
                return true;
            }
        }
    }
    return false;
}

void Board_LockPiece(uint8_t board[BOARD_HEIGHT][BOARD_WIDTH],
                     const ActivePiece_t *piece) {
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (TETROMINO_SHAPES[piece->type][piece->rot][r][c] != 0U) {
                int bx = (int)piece->x + c;
                int by = (int)piece->y + r;
                if (by >= 0 && by < BOARD_HEIGHT && bx >= 0 && bx < BOARD_WIDTH) {
                    board[by][bx] = (uint8_t)(piece->type + 1U);
                }
            }
        }
    }
}

uint32_t Board_ClearFullLines(uint8_t board[BOARD_HEIGHT][BOARD_WIDTH]) {
    uint32_t cleared = 0U;

    for (int y = BOARD_HEIGHT - 1; y >= 0; y--) {
        bool full = true;
        for (int x = 0; x < BOARD_WIDTH; x++) {
            if (board[y][x] == 0U) {
                full = false;
                break;
            }
        }
        if (full) {
            cleared++;
            for (int row = y; row > 0; row--) {
                memcpy(board[row], board[row - 1], BOARD_WIDTH);
            }
            memset(board[0], 0, BOARD_WIDTH);
            y++; /* Re-check row that shifted down into index y */
        }
    }

    return cleared;
}

int8_t Board_GetGhostY(const uint8_t board[BOARD_HEIGHT][BOARD_WIDTH],
                       const ActivePiece_t *piece) {
    int8_t gy = piece->y;
    while (!Board_CheckCollision(board, piece->type, piece->rot, piece->x, (int8_t)(gy + 1))) {
        gy++;
    }
    return gy;
}
