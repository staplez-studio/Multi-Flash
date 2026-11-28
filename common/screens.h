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
 * and oled_text_invalidate() in its OLED driver, plus a splash_art[1024] table (splash_art.h).                                      */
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

#include "splash_art.h"

static const char *const scr_usb_txt[5] = { "USB WAITING", "USB CONNECTING", "USB READY", SCR_MODE ? "USB ACTIVE" : "PORT OPEN", "USB SUSPENDED" };

/* ---------- pieces of the flashing animation: small computer -> our board -> target ---------- */
static void scr_monitor(uint32_t f, int active, int my)
{
  pg_rect(22, my, 41, my + 8, 1); pg_rect(24, my + 2, 39, my + 6, 0);
  for (int k = 0; k < 2; k++) {
    int off = active ? (int)((f / 2 + (uint32_t)k * 3) % 5) : 0;
    for (int x = 25 + off % 2; x < 38; x += 5) pg_rect(x, my + 3 + k * 2, x + 2 < 38 ? x + 2 : 38, my + 3 + k * 2, 1);
  }
  if (active && (f / 3) % 2 == 0) pg_rect(36, my + 5, 38, my + 5, 1);
  pg_rect(30, my + 9, 33, my + 9, 1); pg_rect(26, my + 10, 37, my + 10, 1);
}
static void scr_pipe(int y0, int y1)
{
  pg_rect(26, y0, 37, y0 + 2, 1);
  pg_rect(29, y0 + 3, 29, y1 - 3, 1); pg_rect(34, y0 + 3, 34, y1 - 3, 1);
  pg_rect(26, y1 - 2, 37, y1, 1);
  pg_rect(27, y0 + 1, 28, y0 + 1, 0); pg_rect(35, y0 + 1, 36, y0 + 1, 0);
}
static void scr_packet(int cy)
{
  static const uint8_t ab[4][2] = { {1, 2}, {0, 3}, {0, 3}, {1, 2} };
  for (int dy = 0; dy < 4; dy++) for (int x = 30 + ab[dy][0]; x <= 30 + ab[dy][1]; x++) pg_put(x, cy - 2 + dy, 1);
}
static void scr_device(int y0, int lit)          /* our board in the middle of the pipe */
{
  pg_outline(14, y0, 49, y0 + 27);
  pg_rect(26, y0, 37, y0 + 3, 1); pg_rect(28, y0 + 1, 35, y0 + 2, 0);
  pg_rect(26, y0 + 24, 37, y0 + 27, 1); pg_rect(28, y0 + 25, 35, y0 + 26, 0);
  for (int y = y0 + 5; y < y0 + 23; y += 3) { pg_put(14, y, 1); pg_put(49, y, 1); pg_put(13, y, 1); pg_put(50, y, 1); }
  pg_outline(24, y0 + 8, 39, y0 + 19);
  if (lit) pg_rect(26, y0 + 10, 37, y0 + 17, 1);
  else for (int x = 26; x < 38; x += 2) pg_put(x, y0 + 13, 1);
  pg_outline(43, y0 + 5, 47, y0 + 9);
  if (lit) pg_rect(44, y0 + 6, 46, y0 + 8, 1);
  pg_put(17, y0 + 5, 1); pg_put(18, y0 + 5, 1);
}
static void scr_target(int y0, int hit, int done)
{
  pg_outline(18, y0, 45, 118);
  pg_rect(26, y0, 37, y0 + 3, 1); pg_rect(28, y0 + 1, 35, y0 + 2, 0);
  for (int y = y0 + 5; y < 118; y += 3) { pg_put(18, y, 1); pg_put(45, y, 1); pg_put(17, y, 1); pg_put(46, y, 1); }
  pg_outline(24, y0 + 6, 39, y0 + 15);
  if (hit) pg_rect(26, y0 + 8, 37, y0 + 13, 1);
  if (done) {
    static const uint8_t ck[8][2] = { {27,109}, {28,110}, {29,111}, {30,110}, {31,109}, {32,108}, {33,107}, {34,106} };
    for (int i = 0; i < 8; i++) { pg_put(ck[i][0], ck[i][1], 1); pg_put(ck[i][0], ck[i][1] + 1, 1); }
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

static void scr_draw_flash(uint32_t f, uint32_t sent_bytes)
{
  pg_clear();
  pg_text5(8, 3, "FLASHING", 1);
  pg_text4(6, 12, "DO NOT UNPLUG", 1);
  scr_monitor(f, 1, 20);
  scr_pipe(33, 52);
  scr_device(53, 0);
  scr_pipe(81, 98);
  int lit = 0, hit = 0;
  for (uint32_t k = 0; k < 3; k++) {
    uint32_t t = (f * 2u + k * 9u) % 27u;
    if (t < 11u) scr_packet(38 + (int)t);
    else if (t < 17u) lit = 1;
    else { int cy = 88 + (int)(t - 17u); if (cy <= 93) scr_packet(cy); if (cy >= 91) hit = 1; }
  }
  if (lit) scr_device(53, 1);
  scr_target(99, hit, 0);
  char l[16]; int n = 0;
  { const char *s = "SENT "; while (*s) l[n++] = *s++; }
  uint32_t kb = sent_bytes / 1024u;
  if (kb < 1000u) { n += scr_utoa(l + n, kb, 3); l[n++] = ' '; l[n++] = 'K'; l[n++] = 'B'; }
  else { uint32_t mb10 = (sent_bytes / 104858u) % 1000u; n += scr_utoa(l + n, mb10 / 10u, 1); l[n++] = '.'; l[n++] = (char)('0' + mb10 % 10u); l[n++] = ' '; l[n++] = 'M'; l[n++] = 'B'; }
  l[n] = 0;
  pg_text4(10, 121, l, 1);
}
static void scr_draw_done(uint32_t f)
{
  pg_clear();
  pg_text5(5, 3, "ALL DONE!", 1);
  pg_text5(2, 13, "DISCONNECT", 1);
  pg_text5(14, 22, "DEVICE", 1);
  scr_monitor(f, 0, 30);
  scr_pipe(42, 54);
  scr_device(55, 0);
  scr_pipe(83, 98);
  scr_target(99, 0, 1);
  static const uint8_t sp[4][2] = { {7, 100}, {56, 104}, {8, 115}, {55, 92} };
  for (uint32_t k = 0; k < 4; k++) if ((f / 2 + k) % 3 == 0) scr_sparkle(sp[k][0], sp[k][1], f / 2 + k);
}

/* ---------- in-between screens ---------- */
static void scr_draw_boot(uint32_t f, uint32_t pct)
{
  pg_clear();
  pg_c5(3, "STARTING");
  if (SCR_MODE) { pg_c5(13, "FLASHER"); pg_c5(22, "EMULATOR"); }
  else          { pg_c5(13, "SERIAL"); pg_c5(22, "FLASHER"); }
  scr_monitor(f, 1, 31);
  scr_pipe(43, 54);
  int lit = 0, hit = 0;
  scr_device(55, 0);
  scr_pipe(83, 98);
  for (uint32_t k = 0; k < 2; k++) {
    uint32_t t = (f * 2u + k * 9u) % 20u;
    if (t < 5u) scr_packet(48 + (int)t);
    else if (t < 11u) lit = 1;
    else { int cy = 88 + (int)(t - 11u); if (cy <= 93) scr_packet(cy); if (cy >= 91) hit = 1; }
  }
  if (lit) scr_device(55, 1);
  scr_target(99, hit, 0);
  (void)pct;
  pg_text4(18, 121, "LOADING", 1);
  for (uint32_t d = 0; d < (f / 3u) % 4u; d++) pg_put(47 + (int)d * 3, 125, 1);     /* animated dots */
}
static void scr_draw_switch(uint32_t pct, int restarting)
{
  pg_clear();
  if (restarting) { pg_c5(52, "RESTARTING"); pg_c4(66, "PLEASE WAIT"); return; }
  pg_c5(4, "SWITCHING");
  pg_c5(14, SCR_MODE ? "TO UART" : "TO USBi");
  pg_rect(18, 34, 45, 56, 1); pg_text5(23, 42, "SW2", 0);          /* the button, pressed */
  pg_outline(4, 66, 59, 80);
  pg_rect(6, 68, 6 + (int)((51u * pct) / 100u), 78, 1);
  char l[5]; int n = scr_utoa(l, pct, 1); l[n++] = '%'; l[n] = 0;
  pg_c5(86, l);
  pg_c4(100, "KEEP HOLDING");
  pg_c4(108, "RELEASE");
  pg_c4(114, "TO CANCEL");
}
static void scr_draw_guide(uint8_t usb)
{
  pg_blit(splash_art);
  pg_rect(0, 121, 63, 127, 0);
  pg_c4(123, scr_usb_txt[usb > 4 ? 0 : usb]);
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
