# What ZIA Studio's simulator models for FreeRTOS, and what it does not

ZIA Studio is a teaching IDE that simulates the TI TM4C123GH6PM (Cortex-M4F). This note states what we have and have not checked for FreeRTOS on it.

## The kernel as built

- FreeRTOS-Kernel V11.3.3, port `GCC/ARM_CM4F`, `heap_4`.
- From the release zip; our import record says each file was compared byte for byte with it. Our tests do not hash the files and we did not re-verify for this note. The port handlers get our vector table names through `-D` flags on `port.c` (`vPortSVCHandler=SVC_Handler` and so on), not by editing.
- Default `FreeRTOSConfig.h` (a project's own replaces it): `configCPU_CLOCK_HZ` 50 MHz, tick 1000 Hz, 8 priorities, 16 KB heap, `configPRIO_BITS` 3, kernel priority 7, max syscall priority 5. On: preemption, time slicing, port-optimised task selection, mutexes, recursive mutexes, counting semaphores, timers, task notifications, trace facility, stack check 2, idle and malloc-failed hooks, handler installation check. Off: tickless idle, static allocation, queue sets, run-time stats, tick hook.
- The default idle hook runs `WFI`; stack overflow, malloc failure and `configASSERT` stop in named functions.

## The Cortex-M4F core, feature by feature

| Feature | Status | Notes |
|---|---|---|
| SysTick | Modelled | Period exact in simulated time |
| SVC | Modelled | Including escalation and lockup rules |
| PendSV | Modelled | |
| Exception entry and return | Modelled | Frame, alignment, EXC_RETURN forms, INVPC and stacking faults |
| Tail-chaining, late arrival | Partly | Handler order is right. Each return unstacks and the next entry stacks again; no late arrival. Cycle cost differs |
| NVIC priorities, BASEPRI, PRIMASK | Modelled | 3 priority bits, PRIGROUP, BASEPRI_MAX |
| PSP/MSP, CONTROL | Modelled | |
| FPU context | Partly | FPCA, 26-word frame, EXC_RETURN 0xFFFFFFE9/ED. No lazy stacking: S0-S15 and FPSCR are written at entry; LSPACT and FPCAR stay 0 |
| WFI | Modelled | Time skips to the next event; WFE is a NOP |
| Cycle timing | Approximate | About one cycle per instruction plus one per memory access and taken branch; 12 cycles entry, 10 return. No flash wait states, prefetch or bus contention. Tick period exact, work between ticks not cycle accurate. Never measured on a chip |

## What the RTOS tests check (simulator only, not re-run for this note)

- Kernel test: two blinking tasks keep 250 ms and 400 ms periods (within 2 ms); two tasks holding values in S16-S31 and summing floats across many switches report zero errors. A program's own `SysTick_Handler` gives a clear build error.
- Six examples: delayed tasks (within 0.1 ms); priorities, `vTaskDelayUntil` and starvation; a queue; UART lines mixed without a mutex, clean with one; a GPIO interrupt giving a semaphore with `portYIELD_FROM_ISR`, the task running within 0.1 ms; ADC and PWM tasks.

## Known differences from hardware

- Integer instructions are checked in lockstep with Unicorn (QEMU based), not an Arm model. Exceptions and the NVIC are tested against the Armv7-M ARM and the TI data sheet; FPU results against separately computed IEEE-754 values.
- One hardware check so far, on one LaunchPad, with a polling blink and UART program. No interrupt, FPU code or FreeRTOS program has run on that chip, and no timing was measured with an instrument.
- The simulator stops at the entry of a fault handler and reports the fault, like a debugger's vector catch.
- The debugger has no task-aware view: no task list or per-task stacks.
- Peripherals are ideal (the ADC has no noise).
