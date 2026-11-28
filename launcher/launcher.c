/* launcher.c - first code that runs after every reset on the PJ26.
 * 1. Reads the saved mode (serial adapter or USBi) from the mode page.
 * 2. Pulls USB D+ (PA12) low for 150 ms so the PC sees the board unplugged, then lets it go.
 *    The board has a fixed 1.5 kOhm pull-up on D+, so without this the PC would not notice a mode change.
 * 3. Points the vector table at that application and jumps to it.
 * Uses no clock set-up (runs on the internal 8 MHz oscillator) and leaves nothing running. */
#include <stdint.h>
#include "../common/modeswitch.h"

#define RCC_APB2ENR   (*(volatile uint32_t *)0x40021018u)
#define GPIOA_CRH     (*(volatile uint32_t *)0x40010804u)
#define GPIOA_BSRR    (*(volatile uint32_t *)0x40010810u)
#define SYST_CSR      (*(volatile uint32_t *)0xE000E010u)
#define SYST_RVR      (*(volatile uint32_t *)0xE000E014u)
#define SYST_CVR      (*(volatile uint32_t *)0xE000E018u)
#define SCB_VTOR      (*(volatile uint32_t *)0xE000ED08u)

extern uint32_t _estack;
void Reset_Handler(void);

static void delay_ms(uint32_t ms)
{
  SYST_RVR = 8000u - 1u; SYST_CVR = 0; SYST_CSR = 5u;      /* 8 MHz core clock, 1 ms */
  while (ms--) { while (!(SYST_CSR & (1u << 16))) { } }
  SYST_CSR = 0;
}

static int app_ok(uint32_t base)
{
  const uint32_t *v = (const uint32_t *)base;
  uint32_t sp = v[0], pc = v[1];
  return (sp >= 0x20000000u && sp <= 0x20005000u) && (pc >= base && pc < base + 0xAC00u) && (pc & 1u);
}

static void run(uint32_t base)
{
  const uint32_t *v = (const uint32_t *)base;
  SCB_VTOR = base;
  __asm volatile ("msr msp, %0\n bx %1" :: "r"(v[0]), "r"(v[1]) : "memory");
  for (;;) { }
}

void launcher_main(void)
{
  uint32_t mode = ms_saved_mode();
  uint32_t base = (mode == MS_MODE_USBI) ? MS_BASE_USBI : MS_BASE_ADAPTER;
  if (!app_ok(base)) base = (base == MS_BASE_USBI) ? MS_BASE_ADAPTER : MS_BASE_USBI;   /* fall back to the other app */

  RCC_APB2ENR |= (1u << 2);                                   /* GPIOA */
  GPIOA_BSRR = (1u << (12 + 16));                             /* PA12 low */
  GPIOA_CRH = (GPIOA_CRH & ~(0xFu << 16)) | (0x2u << 16);     /* PA12 push-pull output, 2 MHz */
  delay_ms(150);
  GPIOA_CRH = (GPIOA_CRH & ~(0xFu << 16)) | (0x4u << 16);     /* PA12 floating input again: the pull-up takes over */

  if (app_ok(base)) run(base);
  for (;;) { }                                                /* no valid application: nothing to run */
}

void Reset_Handler(void) { launcher_main(); }
static void Default_Handler(void) { for (;;) { } }
__attribute__((section(".isr_vector"), used))
void (*const vectors[16])(void) = {
  [0] = (void (*)(void))&_estack, [1] = Reset_Handler,
  [2 ... 15] = Default_Handler,
};
