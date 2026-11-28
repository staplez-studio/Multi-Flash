#ifndef OLED_H
#define OLED_H
/* 1.3" SH1106 128x64 I2C status screen on PB0 (SCL) / PB1 (SDA), bit-banged, text only (8 lines of 21 characters).
 * Drawn one page (about 5 ms) at a time so USB keeps being served. If no display answers it stays off. */
#include <stdint.h>
int  oled_init(void);                           /* 1 = display found */
void oled_line(uint8_t row, const char *text);  /* row 0..7; marks the page dirty only when the text changed */
void oled_flush(void);                          /* write every dirty page now (start-up only) */
void oled_step(void);                           /* call every loop: writes at most one dirty page */
void oled_fast(void);                           /* call once the clock runs at 72 MHz: speeds the bit-banged I2C up */
void oled_text_invalidate(void);                /* the text page is about to be shown again: redraw every row */
void oled_contrast(uint8_t v);                  /* 0x00..0xFF */
void oled_write_span(uint8_t page, uint8_t col, const uint8_t *d, uint8_t n);   /* raw columns of one page (graphic screens) */
#endif
