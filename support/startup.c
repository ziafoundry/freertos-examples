/*
 * Startup code and vector table for the TM4C123GH6PM, the same as ZIA Studio adds to a project that has no
 * vector table of its own.
 *
 * Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). Copied from ZIA Studio's run-time library.
 *
 * FreeRTOS: SVC_Handler, PendSV_Handler and SysTick_Handler are the kernel's. The Makefile compiles the
 * kernel's port.c with -DvPortSVCHandler=SVC_Handler -DxPortPendSVHandler=PendSV_Handler
 * -DxPortSysTickHandler=SysTick_Handler, so the port's handlers take these names and replace the weak defaults.
 *
 * Every handler has the name used in Keil's startup_TM4C123.s (SysTick_Handler, GPIOF_Handler,
 * TIMER0A_Handler, UART0_Handler, ...). Each one is weak, so a function with the same name in the program
 * replaces the default, which stops in an endless loop.
 */
#include <stdint.h>

typedef void (*zia_vector_t)(void);

void Reset_Handler(void);
void Default_Handler(void);

#define ZIA_VECTOR(n, name) void name(void) __attribute__((weak, alias("Default_Handler")));
#include "vectors.inc"
#undef ZIA_VECTOR

extern uint32_t _estack;

__attribute__((section(".isr_vector"), used))
const zia_vector_t __Vectors[155] = {
  [0] = (zia_vector_t)&_estack,
  [1] = Reset_Handler,
#define ZIA_VECTOR(n, name) [n] = name,
#include "vectors.inc"
#undef ZIA_VECTOR
};

/* An interrupt that is enabled but has no handler of its own comes here. In the debugger, look at the
 * IPSR register to see which one it was. */
__attribute__((weak)) void Default_Handler(void) {
  for (;;) {
  }
}

/* In crt0.c */
void __zia_init_memory(void);
void __zia_run_main(void);
void __zia_default_main(void);
void __main(void);
void SystemInit(void);

__attribute__((weak, noreturn)) void Reset_Handler(void) {
  __zia_init_memory();
  SystemInit();
  if (&__main != &__zia_default_main) {
    __main(); /* the program's own __main, as in Keil assembly projects */
  } else {
    __zia_run_main();
  }
  for (;;) {
  }
}
