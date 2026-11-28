/* ui.c - screens and SW2 glue (main loop only; never called from the USB interrupt).
 * The picture flow (boot, pin guide, flashing, done, switch) lives in common/screens.h and is shared with the serial adapter. */
#include "ui.h"
#include "ui_format.h"
#include "oled.h"
#include "usbi_stats.h"
#include "usbd_usbi.h"
#include "stm32f1xx_hal.h"
#include "modeswitch.h"
#define SCR_MODE 1
#include "screens.h"

static int have_oled;
void ui_init(void) { have_oled = oled_init(); scr_init(); }
void ui_restart(void) { scr_init(); }

static uint8_t usb_state(uint32_t ms)
{
  static uint32_t last_req, t_req;
  uint8_t d = hUsbDeviceFS.dev_state;
  uint32_t r = usbi_stats.req_cnt;
  if (r != last_req) { last_req = r; t_req = ms; }
  if (d == 0) return SCR_USB_WAITING;
  if (d == 4) return SCR_USB_SUSPENDED;
  if (d < 3) return SCR_USB_CONNECTING;
  return (uint32_t)(ms - t_req) < 1000u ? SCR_USB_ACTIVE : SCR_USB_READY;
}

int ui_poll(void)
{
  static uint32_t last;
  uint32_t now = HAL_GetTick();
  scr_in_t in = { now, usbi_stats.wr_bytes, usb_state(now), (uint8_t)ms_button_down() };
  if (scr_tick(&in)) return 1;
  if (!have_oled) return 0;
  if (scr_text_page()) {                                   /* STATUS page: the detailed text screen (tap SW2 to get here) */
    if ((uint32_t)(now - last) >= 100u) {
      last = now;
      usbi_stats_t s; char lines[8][22];
      usbi_stats_get(&s);
      ui_format(lines, &s, hUsbDeviceFS.dev_state, now);
      for (uint8_t i = 0; i < 8; i++) oled_text_line(i, lines[i]);
    }
  } else scr_step();
  return 0;
}
