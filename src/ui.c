/*
 * File: src/ui.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#include <string.h>
#include "tft.h"
#include "ui.h"

/* Playfield geometry (10x20 cells, 7x7 px each -> 70x140 px) */
#define PF_X     4U
#define PF_Y     10U
#define CELL_SZ  7U
#define PF_W     (BOARD_WIDTH * CELL_SZ)   /* 70 px */
#define PF_H     (BOARD_HEIGHT * CELL_SZ)  /* 140 px */

/* Right HUD column geometry */
#define HUD_CX      102U
#define NEXT_BOX_X  89U
#define NEXT_BOX_Y  17U
#define HOLD_BOX_X  89U
#define HOLD_BOX_Y  58U
#define BOX_SZ      26U
#define MINI_CELL   4U

/* Shadow state for dirty-cell rendering (avoids full redraws during gameplay) */
static uint8_t  s_prev_cells[BOARD_HEIGHT][BOARD_WIDTH];
static uint32_t s_prev_score = 0xFFFFFFFFUL;
static uint32_t s_prev_lines = 0xFFFFFFFFUL;
static uint32_t s_prev_level = 0xFFFFFFFFUL;
static int8_t   s_prev_hold  = -2;
static uint8_t  s_prev_next  = 0xFFU;

static void format_uint_padded(uint32_t val, uint8_t digits, char *buf) {
    for (int i = (int)digits - 1; i >= 0; i--) {
        buf[i] = (char)('0' + (val % 10U));
        val /= 10U;
    }
    buf[digits] = '\0';
}

static void draw_block_cell(uint16_t px, uint16_t py, uint16_t size, uint16_t color) {
    ST7735_FillRect(px, py, size, size, color);
    ST7735_DrawRect(px, py, size, size, COLOR_DARK);
    if (size >= 5U) {
        ST7735_DrawPixel((uint16_t)(px + 1U), (uint16_t)(py + 1U), COLOR_BEVEL);
        ST7735_DrawPixel((uint16_t)(px + 2U), (uint16_t)(py + 1U), COLOR_BEVEL);
        ST7735_DrawPixel((uint16_t)(px + 1U), (uint16_t)(py + 2U), COLOR_BEVEL);
    }
}

static void draw_board_cell(uint8_t bx, uint8_t by, uint8_t code) {
    uint16_t px = (uint16_t)(PF_X + (uint16_t)bx * CELL_SZ);
    uint16_t py = (uint16_t)(PF_Y + (uint16_t)by * CELL_SZ);

    if (code == 0U) {
        /* Empty cell with subtle grid border on top/left */
        ST7735_FillRect(px, py, CELL_SZ, CELL_SZ, COLOR_FIELD);
        if (bx > 0U) {
            for (uint16_t i = 0U; i < CELL_SZ; i++) {
                ST7735_DrawPixel(px, (uint16_t)(py + i), COLOR_GRID);
            }
        }
        if (by > 0U) {
            for (uint16_t i = 0U; i < CELL_SZ; i++) {
                ST7735_DrawPixel((uint16_t)(px + i), py, COLOR_GRID);
            }
        }
    } else if (code >= 1U && code <= TETROMINO_COUNT) {
        draw_block_cell(px, py, CELL_SZ, TETROMINO_COLORS_RGB565[code - 1U]);
    } else if (code >= 9U && code < (9U + TETROMINO_COUNT)) {
        /* Ghost piece outline */
        uint16_t color = TETROMINO_COLORS_RGB565[code - 9U];
        ST7735_FillRect(px, py, CELL_SZ, CELL_SZ, COLOR_FIELD);
        ST7735_DrawRect((uint16_t)(px + 1U), (uint16_t)(py + 1U),
                        (uint16_t)(CELL_SZ - 2U), (uint16_t)(CELL_SZ - 2U), color);
    }
}

static void draw_preview_box(uint16_t box_x, uint16_t box_y, int8_t type_idx) {
    ST7735_FillRect(box_x, box_y, BOX_SZ, BOX_SZ, COLOR_PANEL);
    ST7735_DrawRect(box_x, box_y, BOX_SZ, BOX_SZ, COLOR_BORDER);

    if (type_idx < 0 || type_idx >= TETROMINO_COUNT) {
        return;
    }

    uint16_t ox = (uint16_t)(box_x + 5U);
    uint16_t oy = (uint16_t)(box_y + 5U);
    uint16_t color = TETROMINO_COLORS_RGB565[type_idx];

    for (uint8_t r = 0U; r < 4U; r++) {
        for (uint8_t c = 0U; c < 4U; c++) {
            if (TETROMINO_SHAPES[type_idx][0][r][c] != 0U) {
                draw_block_cell((uint16_t)(ox + c * MINI_CELL),
                                (uint16_t)(oy + r * MINI_CELL),
                                MINI_CELL, color);
            }
        }
    }
}

