# FreeRTOS teaching examples for ZIA Studio

Six small FreeRTOS projects used to teach real-time operating systems in university embedded-systems courses. They run in [ZIA Studio](https://ziafoundry.com), a virtual laboratory for Windows and macOS, on a simulated TI TM4C123GH6PM microcontroller (Arm Cortex-M4F), so students can build, run and debug them without hardware.

| Project | What it teaches |
|---|---|
| `rtos-01-two-blinks` | Tasks and `vTaskDelay`: two LEDs blinking from two tasks |
| `rtos-02-priorities` | Priorities and preemption; a task that never blocks starves lower ones (SW1 swaps priorities) |
| `rtos-03-queue-buttons` | A queue: a button task sends commands to an LED task |
| `rtos-04-uart-mutex` | A mutex: two tasks share one UART; without the mutex their lines mix |
| `rtos-05-isr-semaphore` | An interrupt gives a binary semaphore; a task does the work |
| `rtos-06-pot-reader` | A sensor task reads the ADC and sends readings through a queue |

Each `src/main.c` starts with a comment explaining the idea and a few things to try.

A two-minute narrated demo (queue, a breakpoint inside a task, a mutex on a shared UART): https://youtu.be/3oqVsDhYe8k

## Kernel and configuration
- FreeRTOS kernel V11.3.3 (MIT licence), Cortex-M4F port, `heap_4`, 1 ms tick at a 50 MHz CPU clock. ZIA Studio adds the kernel automatically when a source file includes `FreeRTOS.h`; the kernel sources are not copied here.
- The configuration ZIA Studio uses is in [`config/FreeRTOSConfig.h`](config/FreeRTOSConfig.h).
- `include/tm4c123gh6pm.h` is ZIA's own register header, written from the public data sheet.
- What the simulator models, and what it does not: [`SIMULATION-NOTES.md`](SIMULATION-NOTES.md).

## Running them
1. Install ZIA Studio from https://ziafoundry.com (public beta).
2. The same six projects are built in: File, New project, then pick one of the FreeRTOS examples. Or open one of the folders here with File, Open folder.
3. Build and run (F5). Use breakpoints and stepping in the debugger; the logic analyser shows the LED pins.

## Licence
The example code, configuration and header in this repository are under the MIT licence (see `LICENSE`). FreeRTOS is MIT licensed by Amazon Web Services; FreeRTOS is a trademark of Amazon Web Services, Inc. ZIA Studio is not made, sponsored or endorsed by Amazon Web Services.

ZIA Foundry is the brand of ZIA TECHNOLOGIES LTD, United Kingdom (company 17349446). info@ziafoundry.com
