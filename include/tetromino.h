/*
 * File: include/tetromino.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#ifndef TETROMINO_H
#define TETROMINO_H

#include <stdint.h>

#define TETROMINO_COUNT 7

typedef enum {
    TETRO_I = 0,
    TETRO_J = 1,
    TETRO_L = 2,
    TETRO_O = 3,
    TETRO_S = 4,
    TETRO_T = 5,
    TETRO_Z = 6
} TetrominoType_t;

extern const uint8_t  TETROMINO_SHAPES[TETROMINO_COUNT][4][4][4];
extern const char     TETROMINO_CHARS[TETROMINO_COUNT];
extern const uint16_t TETROMINO_COLORS_RGB565[TETROMINO_COUNT];

#endif /* TETROMINO_H */
