/*
 * FreeRTOS 3, a queue: SW1 changes the colour of the LED, SW2 turns it off. A button task sends each press
 * through a queue to an LED task.
 *
 * A queue carries values from one task to another, in order, and copies each value in. Here the button task
 * reads the buttons every 10 ms and puts a command in the queue when a button goes down. The LED task waits on
 * the queue with xQueueReceive(..., portMAX_DELAY): it sleeps (Blocked) until a command arrives, and uses no
 * time at all while nobody presses anything. Neither task needs to know what the other one does.
 *
 * Put a breakpoint on the "if (c == NEXT_COLOUR)" line in led_task and run: nothing stops until you press a
 * button, because the LED task sleeps in xQueueReceive. Pause without a breakpoint and the program is almost
 * always in the idle task: both tasks are Blocked, one in vTaskDelay, the other waiting for the queue.
 * Try: make the queue one place long and press quickly, or let the LED task print each command it gets.
 *
 * This program uses the FreeRTOS kernel (MIT licence), which ZIA Studio adds when a file includes FreeRTOS.h.
 */
#include <stdint.h>
#include <stdio.h>
#include "tm4c123gh6pm.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define SW2   0x01u   /* PF0 */
#define RED   0x02u   /* PF1 */
#define BLUE  0x04u   /* PF2 */
#define GREEN 0x08u   /* PF3 */
#define SW1   0x10u   /* PF4 */

typedef enum { NEXT_COLOUR, LED_OFF } Command;

static QueueHandle_t commands;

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

/* Reads the buttons every 10 ms. A button counts as pressed when two reads in a row say so (debouncing). */
static void button_task(void *parameter) {
  (void)parameter;
  uint32_t last = SW1 | SW2, stable = SW1 | SW2;  /* 1 = not pressed */
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(10));
    uint32_t now = GPIO_PORTF_DATA_R & (SW1 | SW2);
    if (now == last) {
      uint32_t went_down = stable & ~now;          /* was up, is down */
      stable = now;
      if (went_down & SW1) {
        Command c = NEXT_COLOUR;
        xQueueSend(commands, &c, 0);               /* 0: if the queue is full, drop the press */
      }
      if (went_down & SW2) {
        Command c = LED_OFF;
        xQueueSend(commands, &c, 0);
      }
    }
    last = now;
  }
}

/* Waits for commands and sets the LED. */
static void led_task(void *parameter) {
  (void)parameter;
  static const uint32_t colours[] = { RED, GREEN, BLUE, RED | GREEN | BLUE };
  static const char *const names[] = { "red", "green", "blue", "white" };
  int next = 0;
  for (;;) {
    Command c;
    xQueueReceive(commands, &c, portMAX_DELAY);    /* sleeps here until a command comes */
    if (c == NEXT_COLOUR) {
      GPIO_PORTF_DATA_BITS_R[RED | GREEN | BLUE] = colours[next];
      printf("SW1: %s\n", names[next]);
      next = (next + 1) % 4;
    } else {
      GPIO_PORTF_DATA_BITS_R[RED | GREEN | BLUE] = 0;
      printf("SW2: off\n");
    }
  }
}

int main(void) {
  portf_init();
  uart0_init();
  printf("SW1 changes the colour, SW2 turns the LED off.\n");
  commands = xQueueCreate(4, sizeof(Command));     /* room for 4 commands */
  vQueueAddToRegistry(commands, "buttons");        /* a name for the queue, for debuggers that list queues */
  xTaskCreate(button_task, "buttons", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
  xTaskCreate(led_task, "led", 256, NULL, 1, NULL);
  vTaskStartScheduler();
  for (;;) {
  }
}
