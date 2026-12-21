/*
 * File: src/tft.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#include "stm32f4xx.h"
#include "gpio.h"
#include "tim.h"
#include "tft.h"

/* ST7735 command opcodes */
#define ST7735_SWRESET  0x01U
#define ST7735_SLPOUT   0x11U
#define ST7735_NORON    0x13U
#define ST7735_INVOFF   0x20U
#define ST7735_DISPON   0x29U
#define ST7735_CASET    0x2AU
#define ST7735_RASET    0x2BU
#define ST7735_RAMWR    0x2CU
#define ST7735_MADCTL   0x36U
#define ST7735_COLMOD   0x3AU
#define ST7735_FRMCTR1  0xB1U
#define ST7735_FRMCTR2  0xB2U
#define ST7735_FRMCTR3  0xB3U
#define ST7735_INVCTR   0xB4U
#define ST7735_PWCTR1   0xC0U
#define ST7735_PWCTR2   0xC1U
#define ST7735_PWCTR3   0xC2U
#define ST7735_PWCTR4   0xC3U
#define ST7735_PWCTR5   0xC4U
#define ST7735_VMCTR1   0xC5U
#define ST7735_GMCTRP1  0xE0U
#define ST7735_GMCTRN1  0xE1U

/* Compact 5x7 ASCII bitmap font (columns, LSB = top row), chars 0x20 (' ') .. 0x5F ('_') */
static const uint8_t FONT5X7[64][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* ' ' */
    {0x00, 0x00, 0x5F, 0x00, 0x00}, /* '!' */
    {0x00, 0x07, 0x00, 0x07, 0x00}, /* '"' */
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, /* '#' */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, /* '$' */
    {0x23, 0x13, 0x08, 0x64, 0x62}, /* '%' */
    {0x36, 0x49, 0x55, 0x22, 0x50}, /* '&' */
    {0x00, 0x05, 0x03, 0x00, 0x00}, /* ''' */
    {0x00, 0x1C, 0x22, 0x41, 0x00}, /* '(' */
    {0x00, 0x41, 0x22, 0x1C, 0x00}, /* ')' */
    {0x14, 0x08, 0x3E, 0x08, 0x14}, /* '*' */
    {0x08, 0x08, 0x3E, 0x08, 0x08}, /* '+' */
    {0x00, 0x50, 0x30, 0x00, 0x00}, /* ',' */
    {0x08, 0x08, 0x08, 0x08, 0x08}, /* '-' */
    {0x00, 0x60, 0x60, 0x00, 0x00}, /* '.' */
    {0x20, 0x10, 0x08, 0x04, 0x02}, /* '/' */
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* '0' */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* '1' */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* '2' */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* '3' */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* '4' */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* '5' */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* '6' */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* '7' */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* '8' */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* '9' */
    {0x00, 0x36, 0x36, 0x00, 0x00}, /* ':' */
    {0x00, 0x56, 0x36, 0x00, 0x00}, /* ';' */
    {0x08, 0x14, 0x22, 0x41, 0x00}, /* '<' */
    {0x14, 0x14, 0x14, 0x14, 0x14}, /* '=' */
    {0x00, 0x41, 0x22, 0x14, 0x08}, /* '>' */
    {0x02, 0x01, 0x51, 0x09, 0x06}, /* '?' */
    {0x32, 0x49, 0x79, 0x41, 0x3E}, /* '@' */
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, /* 'A' */
    {0x7F, 0x49, 0x49, 0x49, 0x36}, /* 'B' */
    {0x3E, 0x41, 0x41, 0x41, 0x22}, /* 'C' */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* 'D' */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* 'E' */
    {0x7F, 0x09, 0x09, 0x09, 0x01}, /* 'F' */
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, /* 'G' */
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, /* 'H' */
    {0x00, 0x41, 0x7F, 0x41, 0x00}, /* 'I' */
    {0x20, 0x40, 0x41, 0x3F, 0x01}, /* 'J' */
    {0x7F, 0x08, 0x14, 0x22, 0x41}, /* 'K' */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* 'L' */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, /* 'M' */
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, /* 'N' */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* 'O' */
    {0x7F, 0x09, 0x09, 0x09, 0x06}, /* 'P' */
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, /* 'Q' */
    {0x7F, 0x09, 0x19, 0x29, 0x46}, /* 'R' */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* 'S' */
    {0x01, 0x01, 0x7F, 0x01, 0x01}, /* 'T' */
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, /* 'U' */
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, /* 'V' */
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, /* 'W' */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* 'X' */
    {0x07, 0x08, 0x70, 0x08, 0x07}, /* 'Y' */
    {0x61, 0x51, 0x49, 0x45, 0x43}, /* 'Z' */
    {0x00, 0x7F, 0x41, 0x41, 0x00}, /* '[' */
    {0x02, 0x04, 0x08, 0x10, 0x20}, /* '\' */
    {0x00, 0x41, 0x41, 0x7F, 0x00}, /* ']' */
    {0x04, 0x02, 0x01, 0x02, 0x04}, /* '^' */
    {0x40, 0x40, 0x40, 0x40, 0x40}  /* '_' */
};

