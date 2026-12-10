# What ZIA Studio's simulator models for FreeRTOS, and what it does not

ZIA Studio is a teaching IDE that simulates the TI TM4C123GH6PM (Cortex-M4F). This note states what we have and have not checked for FreeRTOS on it.

## The kernel as built

- FreeRTOS-Kernel V11.3.3, port `GCC/ARM_CM4F`, `heap_4`: tag V11.3.3 of github.com/FreeRTOS/FreeRTOS-Kernel, commit 89592801dd8b73329a7583719b7e3567b50910e5. This repository has it as the submodule `third_party/FreeRTOS-Kernel` at that commit.
- ZIA Studio ships 31 files of the kernel (the sources it compiles, their headers and `LICENSE.md`) from the release zip `FreeRTOS-KernelV11.3.3.zip` (SHA-256 dd728be9ecfdcea4121b89ed015dff77eb0d3fa8ce2bff4b660da748b298990f, recorded when we imported it). On 2026-12-10 we compared each of those 31 files byte for byte with the same file at commit 89592801dd8b: all 31 are identical.
- The port handlers get our vector table names through `-D` flags on `port.c` (`vPortSVCHandler=SVC_Handler` and so on), not by editing. The Makefile here does the same.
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

## What ZIA Studio's RTOS tests check (simulator only)

- Kernel test (`test/freertos.test.ts` in ZIA Studio's source): two blinking tasks keep 250 ms and 400 ms periods (within 2 ms); two tasks holding values in S16-S31 and summing floats across many switches report zero errors. A program's own `SysTick_Handler` gives a clear build error. This test was not part of the 2026-12-10 run below.
- Six examples (`test/rtos-examples.test.ts`): delayed tasks (within 0.1 ms); priorities, `vTaskDelayUntil` and starvation; a queue; UART lines mixed without a mutex, clean with one; a GPIO interrupt giving a semaphore with `portYIELD_FROM_ISR`, the task running within 0.1 ms; ADC and PWM tasks.

## Run on 2026-12-10

Each example was built twice: by ZIA Studio's build service, and by this repository's Makefile (`make TOOLCHAIN=clang`, the clang 21.1.0 inside Zig 0.16.0, GNU make on Ubuntu 24.04 in WSL). Both builds had no warnings. Each ELF then ran in ZIA Studio's simulator core (`zia_sim.exe`) with the inputs of the example tests. The two builds gave the same UART output, and the same LED pin changes in the same order within 0.001 ms. Results of the Makefile build:

| Example | Inputs | Result |
|---|---|---|
| `rtos-01-two-blinks` | 2.1 s | Red every 250 ms, blue every 400 ms; largest gap error 0.02 ms |
| `rtos-02-priorities` | 2.6 s, SW1 at 1200 ms | Red on at 500 ms intervals for 100 ms, green off exactly then; after SW1 red never comes on again; UART `t=1200 ms: worker priority 2, urgent priority 1` |
| `rtos-03-queue-buttons` | 1 s, SW1 at 200 ms, SW2 at 600 ms | Red on 14.6 ms after SW1, off 14.6 ms after SW2; UART `SW1: red`, `SW2: off` |
| `rtos-04-uart-mutex` | 1.5 s, SW1 at 700 ms | Without the mutex 26 of 26 lines mixed; with it 0 of 30 |
| `rtos-05-isr-semaphore` | 1 s, SW2 at 300 ms | Blue toggled 10.4 microseconds after the press; UART `SW2 pressed 1 time` |
| `rtos-06-pot-reader` | 2.1 s, knob 1.65 V; 120 ms, knob 0.825 V | UART `t=1000 ms: 1.65 V (2048 of 4095)` and the same at 2000 ms; PB6 PWM duty 0.25 at 0.825 V |

No run gave a simulator warning.

The same day the six examples were also built with arm-none-eabi-gcc 13.2.1 (`make`, no warnings) and run with the same inputs. Against the clang builds above: the same UART output and LED pattern, with times within 0.2 ms; in rtos-02 a UART pin change and an LED change about 0.1 ms apart swap order; rtos-04's lines without the mutex mix in a different pattern (how they mix depends on timing), and with the mutex the lines are the same. No example has run on a real LaunchPad yet.

## Known differences from hardware

- Integer instructions are checked in lockstep with Unicorn (QEMU based), not an Arm model. Exceptions and the NVIC are tested against the Armv7-M ARM and the TI data sheet; FPU results against separately computed IEEE-754 values.
- One hardware check so far, on one LaunchPad, with a polling blink and UART program. No interrupt, FPU code or FreeRTOS program has run on that chip, and no timing was measured with an instrument.
- The simulator stops at the entry of a fault handler and reports the fault, like a debugger's vector catch.
- The debugger has no task-aware view: no task list or per-task stacks.
- Peripherals are ideal (the ADC has no noise).
