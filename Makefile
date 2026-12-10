# Builds the FreeRTOS examples without ZIA Studio.
#
#   make                                  all six examples, with arm-none-eabi-gcc
#   make EXAMPLE=rtos-01-two-blinks       one example
#   make TOOLCHAIN=clang ZIG=zig          with the clang inside Zig (what ZIA Studio uses)
#   make TOOLCHAIN=clang RTLIB=<path>     with an LLVM clang and ld.lld; RTLIB is a compiler-rt builtins library
#                                         for Armv7E-M hard float (for example from the LLVM Embedded Toolchain
#                                         for Arm)
#   make clean
#
# Output: build/<example>.elf and build/<example>.hex. The kernel comes from the git submodule
# third_party/FreeRTOS-Kernel (clone with --recursive, or run: git submodule update --init).
#
# Copyright (c) 2026 ZIA TECHNOLOGIES LTD. SPDX-License-Identifier: MIT (see LICENSE).

EXAMPLES := $(sort $(notdir $(wildcard examples/rtos-*)))
EXAMPLE  ?= $(EXAMPLES)
TOOLCHAIN ?= gcc
BUILD    ?= build
KERNEL   ?= third_party/FreeRTOS-Kernel

# as in ZIA Studio: -Og for the examples, -Os for the kernel and the support files
OPT         ?= -Og
KERNEL_OPT  ?= -Os
SUPPORT_OPT ?= -Os

CPU := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
HEX_FORMAT := ihex

ifeq ($(TOOLCHAIN),gcc)
  # make has its own default CC (cc), so "CC ?=" would not take effect: set it unless given on the command line
  ifeq ($(origin CC),default)
    CC := arm-none-eabi-gcc
  endif
  OBJCOPY ?= arm-none-eabi-objcopy
  LINK = $(CC) $(CPU) -nostdlib -nostartfiles -T support/tm4c123gh6pm.ld -Wl,--gc-sections \
         -Wl,-Map=$(BUILD)/$*.map -o $@ $(filter %.o,$^) -lgcc
  RTLIB :=
else ifeq ($(TOOLCHAIN),clang)
  ifdef ZIG
    CC := $(ZIG) clang
    LD := $(ZIG) ld.lld
    OBJCOPY := $(ZIG) objcopy
    HEX_FORMAT := hex
    # zig env prints lib_dir (JSON in older versions, ZON in newer ones); clang needs it for stdint.h and friends
    ZIG_LIB := $(shell $(ZIG) env | sed -n 's/.*lib_dir[^"]*"\([^"]*\)".*/\1/p' | sed 's/\\\\/\//g')
    TARGET_FLAGS := -resource-dir $(ZIG_LIB)
    RTLIB := $(BUILD)/libcompiler_rt.a
  else
    ifeq ($(origin CC),default)
      CC := clang
    endif
    ifeq ($(origin LD),default)
      LD := ld.lld
    endif
    OBJCOPY ?= llvm-objcopy
    ifndef RTLIB
      $(error TOOLCHAIN=clang needs ZIG=<path to zig> or RTLIB=<compiler-rt builtins for armv7em hard float>)
    endif
  endif
  CPU := --target=thumbv7em-none-eabihf $(CPU) $(TARGET_FLAGS)
  CFLAGS_TOOLCHAIN := -nostdlibinc
  LINK = $(LD) -T support/tm4c123gh6pm.ld --gc-sections --no-dynamic-linker --build-id=none \
         -Map=$(BUILD)/$*.map -o $@ $(filter %.o,$^) --start-group $(RTLIB) --end-group
else
  $(error TOOLCHAIN must be gcc or clang)
endif

INCLUDES := -Iconfig -Iinclude -Isupport/include -I$(KERNEL)/include -I$(KERNEL)/portable/GCC/ARM_CM4F
DEFINES  := -DPART_TM4C123GH6PM -DTM4C123GH6PM -D__ZIA_TM4C123GH6PM__=1
COMMON   := $(CPU) $(CFLAGS_TOOLCHAIN) -std=gnu11 -g -ffunction-sections -fdata-sections -fno-common \
            -fno-unwind-tables -fno-asynchronous-unwind-tables $(INCLUDES) $(DEFINES) -MMD -MP