static inline void spi1_tx_byte(uint8_t byte) {
    while ((SPI1->SR & SPI_SR_TXE) == 0U) {
    }
    *(volatile uint8_t *)&SPI1->DR = byte;
}

static inline void spi1_wait_idle(void) {
    while ((SPI1->SR & SPI_SR_TXE) == 0U) {
    }
    while ((SPI1->SR & SPI_SR_BSY) != 0U) {
    }
}

static void st7735_write_cmd(uint8_t cmd) {
    TFT_CS_LOW();
    TFT_DC_LOW();
    spi1_tx_byte(cmd);
    spi1_wait_idle();
    TFT_CS_HIGH();
}

static void st7735_write_data(const uint8_t *data, uint32_t len) {
    TFT_CS_LOW();
    TFT_DC_HIGH();
    for (uint32_t i = 0U; i < len; i++) {
        spi1_tx_byte(data[i]);
    }
    spi1_wait_idle();
    TFT_CS_HIGH();
}

static void st7735_write_cmd_data(uint8_t cmd, const uint8_t *data, uint32_t len) {
    TFT_CS_LOW();
    TFT_DC_LOW();
    spi1_tx_byte(cmd);
    spi1_wait_idle();
    if (len > 0U && data != 0) {
        TFT_DC_HIGH();
        for (uint32_t i = 0U; i < len; i++) {
            spi1_tx_byte(data[i]);
        }
        spi1_wait_idle();
    }
    TFT_CS_HIGH();
}

void SPI1_Config(void) {
    /* Enable SPI1 clock on APB2 (100 MHz) */
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    (void)RCC->APB2ENR;

    /* Reset CR1 before configuring */
    SPI1->CR1 = 0U;

    /*
     * Master mode (MSTR = 1)
     * Baud rate = f_PCLK2 / 8 = 100 MHz / 8 = 12.5 MHz (BR[2:0] = 010b = SPI_CR1_BR_1)
     * Clock polarity CPOL = 0, phase CPHA = 0 (SPI Mode 0)
     * Software slave management (SSM = 1, SSI = 1) so PA4 can be used as EXTI4 Button B
     * 8-bit data frame (DFF = 0), MSB first (LSBFIRST = 0)
     */
    SPI1->CR1 = SPI_CR1_MSTR
              | SPI_CR1_BR_1
              | SPI_CR1_SSM
              | SPI_CR1_SSI;

    /* Enable SPI1 */
    SPI1->CR1 |= SPI_CR1_SPE;
}