static void invalidate_cache(void) {
    memset(s_prev_cells, 0xFF, sizeof(s_prev_cells));
    s_prev_score = 0xFFFFFFFFUL;
    s_prev_lines = 0xFFFFFFFFUL;
    s_prev_level = 0xFFFFFFFFUL;
    s_prev_hold  = -2;
    s_prev_next  = 0xFFU;
}

void UI_RenderMenu(void) {
    ST7735_FillScreen(COLOR_BG);
    ST7735_DrawRect(4U, 4U, TFT_WIDTH - 8U, TFT_HEIGHT - 8U, COLOR_CYAN);

    ST7735_DrawStringCentered(TFT_WIDTH / 2U, 14U, "TETRIS HANDHELD", COLOR_CYAN, COLOR_BG);
    ST7735_DrawStringCentered(TFT_WIDTH / 2U, 26U, "STM32F411 PCB", COLOR_MUTED, COLOR_BG);
    ST7735_FillRect(14U, 38U, 100U, 1U, COLOR_BORDER);

    ST7735_DrawStringCentered(TFT_WIDTH / 2U, 46U, "CONTROLS", COLOR_YELLOW, COLOR_BG);
    ST7735_DrawString(14U, 58U,  "L/R : MOVE", COLOR_TEXT, COLOR_BG);
    ST7735_DrawString(14U, 69U,  "DN  : SOFT DROP", COLOR_TEXT, COLOR_BG);
    ST7735_DrawString(14U, 80U,  "UP  : HARD DROP", COLOR_TEXT, COLOR_BG);
    ST7735_DrawString(14U, 91U,  "A   : ROTATE", COLOR_TEXT, COLOR_BG);
    ST7735_DrawString(14U, 102U, "B   : HOLD", COLOR_TEXT, COLOR_BG);
    ST7735_DrawString(14U, 113U, "STA : START/PAU", COLOR_TEXT, COLOR_BG);
    ST7735_DrawString(14U, 124U, "SEL : RESET", COLOR_TEXT, COLOR_BG);

    ST7735_DrawStringCentered(TFT_WIDTH / 2U, 142U, "PRESS START", COLOR_GREEN, COLOR_BG);
}

void UI_RenderPlayingFull(const TetrisGame_t *game) {
    ST7735_FillScreen(COLOR_BG);

    /* Static labels in right HUD column */
    ST7735_DrawStringCentered(HUD_CX, 8U,   "NEXT",  COLOR_TEXT,   COLOR_BG);
    ST7735_DrawStringCentered(HUD_CX, 49U,  "HOLD",  COLOR_TEXT,   COLOR_BG);
    ST7735_DrawStringCentered(HUD_CX, 91U,  "SCORE", COLOR_TEXT,   COLOR_BG);
    ST7735_DrawStringCentered(HUD_CX, 114U, "LEVEL", COLOR_YELLOW, COLOR_BG);
    ST7735_DrawStringCentered(HUD_CX, 137U, "LINES", COLOR_CYAN,   COLOR_BG);

    /* Playfield frame */
    ST7735_DrawRect((uint16_t)(PF_X - 1U), (uint16_t)(PF_Y - 1U),
                    (uint16_t)(PF_W + 2U), (uint16_t)(PF_H + 2U), COLOR_BORDER);

    invalidate_cache();
    UI_RenderPlayingDirty(game);
}

