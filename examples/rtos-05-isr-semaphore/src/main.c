/*
 * FreeRTOS 5, semaphore from an interrupt: each press of SW2 toggles the blue LED and is counted. The
 * interrupt only gives a semaphore; a task does the work.
 *
 * An interrupt handler should be short. GPIOF_Handler here clears the interrupt and calls
 * xSemaphoreGiveFromISR, nothing else. The "presses" task waits on the semaphore with xSemaphoreTake: it
 * sleeps until the handler gives it, then toggles the LED and prints. portYIELD_FROM_ISR makes FreeRTOS switch
 * to that task as soon as the handler ends, instead of at the next tick, so the LED changes within microseconds.
 *
 * Only functions that end in FromISR may be called in an interrupt handler. And the interrupt's priority must
 * be 5, 6 or 7 (configMAX_SYSCALL_INTERRUPT_PRIORITY in FreeRTOSConfig.h): 0 to 4 are above the kernel, which
 * cannot protect its lists from them. Try NVIC_SetPriority(GPIOF_IRQn, 2) and see the check stop the program.
 *
 * On a real board SW2 bounces, so one press can be counted more than once. The simulator's buttons are ideal
 * (they do not bounce), so here each press counts once.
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

static SemaphoreHandle_t pressed;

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

/* An interrupt when SW2 goes down (PF0 falls from 1 to 0). */
static void sw2_interrupt_init(void) {
  GPIO_PORTF_IS_R &= ~SW2;                         /* on an edge, not a level */
  GPIO_PORTF_IBE_R &= ~SW2;                        /* one edge only ... */
  GPIO_PORTF_IEV_R &= ~SW2;                        /* ... the falling one */
  GPIO_PORTF_ICR_R = SW2;                          /* forget an old one */
  GPIO_PORTF_IM_R |= SW2;                          /* let PF0 interrupt */
  NVIC_SetPriority(GPIOF_IRQn, 5);                 /* 5 to 7 when the handler calls FreeRTOS */
  NVIC_EnableIRQ(GPIOF_IRQn);
}

void GPIOF_Handler(void) {
  GPIO_PORTF_ICR_R = SW2;                          /* done with this interrupt */
  BaseType_t woke_a_task = pdFALSE;
  xSemaphoreGiveFromISR(pressed, &woke_a_task);
  portYIELD_FROM_ISR(woke_a_task);                 /* switch to that task right after the handler */
}

static void presses_task(void *parameter) {
  (void)parameter;
  unsigned count = 0;
  for (;;) {
    xSemaphoreTake(pressed, portMAX_DELAY);        /* sleeps here until the interrupt gives it */
    GPIO_PORTF_DATA_BITS_R[BLUE] ^= BLUE;
    count++;
    printf("SW2 pressed %u time%s\n", count, count == 1 ? "" : "s");
  }
}

int main(void) {
  portf_init();
  uart0_init();
  printf("Press SW2.\n");
  pressed = xSemaphoreCreateBinary();              /* made before the interrupt can use it */
  vQueueAddToRegistry(pressed, "pressed");
  xTaskCreate(presses_task, "presses", 256, NULL, 2, NULL);
  sw2_interrupt_init();
  vTaskStartScheduler();
  for (;;) {
  }
}
