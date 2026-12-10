# FreeRTOS teaching examples for the TI TM4C123

Six small FreeRTOS projects written for teaching real-time operating systems in university embedded-systems courses. They target the TI TM4C123GH6PM microcontroller (Arm Cortex-M4 with FPU), the chip on the EK-TM4C123GXL LaunchPad. They build with `make`, using arm-none-eabi-gcc or the clang inside Zig, with no vendor SDK or IDE. They also run in [ZIA Studio](https://ziafoundry.com), a virtual lab for embedded-systems courses, where students can build, run and debug them without hardware.

| Project | What it teaches |
|---|---|
| `rtos-01-two-blinks` | Tasks and `vTaskDelay`: two LEDs blinking from two tasks |
| `rtos-02-priorities` | Priorities and preemption; a task that never blocks starves lower ones (SW1 swaps priorities) |
| `rtos-03-queue-buttons` | A queue: a button task sends commands to an LED task |
| `rtos-04-uart-mutex` | A mutex: two tasks share one UART; without the mutex their lines mix. The mutex is also what makes `printf` safe when two tasks print |
| `rtos-05-isr-semaphore` | An interrupt gives a binary semaphore; a task does the work. On a real board SW2 bounces, so one press can count more than once; the simulator's buttons are ideal |
| `rtos-06-pot-reader` | A sensor task reads a potentiometer on the ADC every 50 ms and sends readings through a queue; another task sets an LED's PWM brightness and prints the voltage |

Each `src/main.c` starts with a comment explaining the idea and a few things to try. The two JSON files in each folder are ZIA Studio project files; the Makefile does not need them.

## Build with make
The FreeRTOS kernel is a git submodule (`third_party/FreeRTOS-Kernel`, tag V11.3.3), so clone with `--recursive`:

```
git clone --recursive https://github.com/ziafoundry/freertos-examples
cd freertos-examples
make                                  # all six, with arm-none-eabi-gcc
make EXAMPLE=rtos-01-two-blinks       # one example
make TOOLCHAIN=clang ZIG=zig          # with the clang inside Zig
```

Each build gives `build/<example>.elf` and `build/<example>.hex`. If you cloned without `--recursive`, run `git submodule update --init` first.

`support/` has what a vendor SDK or ZIA Studio would otherwise add: the startup code and vector table (the kernel's SVC, PendSV and SysTick handlers wired in), the 50 MHz clock setup and `SystemCoreClock`, the Cortex-M4 core header `zia_cm4.h` (`NVIC_SetPriority` and the rest), the linker script for 256 KB flash and 32 KB RAM, a small C library whose `printf` writes to UART0, and the FreeRTOS hooks with `zia_freertos_assert`. They are under the same MIT licence. The rtos-06 circuit (a potentiometer on PE3, an LED with a 330 ohm resistor on PB6) is described at the top of its `main.c`.

What has been tested so far (2026-12-10), with GNU make on Ubuntu 24.04 (WSL):
- `make` with arm-none-eabi-gcc 13.2.1 (the Ubuntu package `gcc-arm-none-eabi`) and `make TOOLCHAIN=clang` with the clang 21.1.0 inside Zig 0.16.0: all six examples build without a warning.
- In ZIA Studio's simulator, with the same button presses and knob voltage, the clang builds give the same UART output and the same LED pin changes, in the same order within 0.001 ms, as the same examples built by ZIA Studio. The gcc builds give the same UART output and LED pattern, with times within 0.2 ms. The only exception is rtos-04's lines without the mutex, which mix in a different pattern, because how they mix depends on timing.
- That shows the builds match each other. None of the six has run on a real LaunchPad yet. With another clang, give `RTLIB=` a compiler-rt builtins library for Armv7E-M hard float; that path has not been tested.

## Kernel and configuration
- FreeRTOS kernel V11.3.3 (MIT licence), Cortex-M4F port, `heap_4`, 1 ms tick at a 50 MHz CPU clock. The kernel sources are not copied here; the Makefile uses the git submodule `third_party/FreeRTOS-Kernel`. (ZIA Studio adds the kernel automatically when a source file includes `FreeRTOS.h`.)
- The configuration is in [`config/FreeRTOSConfig.h`](config/FreeRTOSConfig.h).
- `include/tm4c123gh6pm.h` is ZIA's own register header, written from the public data sheet.
- What the simulator models, and what it does not: [`SIMULATION-NOTES.md`](SIMULATION-NOTES.md).

## Running them in ZIA Studio
1. Install ZIA Studio from https://ziafoundry.com (public beta).
2. The same six projects are built in: File, New project, then pick one of the FreeRTOS examples. Or open one of the folders here with File, Open folder.
3. Build and run (F5). Use breakpoints and stepping in the debugger; the logic analyser shows the LED pins.

A two-minute narrated demo in ZIA Studio (queue, a breakpoint inside a task, a mutex on a shared UART): https://youtu.be/3oqVsDhYe8k

## Licence
The example code, configuration, headers, `support/` files and Makefile in this repository are under the MIT licence (see `LICENSE`). The kernel in `third_party/FreeRTOS-Kernel` is the FreeRTOS project's own repository, with its own licence file. FreeRTOS is MIT licensed by Amazon Web Services; FreeRTOS is a trademark of Amazon Web Services, Inc. ZIA Studio is not made, sponsored or endorsed by Amazon Web Services. Arm and Cortex are registered trademarks of Arm Limited (or its subsidiaries) in the US and/or elsewhere; ZIA Studio is not made, sponsored or endorsed by Arm. TI, Tiva and LaunchPad are trademarks of Texas Instruments; ZIA Studio is not made, sponsored or endorsed by Texas Instruments.

ZIA Foundry is the brand of ZIA TECHNOLOGIES LTD, United Kingdom (company 17349446). info@ziafoundry.com
