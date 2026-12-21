/*
 * File: include/ui.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Layout on 160x128 landscape ST7735:
 *   Left panel  (x: 0..49)           : HOLD preview, LEVEL, LINES
 *   Playfield   (x: 50..109, y: 4..123): 10x20 cells, 6x6 px each (dirty-cell updates)
 *   Right panel (x: 110..159)        : NEXT preview, SCORE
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
