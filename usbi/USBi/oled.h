/* oled.h - text-only driver for a 128x64 I2C OLED (SH1106 or SSD1306), 8 lines x 21 characters. */
#pragma once
#include <stdint.h>
#define OLED_COLS 21
#define OLED_LINES 8
int  oled_init(void);                              /* returns 1 if a display answered, else 0 */
void oled_text_line(uint8_t line, const char *s);  /* redraws only if the text changed */
void oled_text_invalidate(void);                   /* the text page is about to be shown again: redraw every row */
void oled_contrast(uint8_t v);                     /* 0x00..0xFF */
void oled_write_span(uint8_t page, uint8_t col, const uint8_t *d, uint8_t n);   /* raw columns of one page (graphic screens) */