CFLAGS   ?= -Wall
# the kernel is someone else's code: no warnings, as in ZIA Studio
KERNEL_FLAGS  := $(COMMON) $(KERNEL_OPT) -w
# our C library and startup must not turn their own loops into calls to memset or memcpy
SUPPORT_FLAGS := $(COMMON) $(SUPPORT_OPT) -ffreestanding -Wall
# the port's handlers under the names of the vector table (support/startup.c)
PORT_DEFINES  := -DvPortSVCHandler=SVC_Handler -DxPortPendSVHandler=PendSV_Handler -DxPortSysTickHandler=SysTick_Handler

KERNEL_SRC  := tasks.c queue.c list.c timers.c event_groups.c stream_buffer.c portable/MemMang/heap_4.c
KERNEL_OBJ  := $(addprefix $(BUILD)/kernel/,$(notdir $(KERNEL_SRC:.c=.o))) $(BUILD)/kernel/port.o
SUPPORT_SRC := support/startup.c support/crt0.c support/zia_freertos.c support/libc/stdio.c \
               support/libc/string.c support/libc/stdlib.c
SUPPORT_OBJ := $(addprefix $(BUILD)/support/,$(notdir $(SUPPORT_SRC:.c=.o)))

.PHONY: all clean
# keep the object files between builds
.SECONDARY:
all: $(foreach e,$(EXAMPLE),$(BUILD)/$(e).elf $(BUILD)/$(e).hex)

$(KERNEL)/tasks.c:
	$(error The kernel is missing: run "git submodule update --init" (or clone with --recursive))

$(BUILD)/%.elf: $(BUILD)/%/main.o $(SUPPORT_OBJ) $(KERNEL_OBJ) $(RTLIB) support/tm4c123gh6pm.ld
	$(LINK)

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O $(HEX_FORMAT) $< $@

$(BUILD)/%/main.o: examples/%/src/main.c | $(KERNEL)/tasks.c
	@mkdir -p $(dir $@)
	$(CC) $(COMMON) $(OPT) $(CFLAGS) -Wno-unused-but-set-variable -c $< -o $@

$(BUILD)/kernel/port.o: $(KERNEL)/portable/GCC/ARM_CM4F/port.c | $(KERNEL)/tasks.c
	@mkdir -p $(dir $@)
	$(CC) $(KERNEL_FLAGS) $(PORT_DEFINES) -c $< -o $@

$(BUILD)/kernel/heap_4.o: $(KERNEL)/portable/MemMang/heap_4.c | $(KERNEL)/tasks.c
	@mkdir -p $(dir $@)
	$(CC) $(KERNEL_FLAGS) -c $< -o $@

$(BUILD)/kernel/%.o: $(KERNEL)/%.c | $(KERNEL)/tasks.c
	@mkdir -p $(dir $@)
	$(CC) $(KERNEL_FLAGS) -c $< -o $@

$(BUILD)/support/%.o: support/%.c
	@mkdir -p $(dir $@)
	$(CC) $(SUPPORT_FLAGS) -c $< -o $@

$(BUILD)/support/%.o: support/libc/%.c
	@mkdir -p $(dir $@)
	$(CC) $(SUPPORT_FLAGS) -c $< -o $@

# compiler-rt from Zig's own sources: the helper functions for double arithmetic and the like
$(BUILD)/libcompiler_rt.a:
	@mkdir -p $(dir $@)
	$(ZIG) build-lib --cache-dir $(BUILD)/zig-cache -target thumb-freestanding-eabihf -mcpu=cortex_m4+vfp4d16sp -OReleaseSmall \
	  -ffunction-sections -fdata-sections -fno-stack-check $(ZIG_LIB)/compiler_rt.zig -femit-bin=$@

clean:
	rm -rf $(BUILD)

-include $(wildcard $(BUILD)/*/*.d)
