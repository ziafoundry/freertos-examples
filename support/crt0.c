/*
 * Start of a C program on the TM4C123GH6PM: memory set up, FPU on, C++ constructors, then main.
 * Always linked. A program's own startup file (Keil style) jumps to __main, which lands here unless the
 * program has its own __main.
 *
 * Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). Copied from ZIA Studio's run-time library.
 */
#include <stdint.h>

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;
typedef void (*zia_init_t)(void);
extern zia_init_t __preinit_array_start[], __preinit_array_end[];
extern zia_init_t __init_array_start[], __init_array_end[];

int main(void) __attribute__((weak));

#define REG(a) (*(volatile uint32_t *)(a))

/* Core clock in Hz: 50 MHz, set by SystemInit below before main runs. A project's own system_TM4C123.c
 * (with its own SystemInit and SystemCoreClock) replaces both. */
__attribute__((weak)) uint32_t SystemCoreClock = 50000000u;

/*
 * Called before main. Runs the chip at 50 MHz, the clock a Keil Tiva project has, so lab programs written for
 * Keil (SysTick reloads, UART divisors, timer periods for 50 MHz) work as they do on the board. Written from the
 * TM4C123GH6PM data sheet (5.3, "Initialization and Configuration"): the PLL from the LaunchPad's 16 MHz
 * crystal, 400 MHz / 2 / (SYSDIV 3 + 1) = 50 MHz, set through RCC only. RCC2 is left as after reset, so a
 * program that sets its own clock later (through RCC, or through RCC2 as TI's examples do) still can.
 * A project's own SystemInit replaces this one.
 */
__attribute__((weak)) void SystemInit(void) {
  uint32_t rcc = REG(0x400FE060);
  REG(0x400FE070) &= ~0x80000000u;                     /* RCC2: USERCC2 = 0, RCC is in charge */
  rcc |= 0x00000800u;                                  /* BYPASS: run from the oscillator while the PLL starts */
  rcc &= ~0x00400000u;                                 /* USESYSDIV = 0 */
  REG(0x400FE060) = rcc;
  rcc = (rcc & ~(0x000007C0u | 0x00000030u | 0x00000001u)) | (0x15u << 6); /* XTAL 16 MHz, OSCSRC main, MOSCDIS 0 */
  rcc &= ~0x00002000u;                                 /* PWRDN = 0: PLL on */
  REG(0x400FE060) = rcc;
  rcc = (rcc & ~0x07800000u) | (3u << 23) | 0x00400000u; /* SYSDIV = 3 and USESYSDIV: 200 MHz / 4 = 50 MHz */
  REG(0x400FE060) = rcc;
  while ((REG(0x400FE050) & 0x00000040u) == 0) {       /* RIS PLLLRIS: wait until the PLL is locked */
  }
  REG(0x400FE060) = rcc & ~0x00000800u;                /* BYPASS = 0: run from the PLL */
  SystemCoreClock = 50000000u;
}

/* Works out SystemCoreClock from the clock registers (RCC, RCC2). */
__attribute__((weak)) void SystemCoreClockUpdate(void) {
  static const uint32_t xtal[] = {
    4000000, 4096000, 4915200, 5000000, 5120000, 6000000, 6144000, 7372800, 8000000, 8192000, 10000000,
    12000000, 12288000, 13560000, 14318180, 16000000, 16384000, 18000000, 20000000, 24000000, 25000000};
  uint32_t rcc = REG(0x400FE060), rcc2 = REG(0x400FE070);
  int use2 = (rcc2 & 0x80000000u) != 0;
  uint32_t oscsrc = use2 ? (rcc2 >> 4) & 7u : (rcc >> 4) & 3u;
  uint32_t bypass = use2 ? (rcc2 >> 11) & 1u : (rcc >> 11) & 1u;
  uint32_t in;
  switch (oscsrc) {
    case 0: {
      uint32_t x = (rcc >> 6) & 0x1Fu;
      in = (x >= 6 && x - 6 < sizeof xtal / sizeof xtal[0]) ? xtal[x - 6] : 16000000u;
      break;
    }
    case 1: in = 16000000u; break;
    case 2: in = 4000000u; break;
    case 3: in = 30000u; break;
    default: in = 32768u; break;
  }
  uint32_t clk = bypass ? in : 400000000u;
  uint32_t div;
  if (use2) {
    div = (rcc2 >> 23) & 0x3Fu;
    if ((rcc2 & 0x40000000u) && !bypass) div = (div << 1) | ((rcc2 >> 22) & 1u);
    else if (!bypass) clk /= 2;
    div += 1;
  } else {
    if (!bypass) clk /= 2;
    div = ((rcc >> 23) & 0xFu) + 1;
  }
  /* RCC USESYSDIV (also with RCC2): 0 = the clock is used undivided; the divider is always used when the
   * PLL is the source (data sheet, RCC register) */
  if (bypass && !(rcc & 0x00400000u)) div = 1;
  SystemCoreClock = clk / div;
}

/* Copies initial values of variables from flash to RAM, clears the rest, turns the FPU on. */
void __zia_init_memory(void) {
  REG(0xE000ED88) |= 0xFu << 20; /* CPACR: full access to CP10 and CP11 (the FPU) */
  __asm volatile("dsb\n isb" ::: "memory");
  uint32_t *src = &_sidata, *dst = &_sdata;
  while (dst < &_edata) *dst++ = *src++;
  for (dst = &_sbss; dst < &_ebss;) *dst++ = 0;
}

/* Runs C++ constructors of global objects, then main. */
void __zia_run_main(void) {
  for (zia_init_t *f = __preinit_array_start; f < __preinit_array_end; f++) (*f)();
  for (zia_init_t *f = __init_array_start; f < __init_array_end; f++) (*f)();
  if (main) main();
  for (;;) {
  }
}

void __zia_default_main(void) {
  __zia_init_memory();
  __zia_run_main();
}

void __main(void) __attribute__((weak, alias("__zia_default_main")));

/* Leaving the program (exit, abort, a failed assert) stops here. */
__attribute__((weak, noreturn)) void _exit(int code) {
  (void)code;
  __asm volatile("cpsid i");
  for (;;) {
  }
}
