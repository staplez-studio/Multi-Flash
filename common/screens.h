/* screens.h - the Staplez Studio screen flow, shared by the serial adapter (SCR_MODE 0) and the USBi firmware (SCR_MODE 1).
 *
 *   BOOT     STARTING + the mode name over the pipe animation, then straight into the saved mode (about 1.6 s)
 *   GUIDE    the pin guide you approved, with a live USB line at the bottom      <- where it rests
 *   STATUS   the detailed text page (the caller draws it)                         <- tap SW2 to flip GUIDE <-> STATUS
 *   FLASH    "FLASHING / DO NOT UNPLUG": computer -> our board -> target, with a live KB counter
 *   DONE     "ALL DONE! DISCONNECT DEVICE", then back to GUIDE (after ~20 s, or tap SW2)
 *   SWITCH   hold SW2: progress bar, "KEEP HOLDING"; reaching 100 % restarts into the other firmware; letting go cancels
 *   (dim)    after 3 minutes with nothing happening the screen dims to save the OLED; any activity or SW2 wakes it
 *
 * Only SW2 is used: tap = next page, hold = switch firmware. SW2 is ignored while FLASH is showing (do not interrupt a flash).
 * Flash detection: "activity" = bytes sent from the PC towards the target (adapter: PC->CAM bytes, USBi: bytes written to the DSP).
 * A burst of SCR_FLASH_MIN bytes within a few seconds starts FLASH; SCR_IDLE_DONE_MS of silence ends it.
 *
 * The including file must define SCR_MODE, then include this header once, and provide oled_write_span(), oled_contrast()
 * and oled_text_invalidate() in its OLED driver. Everything is drawn in the OS' normal landscape direction (128 x 64).                */
#pragma once
#include "portrait.h"

#ifndef SCR_MODE
#error "define SCR_MODE (0 = serial adapter, 1 = USBi) before including screens.h"
#endif
#ifndef SCR_FLASH_MIN
#define SCR_FLASH_MIN    (SCR_MODE ? 1024u : 2048u)   /* bytes in one burst that mean "a flash/download has started" */
#endif
#ifndef SCR_IDLE_DONE_MS
#define SCR_IDLE_DONE_MS (SCR_MODE ? 2000u : 2500u)   /* silence after a flash that means "finished" */
#endif
#define SCR_BURST_WIN_MS 4000u      /* the burst must arrive within this time (slider drags and typing stay below it) */
#define SCR_BURST_GAP_MS 5000u      /* a pause this long starts a new count */
#define SCR_BOOT_MS      1600u
#define SCR_DONE_SHOW_MS 20000u
#define SCR_TAP_MS       400u       /* a press shorter than this is a tap */
#define SCR_HOLD_MS      1800u      /* hold this long to switch firmware (the bar appears after SCR_TAP_MS) */
#define SCR_DIM_MS       180000u
#define SCR_CONTRAST     0xCFu
#define SCR_CONTRAST_DIM 0x10u

void oled_contrast(uint8_t v);
void oled_text_invalidate(void);

enum { SCR_USB_WAITING, SCR_USB_CONNECTING, SCR_USB_READY, SCR_USB_ACTIVE, SCR_USB_SUSPENDED };
enum { SCR_BOOT, SCR_GUIDE, SCR_STATUS, SCR_FLASH, SCR_DONE, SCR_SWITCH };
typedef struct {
  uint32_t ms;       /* free-running milliseconds */
  uint32_t bytes;    /* cumulative bytes sent from the PC towards the target */
  uint8_t  usb;      /* SCR_USB_* */
  uint8_t  sw;       /* SW2 is pressed */
} scr_in_t;

/* ---------- pieces of the flashing animation, laid out left to right: computer -> pipe -> our board -> pipe -> target ---------- */
#define SCR_X_MON   0     /* computer     x 0..19   */
#define SCR_X_PIPE1 21    /* first pipe   x 21..42  */
#define SCR_X_DEV   43    /* our board    x 43..78  */
#define SCR_X_PIPE2 79    /* second pipe  x 79..98  */
#define SCR_X_TGT   99    /* target       x 99..126 */

