/* portrait.h - drawing for the Staplez Studio screens, shared by the serial adapter and the USBi firmware.
 *
 * The pictures are drawn upright on a 64 x 128 portrait canvas (x 0..63, y 0..127) and sent to a 128 x 64 panel
 * mounted with the board turned a quarter turn clockwise (the PJ26's USB-C at the top):
 *     panel column = portrait y,   panel row = 63 - portrait x.
 * Only pages/column ranges that changed since the last send are written, so an animation costs a few hundred I2C bytes per frame
 * and the USB loop keeps running. Each firmware's OLED driver provides oled_write_span().                                   */
#pragma once
#include <stdint.h>
#include "pg_font.h"
#include "font5x7.h"

void oled_write_span(uint8_t page, uint8_t col, const uint8_t *d, uint8_t n);   /* page 0..7, column 0..127, n <= 128 */

static uint8_t pg_fb[8][128];          /* what we want on the glass */
static uint8_t pg_sh[8][128];          /* what is on the glass */
static uint8_t pg_need;                /* bit per page: glass content unknown, send the whole page (scr_init sets all) */
static uint8_t pg_next;

static void pg_clear(void) { for (int p = 0; p < 8; p++) for (int c = 0; c < 128; c++) pg_fb[p][c] = 0; }
static void pg_put(int x, int y, int v)
{
  if ((unsigned)x > 63u || (unsigned)y > 127u) return;
  uint8_t *b = &pg_fb[(63 - x) >> 3][y]; uint8_t m = (uint8_t)(1u << ((63 - x) & 7));
  if (v) *b |= m; else *b &= (uint8_t)~m;
}
static void pg_rect(int x0, int y0, int x1, int y1, int v) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) pg_put(x, y, v); }
static void pg_outline(int x0, int y0, int x1, int y1) { pg_rect(x0, y0, x1, y1, 1); pg_rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 0); }

static int pg_len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static int pg_text5(int x, int y, const char *s, int v)       /* 5x7 font, advance 6 */
{
  for (; *s; s++, x += 6) {
    unsigned ch = (unsigned char)*s; if (ch < 32 || ch > 126) continue;
    for (int c = 0; c < 5; c++) for (int r = 0; r < 7; r++) if ((font5x7[ch - 32][c] >> r) & 1) pg_put(x + c, y + r, v);
  }
  return x;
}
static int pg_text4(int x, int y, const char *s, int v)       /* 3x5 font, advance 4 */
{
  for (; *s; s++, x += 4) {
    unsigned ch = (unsigned char)*s; if (ch < 32 || ch > 90) continue;
    for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) if ((pg_g5[ch - 32][r] >> (2 - c)) & 1) pg_put(x + c, y + r, v);
  }
  return x;
}
static void pg_c5(int y, const char *s) { pg_text5((64 - (6 * pg_len(s) - 1)) / 2, y, s, 1); }   /* centred on the canvas */
static void pg_c4(int y, const char *s) { pg_text4((64 - (4 * pg_len(s) - 1)) / 2, y, s, 1); }
static void pg_blit(const uint8_t *panel_pages) { for (int p = 0; p < 8; p++) for (int c = 0; c < 128; c++) pg_fb[p][c] = panel_pages[p * 128 + c]; }

/* Send one changed span (at most one page) to the glass. Returns 1 if something was sent, 0 if the glass is up to date. */
static int pg_step(void)
{
  for (int k = 0; k < 8; k++) {
    uint8_t p = (uint8_t)((pg_next + k) & 7);
    int lo = -1, hi = -1;
    if (pg_need & (1u << p)) { lo = 0; hi = 127; pg_need &= (uint8_t)~(1u << p); }
    else for (int i = 0; i < 128; i++) if (pg_fb[p][i] != pg_sh[p][i]) { if (lo < 0) lo = i; hi = i; }
    if (lo < 0) continue;
    oled_write_span(p, (uint8_t)lo, &pg_fb[p][lo], (uint8_t)(hi - lo + 1));
    for (int i = lo; i <= hi; i++) pg_sh[p][i] = pg_fb[p][i];
    pg_next = (uint8_t)((p + 1) & 7);
    return 1;
  }
  return 0;
}
static void pg_flush_all(void) { while (pg_step()) { } }