void UI_RenderPlayingDirty(const TetrisGame_t *game) {
    uint8_t curr[BOARD_HEIGHT][BOARD_WIDTH];
    memcpy(curr, game->board, sizeof(curr));

    /* Overlay ghost piece (encoded as 9..15) */
    int8_t gy = Tetris_GetGhostY(game);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (TETROMINO_SHAPES[game->current.type][game->current.rot][r][c] != 0U) {
                int bx = (int)game->current.x + c;
                int by = (int)gy + r;
                if (by >= 0 && by < BOARD_HEIGHT && bx >= 0 && bx < BOARD_WIDTH) {
                    if (curr[by][bx] == 0U) {
                        curr[by][bx] = (uint8_t)(9U + game->current.type);
                    }
                }
            }
        }
    }

    /* Overlay active piece (encoded as 1..7) */
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (TETROMINO_SHAPES[game->current.type][game->current.rot][r][c] != 0U) {
                int bx = (int)game->current.x + c;
                int by = (int)game->current.y + r;
                if (by >= 0 && by < BOARD_HEIGHT && bx >= 0 && bx < BOARD_WIDTH) {
                    curr[by][bx] = (uint8_t)(game->current.type + 1U);
                }
            }
        }
    }

    /* Transmit only cells that changed since last frame (dirty-cell update) */
    for (uint8_t y = 0U; y < BOARD_HEIGHT; y++) {
        for (uint8_t x = 0U; x < BOARD_WIDTH; x++) {
            if (curr[y][x] != s_prev_cells[y][x]) {
                draw_board_cell(x, y, curr[y][x]);
                s_prev_cells[y][x] = curr[y][x];
            }
        }
    }

    /* Update HUD elements only when changed */
    if (game->hold_piece != s_prev_hold) {
        draw_preview_box(HOLD_BOX_X, HOLD_BOX_Y, game->hold_piece);
        s_prev_hold = game->hold_piece;
    }

    if (game->next_piece != s_prev_next) {
        draw_preview_box(NEXT_BOX_X, NEXT_BOX_Y, (int8_t)game->next_piece);
        s_prev_next = game->next_piece;
    }

    char buf[8];
    if (game->score != s_prev_score) {
        format_uint_padded(game->score, 6U, buf);
        ST7735_DrawStringCentered(HUD_CX, 100U, buf, COLOR_GREEN, COLOR_BG);
        s_prev_score = game->score;
    }

    if (game->level != s_prev_level) {
        format_uint_padded(game->level, 2U, buf);
        ST7735_DrawStringCentered(HUD_CX, 123U, buf, COLOR_YELLOW, COLOR_BG);
        s_prev_level = game->level;
    }

    if (game->lines != s_prev_lines) {
        format_uint_padded(game->lines, 3U, buf);
        ST7735_DrawStringCentered(HUD_CX, 146U, buf, COLOR_CYAN, COLOR_BG);
        s_prev_lines = game->lines;
    }
}

void UI_RenderPauseOverlay(void) {
    uint16_t bx = (uint16_t)(PF_X + 3U);
    uint16_t by = 54U;
    uint16_t bw = (uint16_t)(PF_W - 6U);
    uint16_t bh = 46U;

    ST7735_FillRect(bx, by, bw, bh, COLOR_PANEL);
    ST7735_DrawRect(bx, by, bw, bh, COLOR_YELLOW);
    ST7735_DrawStringCentered((uint16_t)(PF_X + PF_W / 2U), (uint16_t)(by + 6U),
                              "PAUSE", COLOR_YELLOW, COLOR_PANEL);
    ST7735_DrawStringCentered((uint16_t)(PF_X + PF_W / 2U), (uint16_t)(by + 20U),
                              "STA:RUN", COLOR_TEXT, COLOR_PANEL);
    ST7735_DrawStringCentered((uint16_t)(PF_X + PF_W / 2U), (uint16_t)(by + 33U),
                              "SEL:RST", COLOR_TEXT, COLOR_PANEL);
}

void UI_RenderGameOver(const TetrisGame_t *game) {
    uint16_t bx = (uint16_t)(PF_X + 3U);
    uint16_t by = 48U;
    uint16_t bw = (uint16_t)(PF_W - 6U);
    uint16_t bh = 62U;

    char buf[8];
    format_uint_padded(game->score, 6U, buf);

    ST7735_FillRect(bx, by, bw, bh, COLOR_RED_BG);
    ST7735_DrawRect(bx, by, bw, bh, COLOR_RED);
    ST7735_DrawStringCentered((uint16_t)(PF_X + PF_W / 2U), (uint16_t)(by + 6U),
                              "GAMEOVER", COLOR_RED, COLOR_RED_BG);
    ST7735_DrawStringCentered((uint16_t)(PF_X + PF_W / 2U), (uint16_t)(by + 20U),
                              buf, COLOR_GREEN, COLOR_RED_BG);
    ST7735_DrawStringCentered((uint16_t)(PF_X + PF_W / 2U), (uint16_t)(by + 35U),
                              "SEL:RST", COLOR_TEXT, COLOR_RED_BG);
    ST7735_DrawStringCentered((uint16_t)(PF_X + PF_W / 2U), (uint16_t)(by + 48U),
                              "STA:MENU", COLOR_TEXT, COLOR_RED_BG);
}