static void scr_monitor(uint32_t f, int active, int cy)
{
  int mx = SCR_X_MON, my = cy - 5;
  pg_rect(mx, my, mx + 19, my + 8, 1); pg_rect(mx + 2, my + 2, mx + 17, my + 6, 0);
  for (int k = 0; k < 2; k++) {
    int off = active ? (int)((f / 2 + (uint32_t)k * 3) % 5) : 0;
    for (int x = mx + 3 + off % 2; x < mx + 16; x += 5) pg_rect(x, my + 3 + k * 2, x + 2 < mx + 16 ? x + 2 : mx + 16, my + 3 + k * 2, 1);
  }
  if (active && (f / 3) % 2 == 0) pg_rect(mx + 14, my + 5, mx + 16, my + 5, 1);
  pg_rect(mx + 8, my + 9, mx + 11, my + 9, 1); pg_rect(mx + 4, my + 10, mx + 15, my + 10, 1);
}
static void scr_pipe(int x0, int x1, int cy)
{
  pg_rect(x0, cy - 6, x0 + 2, cy + 5, 1);
  pg_rect(x0 + 3, cy - 3, x1 - 3, cy - 3, 1); pg_rect(x0 + 3, cy + 2, x1 - 3, cy + 2, 1);
  pg_rect(x1 - 2, cy - 6, x1, cy + 5, 1);
  pg_rect(x0 + 1, cy - 5, x0 + 1, cy - 4, 0); pg_rect(x0 + 1, cy + 3, x0 + 1, cy + 4, 0);
}
static void scr_packet(int cx, int cy)
{
  static const uint8_t ab[4][2] = { {1, 2}, {0, 3}, {0, 3}, {1, 2} };
  for (int dx = 0; dx < 4; dx++) for (int y = cy - 2 + ab[dx][0]; y <= cy - 2 + ab[dx][1]; y++) pg_put(cx - 2 + dx, y, 1);
}
static void scr_device(int cy, int lit)          /* our board in the middle of the pipe */
{
  int x0 = SCR_X_DEV, y0 = cy - 14;
  pg_outline(x0, y0, x0 + 35, y0 + 27);
  pg_rect(x0, y0 + 8, x0 + 3, y0 + 19, 1); pg_rect(x0 + 1, y0 + 10, x0 + 2, y0 + 17, 0);              /* data in  */
  pg_rect(x0 + 32, y0 + 8, x0 + 35, y0 + 19, 1); pg_rect(x0 + 33, y0 + 10, x0 + 34, y0 + 17, 0);      /* data out */
  for (int x = x0 + 6; x < x0 + 30; x += 3) { pg_put(x, y0, 1); pg_put(x, y0 - 1, 1); pg_put(x, y0 + 27, 1); pg_put(x, y0 + 28, 1); }
  pg_outline(x0 + 10, y0 + 8, x0 + 25, y0 + 19);
  if (lit) pg_rect(x0 + 12, y0 + 10, x0 + 23, y0 + 17, 1);
  else for (int x = x0 + 12; x < x0 + 24; x += 2) pg_put(x, y0 + 13, 1);
  pg_outline(x0 + 29, y0 + 4, x0 + 33, y0 + 8);
  if (lit) pg_rect(x0 + 30, y0 + 5, x0 + 32, y0 + 7, 1);
  pg_put(x0 + 4, y0 + 4, 1); pg_put(x0 + 5, y0 + 4, 1);
}
static void scr_target(int cy, int hit, int done)
{
  int x0 = SCR_X_TGT, y0 = cy - 10;
  pg_outline(x0, y0, x0 + 27, y0 + 19);
  pg_rect(x0, y0 + 4, x0 + 3, y0 + 15, 1); pg_rect(x0 + 1, y0 + 6, x0 + 2, y0 + 13, 0);
  for (int x = x0 + 6; x < x0 + 26; x += 3) { pg_put(x, y0, 1); pg_put(x, y0 - 1, 1); pg_put(x, y0 + 19, 1); pg_put(x, y0 + 20, 1); }
  pg_outline(x0 + 8, y0 + 4, x0 + 23, y0 + 15);
  if (hit) pg_rect(x0 + 10, y0 + 6, x0 + 21, y0 + 13, 1);
  if (done) {
    static const uint8_t ck[8][2] = { {11,9}, {12,10}, {13,11}, {14,10}, {15,9}, {16,8}, {17,7}, {18,6} };
    for (int i = 0; i < 8; i++) { pg_put(x0 + ck[i][0], y0 + ck[i][1], 1); pg_put(x0 + ck[i][0], y0 + ck[i][1] + 1, 1); }
  }
}
static void scr_sparkle(int cx, int cy, uint32_t t)
{
  static const int8_t a[5][2] = { {0,0}, {1,0}, {-1,0}, {0,1}, {0,-1} };
  static const int8_t b[9][2] = { {0,0}, {1,1}, {-1,-1}, {1,-1}, {-1,1}, {2,0}, {-2,0}, {0,2}, {0,-2} };
  if (t % 2 == 0) for (int i = 0; i < 5; i++) pg_put(cx + a[i][0], cy + a[i][1], 1);
  else            for (int i = 0; i < 9; i++) pg_put(cx + b[i][0], cy + b[i][1], 1);
}
static int scr_utoa(char *o, uint32_t v, int width)   /* zero-padded to width digits (or more if needed) */
{
  char t[11]; int n = 0; do { t[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
  int len = 0; for (int i = n; i < width; i++) o[len++] = '0';
  while (n) o[len++] = t[--n];
  return len;
}
/* the chain: computer, pipe, board, pipe, target. Packets run through it; the board's chip lights while one passes through it. */
static void scr_chain(uint32_t f, int cy, int active, int npk, int done)
{
  scr_monitor(f, active, cy);
  scr_pipe(SCR_X_PIPE1, SCR_X_PIPE1 + 21, cy);
  scr_pipe(SCR_X_PIPE2, SCR_X_PIPE2 + 19, cy);
  int lit = 0, hit = 0;
  if (active) for (uint32_t k = 0; k < (uint32_t)npk; k++) {
    uint32_t t = (f * 2u + k * 9u) % (npk == 3 ? 27u : 20u);
    if (t < 11u) scr_packet(SCR_X_PIPE1 + 6 + (int)t, cy);
    else if (t < 17u) lit = 1;
    else { int cx = SCR_X_PIPE2 + 7 + (int)(t - 17u); if (cx <= SCR_X_PIPE2 + 12) scr_packet(cx, cy); if (cx >= SCR_X_PIPE2 + 10) hit = 1; }
  }
  scr_device(cy, lit);
  scr_target(cy, hit, done);
}

static void scr_draw_flash(uint32_t f, uint32_t sent_bytes)
{
  pg_clear();
  pg_text5(2, 1, "FLASHING", 1, 1);
  pg_text4(126 - pg_w4("DO NOT UNPLUG"), 3, "DO NOT UNPLUG", 1);
  pg_rect(0, 10, 127, 10, 1);
  scr_chain(f, 33, 1, 3, 0);
  char l[16]; int n = 0;
  { const char *s = "SENT "; while (*s) l[n++] = *s++; }
  uint32_t kb = sent_bytes / 1024u;
  if (kb < 1000u) { n += scr_utoa(l + n, kb, 3); l[n++] = ' '; l[n++] = 'K'; l[n++] = 'B'; }
  else { uint32_t mb10 = (sent_bytes / 104858u) % 1000u; n += scr_utoa(l + n, mb10 / 10u, 1); l[n++] = '.'; l[n++] = (char)('0' + mb10 % 10u); l[n++] = ' '; l[n++] = 'M'; l[n++] = 'B'; }
  l[n] = 0;
  pg_rect(0, 54, 127, 54, 1);
  pg_c4(58, l);
}
static void scr_draw_done(uint32_t f)
{
  pg_clear();
  pg_c5(1, "ALL DONE!", 2);
  pg_c5(18, "DISCONNECT DEVICE", 1);
  scr_chain(f, 48, 0, 0, 1);
  static const uint8_t sp[4][2] = { {8, 30}, {118, 28}, {114, 62}, {4, 62} };
  for (uint32_t k = 0; k < 4; k++) if ((f / 2 + k) % 3 == 0) scr_sparkle(sp[k][0], sp[k][1], f / 2 + k);
}

/* ---------- in-between screens ---------- */
static void scr_draw_boot(uint32_t f, uint32_t pct)
{
  (void)pct;
  pg_clear();
  pg_c5(1, "STARTING", 2);
  pg_c5(18, SCR_MODE ? "FLASHER EMULATOR" : "SERIAL FLASHER", 1);
  pg_text4(51, 27, "LOADING", 1);
  for (uint32_t d = 0; d < (f / 3u) % 4u; d++) pg_put(82 + (int)d * 3, 31, 1);                       /* animated dots */
  scr_chain(f, 48, 1, 2, 0);
}
static void scr_draw_switch(uint32_t pct, int restarting)
{
  pg_clear();
  if (restarting) { pg_c5(18, "RESTARTING", 2); pg_c4(42, "PLEASE WAIT"); return; }
  pg_c5(1, "SWITCHING", 2);
  pg_c5(18, SCR_MODE ? "TO UART ADAPTER" : "TO USBi", 1);
  pg_outline(4, 29, 123, 40);
  pg_rect(6, 31, 6 + (int)((115u * pct) / 100u), 38, 1);
  char l[5]; int n = scr_utoa(l, pct, 1); l[n++] = '%'; l[n] = 0;
  pg_c5(43, l, 1);
  pg_c4(52, "KEEP HOLDING TO SWITCH");
  pg_c4(58, "RELEASE TO CANCEL");
}
/* pin guide: play box (USBi) or lightning box (UART), big name, pins, live USB line */
static const uint32_t scr_bolt[22] = { 0x000000, 0x000000, 0x000000, 0x000600, 0x000600, 0x000E00, 0x000C00, 0x001C00, 0x003C00, 0x003F80, 0x007F80, 0x000F00, 0x000E00, 0x000E00, 0x000C00, 0x001800, 0x001800, 0x001000, 0x000000, 0x000000, 0x000000, 0x000000 };
static void scr_draw_guide(uint8_t usb)
{
  pg_clear();
  pg_text5(2, 1, "STAPLEZ STUDIO", 1, 1);
  pg_rect(0, 9, 127, 9, 1);
  pg_rect(3, 13, 24, 34, 1);
  if (SCR_MODE) for (int r = 0; r < 12; r++) { int half = r < 11 - r ? r : 11 - r; pg_rect(3 + 6, 13 + 5 + r, 3 + 6 + half + 1, 13 + 5 + r, 0); }   /* play triangle */
  else for (int y = 0; y < 22; y++) for (int x = 0; x < 22; x++) if ((scr_bolt[y] >> (21 - x)) & 1) pg_put(3 + x, 13 + y, 0);                 /* lightning bolt */
  pg_text5(27, 17, SCR_MODE ? "USBi" : "UART", 2, 1);
  const char *sub = SCR_MODE ? "EMULATOR" : "ADAPTER", *sub2 = SCR_MODE ? "PJ26 BLUE PILL" : "FOR ESP32-CAM";
  pg_text5(2 + (75 - pg_w5(sub, 1)) / 2, 37, sub, 1, 1);
  pg_text4(2 + (75 - pg_w4(sub2)) / 2, 47, sub2, 1);
  pg_rect(78, 11, 78, 51, 1);
  static const char *const pins[2][7] = {
    { "PA12 D+", "PA11 D-", "PB15 EN", "PB13 IO0", "PA3 RX", "PA2 TX", 0 },
    { "PA7 MOSI", "PA6 MISO", "PA5 CLK", "PA4 CS", "PA3 RST", "PA1 SDA", "PA0 SCL" } };
  for (int i = 0; i < 7 && pins[SCR_MODE][i]; i++) pg_text4(83, 11 + i * 6, pins[SCR_MODE][i], 1);
  static const char *const st[5] = { "WAITING", "CONNECT", "READY", SCR_MODE ? "ACTIVE" : "PORT OPEN", "SUSPENDED" };
  const char *stx = st[usb > 4 ? 0 : usb];
  pg_text4(126 - pg_w4(stx), 3, stx, 1);                          /* USB state: right end of the header band */
  pg_text4(2, 53, "TAP SW2: INFO", 1);                            /* the two button hints, same words in both modes */
  pg_text4(2, 59, "HOLD SW2: SWITCH EMULATOR", 1);
}

/* ---------- state machine ---------- */
static struct {
  uint8_t  st, prev, usb, cand, down, deb, wait_rel, dim, started, redraw, shown_usb;
  uint32_t t_tick, t_enter, t_frame, t_down, t_act, t_any, t_sess0, sess, last_bytes, sent, f;
} scr;

static void scr_enter(uint8_t st, uint32_t ms)
{
  if (scr.st == SCR_STATUS && st != SCR_STATUS) pg_need = 0xFF;      /* the text page wrote straight to the glass */
  if (st == SCR_STATUS && scr.st != SCR_STATUS) oled_text_invalidate();
  if (st != SCR_SWITCH) scr.prev = st;
  scr.st = st; scr.t_enter = ms; scr.t_frame = ms - 1000u; scr.redraw = 1; scr.f = 0;
}
static void scr_init(void) { scr.started = 0; scr.st = SCR_BOOT; pg_need = 0xFF; }
static int  scr_text_page(void) { return scr.st == SCR_STATUS; }
static int  scr_step(void) { if (scr.st == SCR_STATUS) return 0; pg_step(); return 1; }

/* Call every main-loop pass. Returns 1 when SW2 has been held long enough: the caller must switch firmware now. */
static int scr_tick(const scr_in_t *in)
{
  uint32_t ms = in->ms;
  if (!scr.started) {
    scr.started = 1; scr.t_tick = ms - 100u; scr.t_act = ms - 100000u; scr.t_any = ms; scr.last_bytes = in->bytes;
    scr.cand = scr.down = in->sw; scr.wait_rel = in->sw;               /* SW2 still held from the last switch: wait for let-go */
    scr_enter(SCR_BOOT, ms); scr.usb = 0xFF;
    oled_contrast(SCR_CONTRAST);
  }
  if ((uint32_t)(ms - scr.t_tick) < 10u) return 0;
  scr.t_tick = ms;

  /* -- activity: bytes moving from the PC towards the target -- */
  uint32_t delta = in->bytes - scr.last_bytes; scr.last_bytes = in->bytes;
  if (delta) {
    if (scr.st != SCR_FLASH && (!scr.sess || (uint32_t)(ms - scr.t_act) > SCR_BURST_GAP_MS || (uint32_t)(ms - scr.t_sess0) > SCR_BURST_WIN_MS)) { scr.sess = 0; scr.t_sess0 = ms; }
    scr.sess += delta; scr.t_act = ms; scr.t_any = ms;
    if (scr.st == SCR_FLASH) scr.sent += delta;
    else if (scr.sess >= SCR_FLASH_MIN && scr.st != SCR_SWITCH) { scr.sent = scr.sess; scr_enter(SCR_FLASH, ms); scr.sess = 0; scr.wait_rel = scr.down; }
  }
  if (scr.st == SCR_FLASH && (uint32_t)(ms - scr.t_act) > SCR_IDLE_DONE_MS) scr_enter(SCR_DONE, ms);
  if (scr.st == SCR_DONE && (uint32_t)(ms - scr.t_enter) > SCR_DONE_SHOW_MS) scr_enter(SCR_GUIDE, ms);

  /* -- SW2: debounce, then tap / hold -- */
  if (in->sw != scr.cand) { scr.cand = in->sw; scr.deb = 0; } else if (scr.deb < 255) scr.deb++;
  if (scr.deb >= 3 && scr.cand != scr.down) {
    scr.down = scr.cand; scr.t_any = ms;
    if (scr.wait_rel) { if (!scr.down) scr.wait_rel = 0; }
    else if (scr.down) { scr.t_down = ms; if (scr.st == SCR_FLASH) scr.wait_rel = 1; }       /* a press during a flash is ignored until let-go */
    else if (scr.st == SCR_SWITCH) scr_enter(scr.prev, ms);                                   /* let go early: cancel */
    else if ((uint32_t)(ms - scr.t_down) < SCR_TAP_MS) {                                       /* tap: next page */
      if (scr.st == SCR_GUIDE) scr_enter(SCR_STATUS, ms);
      else if (scr.st == SCR_STATUS || scr.st == SCR_DONE || scr.st == SCR_BOOT) scr_enter(SCR_GUIDE, ms);
    }
  }
  if (scr.down && !scr.wait_rel && scr.st != SCR_FLASH) {
    uint32_t held = ms - scr.t_down;
    if (scr.st != SCR_SWITCH && held >= SCR_TAP_MS) scr_enter(SCR_SWITCH, ms);
    if (scr.st == SCR_SWITCH && held >= SCR_HOLD_MS) {
      scr_draw_switch(100, 1); pg_flush_all();
      return 1;
    }
  }

  /* -- dim after a quiet spell -- */
  if (scr.dim && (uint32_t)(ms - scr.t_any) < SCR_DIM_MS) { scr.dim = 0; oled_contrast(SCR_CONTRAST); }
  else if (!scr.dim && (scr.st == SCR_GUIDE || scr.st == SCR_STATUS) && (uint32_t)(ms - scr.t_any) >= SCR_DIM_MS) { scr.dim = 1; oled_contrast(SCR_CONTRAST_DIM); }

  /* -- draw the current screen when it is due -- */
  uint32_t period = scr.st == SCR_FLASH ? 80u : scr.st == SCR_DONE ? 120u : scr.st == SCR_BOOT ? 80u : scr.st == SCR_SWITCH ? 50u : 0u;
  switch (scr.st) {
    case SCR_BOOT:
      if ((uint32_t)(ms - scr.t_enter) >= SCR_BOOT_MS) { scr_enter(SCR_GUIDE, ms); break; }
      if ((uint32_t)(ms - scr.t_frame) >= period) { scr.t_frame = ms; scr_draw_boot(scr.f++, (ms - scr.t_enter) * 100u / SCR_BOOT_MS); }
      break;
    case SCR_GUIDE:
      if (scr.redraw || in->usb != scr.shown_usb) { scr.redraw = 0; scr.shown_usb = in->usb; scr_draw_guide(in->usb); }
      break;
    case SCR_FLASH:
      if ((uint32_t)(ms - scr.t_frame) >= period) { scr.t_frame = ms; scr_draw_flash(scr.f++, scr.sent); }
      break;
    case SCR_DONE:
      if ((uint32_t)(ms - scr.t_frame) >= period) { scr.t_frame = ms; scr_draw_done(scr.f++); }
      break;
    case SCR_SWITCH:
      if ((uint32_t)(ms - scr.t_frame) >= period) {
        scr.t_frame = ms; uint32_t held = ms - scr.t_down;
        uint32_t pct = held <= SCR_TAP_MS ? 0u : (held - SCR_TAP_MS) * 100u / (SCR_HOLD_MS - SCR_TAP_MS); if (pct > 100u) pct = 100u;
        scr_draw_switch(pct, 0);
      }
      break;
    default: break;
  }
  return 0;
}
