/*
 * FreeRTOS 1, two tasks: the red LED blinks every 250 ms and the blue LED every 400 ms, each from its own task.
 *
 * A task is a function that never returns. FreeRTOS switches between the tasks; each one looks like it has
 * the chip to itself. vTaskDelay(ticks) puts a task to sleep (Blocked) and lets the others run. One tick is
 * 1 ms here (configTICK_RATE_HZ in ZIA Studio's FreeRTOSConfig.h), and pdMS_TO_TICKS turns ms into ticks.
 *
 * Both tasks run the same function. What differs is the parameter: which pin and how fast.
 * Try: change the times, or add a third task for the green LED (PF3, 0x08).
 *
 * This program uses the FreeRTOS kernel (MIT licence), which ZIA Studio adds when a file includes FreeRTOS.h.
 */
#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "FreeRTOS.h"
#include "task.h"

#define RED  0x02u   /* PF1 */
#define BLUE 0x04u   /* PF2 */

typedef struct {
  uint32_t pin;
  uint32_t ms;
} Blink;

static const Blink red = { RED, 250u };
static const Blink blue = { BLUE, 400u };

/* GPIO_PORTF_DATA_BITS_R[pin] reads and writes only that pin. Two tasks can then change their own pins at
 * the same time without undoing each other's change (a plain GPIO_PORTF_DATA_R ^= pin could, if the other
 * task ran between the read and the write). */
static void blink_task(void *parameter) {
  const Blink *b = (const Blink *)parameter;
  for (;;) {
    GPIO_PORTF_DATA_BITS_R[b->pin] ^= b->pin;
    vTaskDelay(pdMS_TO_TICKS(b->ms));
  }
}

int main(void) {
  SYSCTL_RCGCGPIO_R |= 0x20u;                 /* clock for port F */
  while ((SYSCTL_PRGPIO_R & 0x20u) == 0) {
  }
  GPIO_PORTF_DIR_R |= RED | BLUE;
  GPIO_PORTF_DEN_R |= RED | BLUE;

  /* function, name (for the debugger), stack in words, parameter, priority, handle (not needed here) */
  xTaskCreate(blink_task, "red", configMINIMAL_STACK_SIZE, (void *)&red, 1, NULL);
  xTaskCreate(blink_task, "blue", configMINIMAL_STACK_SIZE, (void *)&blue, 1, NULL);

  vTaskStartScheduler();                      /* starts the tasks; it does not come back */
  for (;;) {
  }
}
