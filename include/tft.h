/*
 * File: include/tft.h
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Bare-metal SPI1 driver for ST7735 1.8" TFT (160x128 landscape, RGB565).
 * SPI1 clock: APB2 (100 MHz) / 8 (BR = 010b) = 12.5 MHz, Mode 0 (CPOL=0, CPHA=0).
 */

#ifndef TFT_H
#define TFT_H

#include <stdint.h>

#define TFT_WIDTH  160U
#define TFT_HEIGHT 128U

/*
 * Panel-specific ST7735 tuning macros.
 * Depending on module tab color (Red/Green/Black), you may adjust:
 *   - ST7735_XSTART / ST7735_YSTART (typically 0,0 for red-tab or 1,2 / 2,1 for green-tab)
 *   - ST7735_MADCTL_LANDSCAPE:
 *       0xA0U = Landscape RGB (MY=1, MX=0, MV=1, RGB=0)
 *       0xA8U = Landscape BGR (if red and blue are swapped)
 *       0x60U = Landscape rotated 180 deg RGB
 *       0x68U = Landscape rotated 180 deg BGR
 */
#define ST7735_XSTART            0U
#define ST7735_YSTART            0U
#define ST7735_MADCTL_LANDSCAPE  0xA0U

/* Common RGB565 colors */
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8U) << 8U) | (((g) & 0xFCU) << 3U) | ((b) >> 3U)))

#define COLOR_BLACK   0x0000U
#define COLOR_WHITE   0xFFFFU
#define COLOR_BG      RGB565(12, 14, 22)
#define COLOR_FIELD   RGB565(8, 10, 16)
#define COLOR_PANEL   RGB565(18, 20, 30)
#define COLOR_BORDER  RGB565(120, 135, 165)
#define COLOR_GRID    RGB565(24, 28, 40)
#define COLOR_BEVEL   RGB565(235, 235, 235)
#define COLOR_DARK    RGB565(20, 20, 30)
#define COLOR_CYAN    RGB565(0, 220, 240)
#define COLOR_YELLOW  RGB565(245, 220, 40)
#define COLOR_GREEN   RGB565(50, 225, 110)
#define COLOR_RED     RGB565(235, 55, 65)
#define COLOR_RED_BG  RGB565(35, 12, 16)
#define COLOR_TEXT    RGB565(210, 220, 235)
#define COLOR_MUTED   RGB565(160, 175, 195)

void SPI1_Config(void);
void ST7735_Init(void);

void ST7735_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ST7735_FillScreen(uint16_t color);
void ST7735_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7735_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7735_DrawChar(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg);
void ST7735_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t fg, uint16_t bg);
void ST7735_DrawStringCentered(uint16_t cx, uint16_t y, const char *str, uint16_t fg, uint16_t bg);

#endif /* TFT_H */
