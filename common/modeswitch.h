/* modeswitch.h - SW2 (PB12) mode switch, shared by the launcher, the serial adapter and the USBi firmware.
 *
 * Flash map (STM32F103C8T6; the first 64 KB are enough for the two flashers, the OS needs the second 64 KB):
 *   0x08000000  launcher          4 KB   picks the mode, forces a USB re-connect, jumps to the app
 *   0x08001000  serial adapter   16 KB
 *   0x08005000  USBi             43 KB
 *   0x0800FC00  mode page         1 KB   the flasher to start next
 *   0x08010000  Staplez Studio OS 64 KB  optional; boots by default. The OS app writes the mode page and restarts into a flasher.
 *
 * With the OS installed a saved flasher mode is used ONCE: the launcher consumes the page, so a reset or replug returns to the OS.
 * Without the OS the saved mode stays (the board keeps starting as the last flasher you used).
 *
 * Register-level code only, so it works next to the ST HAL and next to the bare-metal adapter. */
#pragma once
#include <stdint.h>

#define MS_MODE_ADAPTER   0u
#define MS_MODE_USBI      1u
#define MS_BASE_LAUNCHER  0x08000000u
#define MS_BASE_ADAPTER   0x08001000u
#define MS_BASE_USBI      0x08005000u
#define MS_BASE_OS        0x08010000u
#define MS_MODE_PAGE      0x0800FC00u
#define MS_MAGIC          0x4D44u              /* "MD": the page holds a saved mode */
#define MS_DEFAULT_MODE   MS_MODE_ADAPTER      /* used when nothing has been saved yet */

#define MS_REG(a)         (*(volatile uint32_t *)(a))
#define MS_RCC_CR         MS_REG(0x40021000u)
#define MS_RCC_APB2ENR    MS_REG(0x40021018u)
#define MS_GPIOB_CRH      MS_REG(0x40010C04u)
#define MS_GPIOB_IDR      MS_REG(0x40010C08u)
#define MS_GPIOB_ODR      MS_REG(0x40010C0Cu)
#define MS_FLASH_KEYR     MS_REG(0x40022004u)
#define MS_FLASH_SR       MS_REG(0x4002200Cu)
#define MS_FLASH_CR       MS_REG(0x40022010u)
#define MS_FLASH_AR       MS_REG(0x40022014u)
#define MS_AIRCR          MS_REG(0xE000ED0Cu)
#define MS_RCC_APB1ENR    MS_REG(0x4002101Cu)
#define MS_PWR_CR         MS_REG(0x40007000u)
#define MS_BKP_DR1        MS_REG(0x40006C04u)     /* backup register: survives the restart, carries the SW2 polarity to the next firmware */
#define MS_HINT_MAGIC     0xB0A0u                 /* upper 15 bits of the hint, bit 0 = SW2 pressed level */

static inline int ms_page_valid(void)
{
  const volatile uint16_t *p = (const volatile uint16_t *)MS_MODE_PAGE;
  return p[0] == MS_MAGIC && p[1] <= MS_MODE_USBI;
}
static inline uint32_t ms_saved_mode(void)
{
  const volatile uint16_t *p = (const volatile uint16_t *)MS_MODE_PAGE;
  if (p[0] == MS_MAGIC && p[1] <= MS_MODE_USBI) return p[1];
  return MS_DEFAULT_MODE;
}

/* SW2 sits between PB12 and a supply rail. The idle level is read once at start-up (internal pull-up on):
   a high idle level means the button pulls low, a low idle level means it pulls high. Do not hold SW2
   while the firmware starts. */