void ST7735_Init(void) {
    static const uint8_t frmctr1[] = { 0x01U, 0x2CU, 0x2DU };
    static const uint8_t frmctr2[] = { 0x01U, 0x2CU, 0x2DU };
    static const uint8_t frmctr3[] = { 0x01U, 0x2CU, 0x2DU, 0x01U, 0x2CU, 0x2DU };
    static const uint8_t invctr[]  = { 0x07U };
    static const uint8_t pwctr1[]  = { 0xA2U, 0x02U, 0x84U };
    static const uint8_t pwctr2[]  = { 0xC5U };
    static const uint8_t pwctr3[]  = { 0x0AU, 0x00U };
    static const uint8_t pwctr4[]  = { 0x8AU, 0x2AU };
    static const uint8_t pwctr5[]  = { 0x8AU, 0xEEU };
    static const uint8_t vmctr1[]  = { 0x0EU };
    static const uint8_t madctl[]  = { ST7735_MADCTL_LANDSCAPE };
    static const uint8_t colmod[]  = { 0x05U }; /* 16-bit RGB565 */
    static const uint8_t gmctrp1[] = {
        0x02U, 0x1CU, 0x07U, 0x12U, 0x37U, 0x32U, 0x29U, 0x2DU,
        0x29U, 0x25U, 0x2BU, 0x39U, 0x00U, 0x01U, 0x03U, 0x10U
    };
    static const uint8_t gmctrn1[] = {
        0x03U, 0x1DU, 0x07U, 0x06U, 0x2EU, 0x2CU, 0x29U, 0x2DU,
        0x2EU, 0x2EU, 0x37U, 0x3FU, 0x00U, 0x00U, 0x02U, 0x10U
    };

    /* Hardware reset pulse */
    TFT_CS_HIGH();
    TFT_RST_HIGH();
    TIM4_DelayMs(10U);
    TFT_RST_LOW();
    TIM4_DelayMs(10U);
    TFT_RST_HIGH();
    TIM4_DelayMs(120U);

    st7735_write_cmd(ST7735_SWRESET);
    TIM4_DelayMs(150U);

    st7735_write_cmd(ST7735_SLPOUT);
    TIM4_DelayMs(120U);

    st7735_write_cmd_data(ST7735_FRMCTR1, frmctr1, sizeof(frmctr1));
    st7735_write_cmd_data(ST7735_FRMCTR2, frmctr2, sizeof(frmctr2));
    st7735_write_cmd_data(ST7735_FRMCTR3, frmctr3, sizeof(frmctr3));
    st7735_write_cmd_data(ST7735_INVCTR,  invctr,  sizeof(invctr));
    st7735_write_cmd_data(ST7735_PWCTR1,  pwctr1,  sizeof(pwctr1));
    st7735_write_cmd_data(ST7735_PWCTR2,  pwctr2,  sizeof(pwctr2));
    st7735_write_cmd_data(ST7735_PWCTR3,  pwctr3,  sizeof(pwctr3));
    st7735_write_cmd_data(ST7735_PWCTR4,  pwctr4,  sizeof(pwctr4));
    st7735_write_cmd_data(ST7735_PWCTR5,  pwctr5,  sizeof(pwctr5));
    st7735_write_cmd_data(ST7735_VMCTR1,  vmctr1,  sizeof(vmctr1));

    st7735_write_cmd(ST7735_INVOFF);
    st7735_write_cmd_data(ST7735_MADCTL, madctl, sizeof(madctl));
    st7735_write_cmd_data(ST7735_COLMOD, colmod, sizeof(colmod));

    st7735_write_cmd_data(ST7735_GMCTRP1, gmctrp1, sizeof(gmctrp1));
    st7735_write_cmd_data(ST7735_GMCTRN1, gmctrn1, sizeof(gmctrn1));

    st7735_write_cmd(ST7735_NORON);
    TIM4_DelayMs(10U);

    st7735_write_cmd(ST7735_DISPON);
    TIM4_DelayMs(100U);
}

void ST7735_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint16_t sx0 = (uint16_t)(x0 + ST7735_XSTART);
    uint16_t sx1 = (uint16_t)(x1 + ST7735_XSTART);
    uint16_t sy0 = (uint16_t)(y0 + ST7735_YSTART);
    uint16_t sy1 = (uint16_t)(y1 + ST7735_YSTART);

    uint8_t caset[4] = {
        (uint8_t)(sx0 >> 8U), (uint8_t)(sx0 & 0xFFU),
        (uint8_t)(sx1 >> 8U), (uint8_t)(sx1 & 0xFFU)
    };
    uint8_t raset[4] = {
        (uint8_t)(sy0 >> 8U), (uint8_t)(sy0 & 0xFFU),
        (uint8_t)(sy1 >> 8U), (uint8_t)(sy1 & 0xFFU)
    };

    st7735_write_cmd_data(ST7735_CASET, caset, 4U);
    st7735_write_cmd_data(ST7735_RASET, raset, 4U);
    st7735_write_cmd(ST7735_RAMWR);
}

