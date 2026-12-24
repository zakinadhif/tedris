/*
 * File: include/ui.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Layout on 128x160 portrait ST7735 (Game Boy style):
 *   Left Playfield  (x: 4..73, y: 10..149): 10x20 cells, 7x7 px each (70x140 px, dirty-cell)
 *   Right HUD Panel (x: 76..127)          : NEXT, HOLD, SCORE, LEVEL, LINES
 */

#ifndef UI_H
#define UI_H

#include "game.h"

void UI_RenderMenu(void);
void UI_RenderPlayingFull(const TetrisGame_t *game);
void UI_RenderPlayingDirty(const TetrisGame_t *game);
void UI_RenderPauseOverlay(void);
void UI_RenderGameOver(const TetrisGame_t *game);

#endif /* UI_H */