static uint8_t ms_active_level;
static inline void ms_hint_open(void) { MS_RCC_APB1ENR |= (1u << 27) | (1u << 28); MS_PWR_CR |= (1u << 8); }   /* BKP + PWR clocks, backup domain writable */
static inline void ms_button_init(void)
{
  /* SW2 is usually still held when the other firmware starts. The firmware that was running passed on which level means
     "pressed", so the held button is not mistaken for the idle level. After a plain power-up the level is read as below. */
  ms_hint_open();
  { uint32_t h = MS_BKP_DR1; if ((h & 0xFFFEu) == MS_HINT_MAGIC) { MS_BKP_DR1 = 0; MS_RCC_APB2ENR |= (1u << 3);
      MS_GPIOB_CRH = (MS_GPIOB_CRH & ~(0xFu << 16)) | (0x8u << 16); MS_GPIOB_ODR |= (1u << 12); ms_active_level = (uint8_t)(h & 1u); return; } }
  MS_RCC_APB2ENR |= (1u << 3);                          /* GPIOB clock */
  MS_GPIOB_CRH = (MS_GPIOB_CRH & ~(0xFu << 16)) | (0x8u << 16);   /* PB12: input with pull-up/down */
  MS_GPIOB_ODR |= (1u << 12);                           /* pull-up */
  for (volatile int i = 0; i < 20000; i++) { }          /* let the line settle */
  ms_active_level = (MS_GPIOB_IDR & (1u << 12)) ? 0u : 1u;
}
static inline int ms_button_down(void)
{
  return ((MS_GPIOB_IDR >> 12) & 1u) == ms_active_level;
}

static inline void ms_flash_wait(void) { while (MS_FLASH_SR & 1u) { } }

/* Erase the mode page (used by the launcher to make a saved flasher mode one-shot). HSI must be running. */
static inline void ms_page_erase(void)
{
  if (MS_FLASH_CR & (1u << 7)) { MS_FLASH_KEYR = 0x45670123u; MS_FLASH_KEYR = 0xCDEF89ABu; }
  ms_flash_wait();
  MS_FLASH_SR = (1u << 5) | (1u << 4) | (1u << 2);
  MS_FLASH_CR |= (1u << 1); MS_FLASH_AR = MS_MODE_PAGE; MS_FLASH_CR |= (1u << 6);
  ms_flash_wait();
  MS_FLASH_CR &= ~(1u << 1);
  MS_FLASH_CR |= (1u << 7);
}

/* Save the mode and restart the chip. Returns only if the flash write failed (the chip then keeps running). */
static inline void ms_switch_to(uint32_t mode)
{
#ifdef MS_HOST_TEST                                    /* PC tests: record the request instead of touching the chip */
  extern void ms_host_switch(uint32_t);
  ms_host_switch(mode); return;
#else
  __asm volatile ("cpsid i" ::: "memory");
  ms_hint_open(); MS_BKP_DR1 = MS_HINT_MAGIC | ms_active_level;
  MS_RCC_CR |= 1u; while (!(MS_RCC_CR & 2u)) { }        /* flash programming needs the internal oscillator (HSI) running */
  if (MS_FLASH_CR & (1u << 7)) { MS_FLASH_KEYR = 0x45670123u; MS_FLASH_KEYR = 0xCDEF89ABu; }
  ms_flash_wait();
  MS_FLASH_SR = (1u << 5) | (1u << 4) | (1u << 2);      /* clear EOP, WRPRTERR, PGERR */
  MS_FLASH_CR |= (1u << 1);                             /* PER: erase the page */
  MS_FLASH_AR = MS_MODE_PAGE;
  MS_FLASH_CR |= (1u << 6);                             /* STRT */
  ms_flash_wait();
  MS_FLASH_CR &= ~(1u << 1);
  MS_FLASH_CR |= 1u;                                    /* PG */
  *(volatile uint16_t *)(MS_MODE_PAGE)      = MS_MAGIC;  ms_flash_wait();
  *(volatile uint16_t *)(MS_MODE_PAGE + 2u) = (uint16_t)mode;  ms_flash_wait();
  MS_FLASH_CR &= ~1u;
  MS_FLASH_CR |= (1u << 7);                             /* LOCK */
  if (ms_saved_mode() == mode && ((const volatile uint16_t *)MS_MODE_PAGE)[0] == MS_MAGIC) {
    MS_AIRCR = 0x05FA0004u;                             /* SYSRESETREQ: the launcher starts the other mode */
    for (;;) { }
  }
  __asm volatile ("cpsie i" ::: "memory");
#endif
}
