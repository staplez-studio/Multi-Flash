#pragma once
void ui_init(void);   /* probes and initialises the OLED; does nothing if no display answers */
int  ui_poll(void);   /* call often from the main loop: draws the screens, reads SW2. Returns 1 when SW2 was held long enough to switch firmware */
void ui_restart(void);/* the switch failed (flash write): go back to the boot screen */
