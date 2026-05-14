/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : oled.h
  * @brief          : SSD1306 OLED 128x64 I2C driver for STM32F407
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __OLED_H
#define __OLED_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* OLED geometry */
#define OLED_WIDTH          128
#define OLED_HEIGHT         64
#define OLED_PAGES          (OLED_HEIGHT / 8)
#define OLED_FB_SIZE        (OLED_WIDTH * OLED_PAGES)

/* I2C address (7-bit: 0x3C, left-shifted: 0x78) */
#define OLED_I2C_ADDR       0x3C
#define OLED_I2C_ADDR_HS    (OLED_I2C_ADDR << 1)

/* Control byte */
#define OLED_CTRL_CMD       0x00
#define OLED_CTRL_DATA      0x40

/* ===== API Functions ===== */

void oled_init(I2C_HandleTypeDef *hi2c);
void oled_clear(void);
void oled_display(void);

/* Drawing primitives */
void oled_set_pixel(uint8_t x, uint8_t y, uint8_t color);
void oled_draw_char(uint8_t x, uint8_t y, char ch);
void oled_draw_string(uint8_t x, uint8_t y, const char *str);
void oled_draw_line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1);
void oled_fill_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);

/* Low-level I2C */
void oled_write_cmd(uint8_t cmd);
void oled_write_data(uint8_t data);
void oled_write_data_bulk(uint8_t *data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* __OLED_H */
