/*
 * FreeRTOS 4, a mutex: two tasks print whole lines on the UART. Without the mutex their letters get mixed;
 * press SW1 and every line comes out clean. Press SW1 again to turn the mutex off: the lines often stay clean
 * now, because the mutex left the two printers out of step (one prints just after the other) and both then wait
 * the same 50 ms. Run the program again from the start to see the letters mixed again.
 *
 * Both printers have the same priority, so FreeRTOS gives each one 1 ms in turn (time slicing). A line takes
 * about 4 ms to send at 115200 baud, so a printer is often stopped in the middle of a line and the other one
 * writes its own letters in between. The UART is shared, and nothing stops two tasks from using it at once.
 *
 * A mutex is a key to the UART: xSemaphoreTake waits until the key is free and takes it, xSemaphoreGive
 * gives it back. Only the task holding it prints, so a line is never cut. A mutex also lends its holder the
 * priority of a higher task waiting for it (priority inheritance), so a low task cannot hold up a high one
 * for long.
 *
 * The mutex is also what makes printf safe when two tasks print: printf itself has no lock.
 *
 * This program uses the FreeRTOS kernel (MIT licence), which ZIA Studio adds when a file includes FreeRTOS.h.
 */
#include <stdint.h>
#include <stdio.h>
#include "tm4c123gh6pm.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#define SW2   0x01u   /* PF0 */
#define RED   0x02u   /* PF1 */
#define BLUE  0x04u   /* PF2 */
#define GREEN 0x08u   /* PF3 */
#define SW1   0x10u   /* PF4 */

static SemaphoreHandle_t uart_lock;
static volatile int use_mutex = 0;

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

static void print_line(const char *text) {
  int locked = use_mutex;                         /* read once: it may change while we print */
  if (locked) xSemaphoreTake(uart_lock, portMAX_DELAY);
  printf("%s\n", text);
  if (locked) xSemaphoreGive(uart_lock);
}

static void printer_task(void *parameter) {
  const char *text = (const char *)parameter;
  for (;;) {
    print_line(text);
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

/* Looks at SW1 every 20 ms and turns the mutex on or off on each press. */
static void button_task(void *parameter) {
  (void)parameter;
  int was_pressed = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(20));
    int pressed = (GPIO_PORTF_DATA_R & SW1) == 0;
    if (pressed && !was_pressed) {
      xSemaphoreTake(uart_lock, portMAX_DELAY);
      use_mutex = !use_mutex;
      printf("--- mutex %s ---\n", use_mutex ? "on" : "off");
      xSemaphoreGive(uart_lock);
      GPIO_PORTF_DATA_BITS_R[GREEN] = use_mutex ? GREEN : 0;   /* green: the mutex is on */
    }
    was_pressed = pressed;
  }
}

int main(void) {
  portf_init();
  uart0_init();
  printf("Two tasks print lines. SW1 turns the mutex on and off.\n");
  uart_lock = xSemaphoreCreateMutex();
  vQueueAddToRegistry(uart_lock, "uart_lock");
  xTaskCreate(printer_task, "printer A", 256, (void *)"task A: 0123456789 0123456789 0123456789", 1, NULL);
  xTaskCreate(printer_task, "printer B", 256, (void *)"task B: abcdefghij abcdefghij abcdefghij", 1, NULL);
  xTaskCreate(button_task, "button", 256, NULL, 2, NULL);
  vTaskStartScheduler();
  for (;;) {
  }
}
