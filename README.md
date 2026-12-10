# FreeRTOS teaching examples for ZIA Studio

Six small FreeRTOS projects written for teaching real-time operating systems in university embedded-systems courses. They run in [ZIA Studio](https://ziafoundry.com), a virtual laboratory for Windows and macOS, on a simulated TI TM4C123GH6PM microcontroller (Arm Cortex-M4F), so students can build, run and debug them without hardware.

| Project | What it teaches |
|---|---|
| `rtos-01-two-blinks` | Tasks and `vTaskDelay`: two LEDs blinking from two tasks |
| `rtos-02-priorities` | Priorities and preemption; a task that never blocks starves lower ones (SW1 swaps priorities) |
| `rtos-03-queue-buttons` | A queue: a button task sends commands to an LED task |
| `rtos-04-uart-mutex` | A mutex: two tasks share one UART; without the mutex their lines mix. The mutex is also what makes `printf` safe when two tasks print |
| `rtos-05-isr-semaphore` | An interrupt gives a binary semaphore; a task does the work. On a real board SW2 bounces, so one press can count more than once; the simulator's buttons are ideal |
| `rtos-06-pot-reader` | A sensor task reads the ADC and sends readings through a queue |

Each `src/main.c` starts with a comment explaining the idea and a few things to try.

A two-minute narrated demo (queue, a breakpoint inside a task, a mutex on a shared UART): https://youtu.be/3oqVsDhYe8k

## Kernel and configuration
- FreeRTOS kernel V11.3.3 (MIT licence), Cortex-M4F port, `heap_4`, 1 ms tick at a 50 MHz CPU clock. ZIA Studio adds the kernel automatically when a source file includes `FreeRTOS.h`. The kernel sources are not copied here; the Makefile uses the git submodule `third_party/FreeRTOS-Kernel`.
- The configuration ZIA Studio uses is in [`config/FreeRTOSConfig.h`](config/FreeRTOSConfig.h).
- `include/tm4c123gh6pm.h` is ZIA's own register header, written from the public data sheet.
- What the simulator models, and what it does not: [`SIMULATION-NOTES.md`](SIMULATION-NOTES.md).

## Running them
1. Install ZIA Studio from https://ziafoundry.com (public beta).
2. The same six projects are built in: File, New project, then pick one of the FreeRTOS examples. Or open one of the folders here with File, Open folder.
3. Build and run (F5). Use breakpoints and stepping in the debugger; the logic analyser shows the LED pins.

## Build without ZIA Studio
The repository builds on its own with `make`. The FreeRTOS kernel is a git submodule (`third_party/FreeRTOS-Kernel`, tag V11.3.3), so clone with `--recursive`:

```
git clone --recursive https://github.com/ziafoundry/freertos-examples
cd freertos-examples
make                                  # all six, with arm-none-eabi-gcc
make EXAMPLE=rtos-01-two-blinks       # one example
make TOOLCHAIN=clang ZIG=zig          # with the clang inside Zig
```

Each build gives `build/<example>.elf` and `build/<example>.hex`. If you cloned without `--recursive`, run `git submodule update --init` first.

`support/` has what ZIA Studio would otherwise add: the startup code and vector table (the kernel's SVC, PendSV and SysTick handlers wired in), the 50 MHz clock setup and `SystemCoreClock`, the Cortex-M4 core header `zia_cm4.h` (`NVIC_SetPriority` and the rest), the linker script for 256 KB flash and 32 KB RAM, a small C library whose `printf` writes to UART0, and the FreeRTOS hooks with `zia_freertos_assert`. They are ZIA Studio's own files, under the same MIT licence.

Tested so far: only `make TOOLCHAIN=clang` with the clang 21.1.0 inside Zig 0.16.0 (the compiler ZIA Studio uses), with GNU make on Ubuntu 24.04 (WSL). All six examples built without a warning. In ZIA Studio's simulator, with the same button presses and knob voltage, each one gave the same UART output as the same example built by ZIA Studio, and the same LED pin changes in the same order, within 0.001 ms (2026-12-10). The `arm-none-eabi-gcc` path (the default) has not been tested yet. With another clang, give `RTLIB=` a compiler-rt builtins library for Armv7E-M hard float; that path has not been tested either.

## Licence
The example code, configuration, headers, `support/` files and Makefile in this repository are under the MIT licence (see `LICENSE`). The kernel in `third_party/FreeRTOS-Kernel` is the FreeRTOS project's own repository, with its own licence file. FreeRTOS is MIT licensed by Amazon Web Services; FreeRTOS is a trademark of Amazon Web Services, Inc. ZIA Studio is not made, sponsored or endorsed by Amazon Web Services. Arm and Cortex are registered trademarks of Arm Limited (or its subsidiaries) in the US and/or elsewhere; ZIA Studio is not made, sponsored or endorsed by Arm. TI, Tiva and LaunchPad are trademarks of Texas Instruments; ZIA Studio is not made, sponsored or endorsed by Texas Instruments.

ZIA Foundry is the brand of ZIA TECHNOLOGIES LTD, United Kingdom (company 17349446). info@ziafoundry.com
