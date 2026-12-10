/*
 * FreeRTOS 2, priorities: a low priority task that never waits has the chip (green LED on); every 500 ms a
 * high priority task takes it for 100 ms (red LED on, green off). Press SW1 to swap their priorities.
 *
 * FreeRTOS always runs the ready task with the highest priority. The "worker" (priority 1) never waits: its
 * empty loop stands for a long calculation. The "urgent" task (priority 2) wakes every 500 ms: at that moment
 * FreeRTOS stops the worker in the middle of its loop (preemption), runs urgent, and goes back to the worker
 * when urgent waits again. Look at PF1 and PF3 in the logic analyser: green is off exactly while red is on.
 *
 * After SW1 the worker has the higher priority. It never waits, so urgent never gets the chip again: a task
 * that never blocks starves every task below it. Red stays off (or stays on, if you pressed while urgent was
 * working: it is stopped where it was). The button task still runs, because its priority is 3. Press SW1 again
 * to swap back. Then urgent first catches up: for each 500 ms it missed, vTaskDelayUntil returns at once, so
 * red stays on (with tiny gaps) until it has caught up, about 125 ms for each missed 500 ms. After that the
 * 500 ms rhythm is back.
 *
 * vTaskDelayUntil wakes the task every 500 ms from the last wake time, so the period stays 500 ms even
 * though the task works 100 ms each time (vTaskDelay(500) would give 600 ms).
 *
 * This program uses the FreeRTOS kernel (MIT licence), which ZIA Studio adds when a file includes FreeRTOS.h.
 */
#include <stdint.h>
#include <stdio.h>
#include "tm4c123gh6pm.h"
#include "FreeRTOS.h"
#include "task.h"

#define SW2   0x01u   /* PF0 */
#define RED   0x02u   /* PF1 */
#define BLUE  0x04u   /* PF2 */
#define GREEN 0x08u   /* PF3 */
#define SW1   0x10u   /* PF4 */

static TaskHandle_t worker, urgent;

/* UART0 at 115200 baud on PA0 and PA1, so printf shows in the UART panel. */
static void uart0_init(void) {
  SYSCTL_RCGCUART_R |= 0x01u;                 /* clock for UART0 */
  SYSCTL_RCGCGPIO_R |= 0x01u;                 /* and for port A */
  while ((SYSCTL_PRGPIO_R & 0x01u) == 0) {
  }
  UART0_CTL_R &= ~UART_CTL_UARTEN;
  uint32_t div64 = (4u * SystemCoreClock + 115200u / 2u) / 115200u; /* 27 and 8 at 50 MHz */
  UART0_IBRD_R = div64 / 64u;
  UART0_FBRD_R = div64 % 64u;
  UART0_LCRH_R = UART_LCRH_WLEN_8 | UART_LCRH_FEN;
  UART0_CC_R = UART_CC_CS_SYSCLK;
  UART0_CTL_R |= UART_CTL_UARTEN | UART_CTL_TXE | UART_CTL_RXE;
  GPIO_PORTA_AFSEL_R |= 0x03u;
  GPIO_PORTA_PCTL_R = (GPIO_PORTA_PCTL_R & ~(GPIO_PCTL_PA0_M | GPIO_PCTL_PA1_M)) |
                      GPIO_PCTL_PA0_U0RX | GPIO_PCTL_PA1_U0TX;
  GPIO_PORTA_DEN_R |= 0x03u;
  GPIO_PORTA_AMSEL_R &= ~0x03u;
}

/* Port F: the LEDs are outputs, SW1 and SW2 inputs with pull-ups. PF0 (SW2) must be unlocked first. */
static void portf_init(void) {
  SYSCTL_RCGCGPIO_R |= 0x20u;
  while ((SYSCTL_PRGPIO_R & 0x20u) == 0) {
  }
  GPIO_PORTF_LOCK_R = GPIO_LOCK_KEY;
  GPIO_PORTF_CR_R = 0x1Fu;
  GPIO_PORTF_DIR_R = RED | BLUE | GREEN;
  GPIO_PORTF_PUR_R = SW1 | SW2;
  GPIO_PORTF_DEN_R = SW1 | SW2 | RED | BLUE | GREEN;
}

/* Low priority, never waits. */
static void worker_task(void *parameter) {
  (void)parameter;
  GPIO_PORTF_DATA_BITS_R[GREEN] = GREEN;
  for (;;) {
    /* a long calculation */
  }
}

/* High priority: every 500 ms, 100 ms of work with the red LED on. */
static void urgent_task(void *parameter) {
  (void)parameter;
  TickType_t last_wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(500));
    GPIO_PORTF_DATA_BITS_R[GREEN] = 0;        /* the worker is stopped while this task runs */
    GPIO_PORTF_DATA_BITS_R[RED] = RED;
    TickType_t start = xTaskGetTickCount();
    while (xTaskGetTickCount() - start < pdMS_TO_TICKS(100)) {
      /* "work": keep the chip busy for 100 ms */
    }
    GPIO_PORTF_DATA_BITS_R[RED] = 0;
    GPIO_PORTF_DATA_BITS_R[GREEN] = GREEN;    /* the worker gets the chip back when this task waits */
  }
}

/* Highest priority: looks at SW1 every 20 ms and swaps the two priorities on each press. */
static void button_task(void *parameter) {
  (void)parameter;
  int was_pressed = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(20));
    int pressed = (GPIO_PORTF_DATA_R & SW1) == 0;
    if (pressed && !was_pressed) {
      UBaseType_t w = uxTaskPriorityGet(worker);
      vTaskPrioritySet(worker, uxTaskPriorityGet(urgent));
      vTaskPrioritySet(urgent, w);
      printf("t=%lu ms: worker priority %lu, urgent priority %lu\n", (unsigned long)xTaskGetTickCount(),
             (unsigned long)uxTaskPriorityGet(worker), (unsigned long)uxTaskPriorityGet(urgent));
    }
    was_pressed = pressed;
  }
}

int main(void) {
  portf_init();
  uart0_init();
  printf("worker priority 1, urgent priority 2. Press SW1 to swap them.\n");
  xTaskCreate(worker_task, "worker", configMINIMAL_STACK_SIZE, NULL, 1, &worker);
  xTaskCreate(urgent_task, "urgent", configMINIMAL_STACK_SIZE, NULL, 2, &urgent);
  xTaskCreate(button_task, "button", 256, NULL, 3, NULL);
  vTaskStartScheduler();
  for (;;) {
  }
}
