/*
 * FreeRTOS 6, a sensor task: a task reads the potentiometer every 50 ms and sends each reading through a
 * queue; another task sets the brightness of the LED from it and prints the voltage once a second.
 *
 * The circuit (as in the Pot dimmer example):
 *   potentiometer: VCC -> 3V3, GND -> GND, the middle pin (SIG) -> PE3 (analog input AIN0)
 *   PB6 -> 330 ohm resistor -> LED -> GND (PB6 is PWM output M0PWM0)
 *
 * The "sampler" task uses vTaskDelayUntil, so it reads exactly every 50 ms however long the other task takes.
 * Reading a sensor at a fixed rate is what most real-time programs do. It has the higher priority, so a reading
 * is never late because the printing task is busy. The "display" task works with floats (volts); FreeRTOS
 * saves and restores the FPU registers of each task when it switches.
 *
 * This program uses the FreeRTOS kernel (MIT licence), which ZIA Studio adds when a file includes FreeRTOS.h.
 */
#include <stdint.h>
#include <stdio.h>
#include "tm4c123gh6pm.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* PWM clock = SystemCoreClock / 2; this many counts are 1 ms (25000 at 50 MHz) */
#define PERIOD (SystemCoreClock / 2u / 1000u)

static QueueHandle_t readings;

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

static void adc_init(void) {
  SYSCTL_RCGCADC_R |= SYSCTL_RCGCADC_R0;          /* clock for ADC0 */
  SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R4;        /* and for port E */
  while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R4) == 0) {
  }
  GPIO_PORTE_DIR_R &= ~0x08u;                     /* PE3: analog input */
  GPIO_PORTE_AFSEL_R |= 0x08u;
  GPIO_PORTE_DEN_R &= ~0x08u;
  GPIO_PORTE_AMSEL_R |= 0x08u;
  while ((SYSCTL_PRADC_R & SYSCTL_PRADC_R0) == 0) {
  }
  ADC0_ACTSS_R &= ~ADC_ACTSS_ASEN3;               /* sequencer 3: one sample of AIN0, started by the program */
  ADC0_EMUX_R &= ~ADC_EMUX_EM3_M;
  ADC0_SSMUX3_R = 0;
  ADC0_SSCTL3_R = ADC_SSCTL3_IE0 | ADC_SSCTL3_END0;
  ADC0_ACTSS_R |= ADC_ACTSS_ASEN3;
}

/* One conversion: 0 (0 V) to 4095 (3.3 V). Only the sampler task uses the ADC, so it needs no mutex. */
static uint32_t adc_read(void) {
  ADC0_PSSI_R = ADC_PSSI_SS3;
  while ((ADC0_RIS_R & ADC_RIS_INR3) == 0) {
  }
  uint32_t value = ADC0_SSFIFO3_R & 0xFFFu;
  ADC0_ISC_R = ADC_ISC_IN3;
  return value;
}

static void pwm_init(void) {
  SYSCTL_RCGCPWM_R |= SYSCTL_RCGCPWM_R0;          /* PWM module 0 on PB6 (M0PWM0) */
  SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R1;
  while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R1) == 0) {
  }
  GPIO_PORTB_AFSEL_R |= 0x40u;
  GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & ~GPIO_PCTL_PB6_M) | GPIO_PCTL_PB6_M0PWM0;
  GPIO_PORTB_DEN_R |= 0x40u;
  SYSCTL_RCC_R |= SYSCTL_RCC_USEPWMDIV;           /* PWM clock = system clock / 2 */
  SYSCTL_RCC_R = (SYSCTL_RCC_R & ~SYSCTL_RCC_PWMDIV_M) | SYSCTL_RCC_PWMDIV_2;
  while ((SYSCTL_PRPWM_R & SYSCTL_PRPWM_R0) == 0) {
  }
  PWM0_0_CTL_R = 0;
  PWM0_0_GENA_R = PWM_0_GENA_ACTLOAD_ONE | PWM_0_GENA_ACTCMPAD_ZERO; /* on at the start, off at CMPA */
  PWM0_0_LOAD_R = PERIOD - 1u;
  PWM0_0_CMPA_R = PERIOD - 2u;
  PWM0_0_CTL_R = PWM_0_CTL_ENABLE;
  PWM0_ENABLE_R |= PWM_ENABLE_PWM0EN;
}

/* duty: 0 (off) to 4095 (fully on) */
static void pwm_set(uint32_t duty) {
  uint32_t on = duty * (PERIOD - 1u) / 4095u;
  if (on < 1u) on = 1u;
  PWM0_0_CMPA_R = PERIOD - 1u - on;
}

static void sampler_task(void *parameter) {
  (void)parameter;
  TickType_t last_wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(50));
    uint16_t raw = (uint16_t)adc_read();
    xQueueSend(readings, &raw, 0);                /* 0: if the display task is behind, drop this one */
  }
}

static void display_task(void *parameter) {
  (void)parameter;
  unsigned n = 0;
  for (;;) {
    uint16_t raw;
    xQueueReceive(readings, &raw, portMAX_DELAY);
    pwm_set(raw);
    float volts = (float)raw * 3.3f / 4095.0f;
    if (++n % 20 == 0) {                          /* 20 readings of 50 ms: once a second */
      printf("t=%lu ms: %.2f V (%u of 4095)\n", (unsigned long)xTaskGetTickCount(), (double)volts, (unsigned)raw);
    }
  }
}

int main(void) {
  uart0_init();
  adc_init();
  pwm_init();
  printf("Turn the knob.\n");
  readings = xQueueCreate(8, sizeof(uint16_t));
  vQueueAddToRegistry(readings, "readings");
  xTaskCreate(sampler_task, "sampler", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
  xTaskCreate(display_task, "display", 256, NULL, 1, NULL);
  vTaskStartScheduler();
  for (;;) {
  }
}
