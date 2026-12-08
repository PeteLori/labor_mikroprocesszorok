/* ssd1306.h - minimalis SSD1306 128x64 I2C OLED meghajto (HAL) */
#ifndef SSD1306_H
#define SSD1306_H

#include "main.h"
#include <stdint.h>

#define SSD1306_WIDTH     128
#define SSD1306_HEIGHT    64
#define SSD1306_I2C_ADDR  (0x3C << 1)   /* ha nem megy, probald: (0x3D << 1) */

HAL_StatusTypeDef ssd1306_init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef ssd1306_update(void);          /* framebuffer -> kijelzo */

void ssd1306_clear(void);
void ssd1306_pixel(int x, int y, uint8_t on);
void ssd1306_fill_rect(int x, int y, int w, int h, uint8_t on);
void ssd1306_string(int x, int y, const char *s, int scale); /* 5x7 font, scale 1..4 */

#endif
