/* ssd1306.c - minimalis SSD1306 128x64 I2C OLED meghajto (HAL)
 * A rajzolas egy 1 KB-os RAM framebufferbe tortenik,
 * az ssd1306_update() kuldi ki egyben I2C-n.
 */
#include "ssd1306.h"
#include <string.h>

static I2C_HandleTypeDef *s_i2c;
static uint8_t s_buf[SSD1306_WIDTH * SSD1306_HEIGHT / 8];

/* 5x7 font, oszloponkent, bit0 = felso sor */
typedef struct { char c; uint8_t col[5]; } glyph_t;
static const glyph_t s_font[] = {
    {' ', {0x00,0x00,0x00,0x00,0x00}}, {'!', {0x00,0x00,0x5F,0x00,0x00}},
    {'-', {0x08,0x08,0x08,0x08,0x08}}, {':', {0x00,0x36,0x36,0x00,0x00}},
    {'=', {0x14,0x14,0x14,0x14,0x14}},
    {'0', {0x3E,0x51,0x49,0x45,0x3E}}, {'1', {0x00,0x42,0x7F,0x40,0x00}},
    {'2', {0x42,0x61,0x51,0x49,0x46}}, {'3', {0x21,0x41,0x45,0x4B,0x31}},
    {'4', {0x18,0x14,0x12,0x7F,0x10}}, {'5', {0x27,0x45,0x45,0x45,0x39}},
    {'6', {0x3C,0x4A,0x49,0x49,0x30}}, {'7', {0x01,0x71,0x09,0x05,0x03}},
    {'8', {0x36,0x49,0x49,0x49,0x36}}, {'9', {0x06,0x49,0x49,0x29,0x1E}},
    {'A', {0x7E,0x11,0x11,0x11,0x7E}}, {'B', {0x7F,0x49,0x49,0x49,0x36}},
    {'C', {0x3E,0x41,0x41,0x41,0x22}}, {'D', {0x7F,0x41,0x41,0x22,0x1C}},
    {'E', {0x7F,0x49,0x49,0x49,0x41}}, {'F', {0x7F,0x09,0x09,0x01,0x01}},
    {'G', {0x3E,0x41,0x41,0x51,0x32}}, {'H', {0x7F,0x08,0x08,0x08,0x7F}},
    {'I', {0x00,0x41,0x7F,0x41,0x00}}, {'J', {0x20,0x40,0x41,0x3F,0x01}},
    {'K', {0x7F,0x08,0x14,0x22,0x41}}, {'L', {0x7F,0x40,0x40,0x40,0x40}},
    {'M', {0x7F,0x02,0x04,0x02,0x7F}}, {'N', {0x7F,0x04,0x08,0x10,0x7F}},
    {'O', {0x3E,0x41,0x41,0x41,0x3E}}, {'P', {0x7F,0x09,0x09,0x09,0x06}},
    {'Q', {0x3E,0x41,0x51,0x21,0x5E}}, {'R', {0x7F,0x09,0x19,0x29,0x46}},
    {'S', {0x46,0x49,0x49,0x49,0x31}}, {'T', {0x01,0x01,0x7F,0x01,0x01}},
    {'U', {0x3F,0x40,0x40,0x40,0x3F}}, {'V', {0x1F,0x20,0x40,0x20,0x1F}},
    {'W', {0x7F,0x20,0x18,0x20,0x7F}}, {'X', {0x63,0x14,0x08,0x14,0x63}},
    {'Y', {0x03,0x04,0x78,0x04,0x03}}, {'Z', {0x61,0x51,0x49,0x45,0x43}},
};

static HAL_StatusTypeDef cmd(uint8_t c)
{
    /* 0x00 vezerlo bajt = parancs */
    return HAL_I2C_Mem_Write(s_i2c, SSD1306_I2C_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT, &c, 1, 10);
}

HAL_StatusTypeDef ssd1306_init(I2C_HandleTypeDef *hi2c)
{
    static const uint8_t init_seq[] = {
        0xAE,             /* kijelzo ki */
        0xD5, 0x80,       /* orajel oszto */
        0xA8, 0x3F,       /* multiplex: 64 sor */
        0xD3, 0x00,       /* offset 0 */
        0x40,             /* start line 0 */
        0x8D, 0x14,       /* belso charge pump be */
        0x20, 0x00,       /* vizszintes cimzes */
        0xA1,             /* oszlop tukrozes */
        0xC8,             /* sor scan forditva */
        0xDA, 0x12,       /* COM pin konfig */
        0x81, 0xCF,       /* kontraszt */
        0xD9, 0xF1,       /* precharge */
        0xDB, 0x40,       /* VCOMH */
        0xA4,             /* RAM tartalom megjelenitese */
        0xA6,             /* normal (nem invertalt) */
        0x2E,             /* scroll ki */
        0xAF              /* kijelzo be */
    };

    s_i2c = hi2c;
    HAL_Delay(100);  /* OLED bekapcsolasi ido */

    if (HAL_I2C_IsDeviceReady(s_i2c, SSD1306_I2C_ADDR, 3, 50) != HAL_OK)
        return HAL_ERROR;

    for (unsigned i = 0; i < sizeof(init_seq); i++)
        if (cmd(init_seq[i]) != HAL_OK)
            return HAL_ERROR;

    ssd1306_clear();
    return ssd1306_update();
}

HAL_StatusTypeDef ssd1306_update(void)
{
    if (s_i2c == NULL) return HAL_ERROR;
    cmd(0x21); cmd(0); cmd(SSD1306_WIDTH - 1);        /* oszlop tartomany */
    cmd(0x22); cmd(0); cmd(SSD1306_HEIGHT / 8 - 1);   /* lap tartomany */
    /* 0x40 vezerlo bajt = adat */
    return HAL_I2C_Mem_Write(s_i2c, SSD1306_I2C_ADDR, 0x40, I2C_MEMADD_SIZE_8BIT,
                             s_buf, sizeof(s_buf), 100);
}

void ssd1306_clear(void)
{
    memset(s_buf, 0, sizeof(s_buf));
}

void ssd1306_pixel(int x, int y, uint8_t on)
{
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) return;
    uint8_t *p = &s_buf[x + (y / 8) * SSD1306_WIDTH];
    if (on) *p |=  (uint8_t)(1u << (y & 7));
    else    *p &= (uint8_t)~(1u << (y & 7));
}

void ssd1306_fill_rect(int x, int y, int w, int h, uint8_t on)
{
    for (int i = x; i < x + w; i++)
        for (int j = y; j < y + h; j++)
            ssd1306_pixel(i, j, on);
}

static const uint8_t *find_glyph(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    for (unsigned i = 0; i < sizeof(s_font) / sizeof(s_font[0]); i++)
        if (s_font[i].c == c) return s_font[i].col;
    return s_font[0].col;  /* ismeretlen -> szokoz */
}

static void draw_char(int x, int y, char c, int scale)
{
    const uint8_t *g = find_glyph(c);
    for (int col = 0; col < 5; col++)
        for (int row = 0; row < 7; row++)
            if (g[col] & (1u << row))
                ssd1306_fill_rect(x + col * scale, y + row * scale, scale, scale, 1);
}

void ssd1306_string(int x, int y, const char *s, int scale)
{
    if (scale < 1) scale = 1;
    while (*s) {
        draw_char(x, y, *s++, scale);
        x += 6 * scale;
    }
}