void ST7735_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (w == 0U || h == 0U || x >= TFT_WIDTH || y >= TFT_HEIGHT) {
        return;
    }
    if ((uint32_t)x + w > TFT_WIDTH) {
        w = (uint16_t)(TFT_WIDTH - x);
    }
    if ((uint32_t)y + h > TFT_HEIGHT) {
        h = (uint16_t)(TFT_HEIGHT - y);
    }

    ST7735_SetAddressWindow(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));

    uint8_t hi = (uint8_t)(color >> 8U);
    uint8_t lo = (uint8_t)(color & 0xFFU);
    uint32_t count = (uint32_t)w * (uint32_t)h;

    TFT_CS_LOW();
    TFT_DC_HIGH();
    for (uint32_t i = 0U; i < count; i++) {
        spi1_tx_byte(hi);
        spi1_tx_byte(lo);
    }
    spi1_wait_idle();
    TFT_CS_HIGH();
}

void ST7735_FillScreen(uint16_t color) {
    ST7735_FillRect(0U, 0U, TFT_WIDTH, TFT_HEIGHT, color);
}

void ST7735_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (w == 0U || h == 0U) {
        return;
    }
    ST7735_FillRect(x, y, w, 1U, color);
    ST7735_FillRect(x, (uint16_t)(y + h - 1U), w, 1U, color);
    ST7735_FillRect(x, y, 1U, h, color);
    ST7735_FillRect((uint16_t)(x + w - 1U), y, 1U, h, color);
}

void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
    if (x >= TFT_WIDTH || y >= TFT_HEIGHT) {
        return;
    }
    uint8_t data[2] = { (uint8_t)(color >> 8U), (uint8_t)(color & 0xFFU) };
    ST7735_SetAddressWindow(x, y, x, y);
    st7735_write_data(data, 2U);
}

void ST7735_DrawChar(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg) {
    if (x + 6U > TFT_WIDTH || y + 7U > TFT_HEIGHT) {
        return;
    }
    if (ch >= 'a' && ch <= 'z') {
        ch = (char)(ch - ('a' - 'A'));
    }
    uint8_t idx = (ch >= 0x20 && ch <= 0x5F) ? (uint8_t)(ch - 0x20) : 0U;
    const uint8_t *glyph = FONT5X7[idx];

    uint8_t fg_hi = (uint8_t)(fg >> 8U), fg_lo = (uint8_t)(fg & 0xFFU);
    uint8_t bg_hi = (uint8_t)(bg >> 8U), bg_lo = (uint8_t)(bg & 0xFFU);

    ST7735_SetAddressWindow(x, y, (uint16_t)(x + 5U), (uint16_t)(y + 6U));

    TFT_CS_LOW();
    TFT_DC_HIGH();
    for (uint8_t row = 0U; row < 7U; row++) {
        for (uint8_t col = 0U; col < 5U; col++) {
            bool on = (((glyph[col] >> row) & 0x01U) != 0U);
            spi1_tx_byte(on ? fg_hi : bg_hi);
            spi1_tx_byte(on ? fg_lo : bg_lo);
        }
        /* 1 px spacing column */
        spi1_tx_byte(bg_hi);
        spi1_tx_byte(bg_lo);
    }
    spi1_wait_idle();
    TFT_CS_HIGH();
}

void ST7735_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t fg, uint16_t bg) {
    uint16_t cx = x;
    while (*str != '\0') {
        if (cx + 6U > TFT_WIDTH) {
            break;
        }
        ST7735_DrawChar(cx, y, *str, fg, bg);
        cx = (uint16_t)(cx + 6U);
        str++;
    }
}

void ST7735_DrawStringCentered(uint16_t cx, uint16_t y, const char *str, uint16_t fg, uint16_t bg) {
    uint16_t len = 0U;
    while (str[len] != '\0') {
        len++;
    }
    uint16_t total_w = (uint16_t)(len * 6U);
    uint16_t x = (cx > total_w / 2U) ? (uint16_t)(cx - total_w / 2U) : 0U;
    ST7735_DrawString(x, y, str, fg, bg);
}
