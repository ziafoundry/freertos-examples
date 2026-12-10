/* Default hooks for FreeRTOS programs, the same as in ZIA Studio. Each is weak: a function of the same name
 * replaces it. A failed configASSERT stops in zia_freertos_assert (see config/FreeRTOSConfig.h); in a debugger,
 * zia_failed_file and zia_failed_line show where.
 *
 * Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). Copied from ZIA Studio's run-time library.
 */
#include "FreeRTOS.h"
#include "task.h"

__attribute__((weak)) void vApplicationIdleHook(void) { __asm volatile("wfi"); }

static volatile const char *zia_failed_task;
static volatile const char *zia_failed_file;
static volatile int zia_failed_line;

__attribute__((weak, noinline)) void zia_freertos_stack_overflow(void) { for (;;) { } }
__attribute__((weak)) void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
  (void)task; taskDISABLE_INTERRUPTS(); zia_failed_task = name; zia_freertos_stack_overflow();
}
__attribute__((weak, noinline)) void zia_freertos_out_of_heap(void) { for (;;) { } }
__attribute__((weak)) void vApplicationMallocFailedHook(void) { taskDISABLE_INTERRUPTS(); zia_freertos_out_of_heap(); }
__attribute__((weak, noinline)) void zia_freertos_assert(const char *file, int line) {
  taskDISABLE_INTERRUPTS(); zia_failed_file = file; zia_failed_line = line; for (;;) { }
}
