/* Linker script for the TM4C123GH6PM (256 KB flash, 32 KB RAM): the one ZIA Studio writes for these examples
 * (stackBytes 1024, heapBytes 0 in each zia-project.json). The main stack (MSP) is used before the scheduler
 * starts and by interrupt handlers after; each task has its own stack in the FreeRTOS heap (configTOTAL_HEAP_SIZE).
 *
 * Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 262144
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 32768
}

ENTRY(Reset_Handler)

__zia_stack_size = 1024;
__zia_heap_size = 0;

SECTIONS
{
  /* The vector table must be first in flash, at address 0. */
  .isr_vector :
  {
    __zia_vectors_start = .;
    KEEP(*(.isr_vector)) KEEP(*(.isr_vector.*)) KEEP(*(.intvecs)) KEEP(*(.vectors)) KEEP(*(RESET))
    __zia_vectors_end = .;
  } > FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text .text.* .gnu.linkonce.t.*)
    *(.glue_7) *(.glue_7t) *(.vfp11_veneer) *(.v4_bx)
    KEEP(*(.init)) KEEP(*(.fini))
    . = ALIGN(4);
  } > FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata .rodata.* .gnu.linkonce.r.* .constdata .constdata.*)
    . = ALIGN(4);
  } > FLASH

  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > FLASH
  .ARM.exidx :
  {
    __exidx_start = .;
    *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    __exidx_end = .;
  } > FLASH

  .preinit_array :
  {
    __preinit_array_start = .;
    KEEP(*(.preinit_array*))
    __preinit_array_end = .;
  } > FLASH
  .init_array :
  {
    __init_array_start = .;
    KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
    KEEP(*(.init_array))
    __init_array_end = .;
  } > FLASH
  .fini_array :
  {
    __fini_array_start = .;
    KEEP(*(SORT_BY_INIT_PRIORITY(.fini_array.*)))
    KEEP(*(.fini_array))
    __fini_array_end = .;
  } > FLASH

  /* Variables with a starting value: stored in flash, copied to RAM at reset. */
  .data : ALIGN(4)
  {
    _sdata = .;
    *(.data .data.* .gnu.linkonce.d.*)
    . = ALIGN(4);
    _edata = .;
  } > RAM AT > FLASH
  _sidata = LOADADDR(.data);

  /* Variables that start at zero. */
  .bss (NOLOAD) : ALIGN(4)
  {
    _sbss = .;
    *(.bss .bss.* .gnu.linkonce.b.*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > RAM

  .noinit (NOLOAD) : ALIGN(4) { *(.noinit .noinit.*) } > RAM

  .heap (NOLOAD) : ALIGN(8)
  {
    __heap_start = .;
    . = . + __zia_heap_size;
    __heap_end = .;
  } > RAM

  _estack = ORIGIN(RAM) + LENGTH(RAM);
  __stack_limit = _estack - __zia_stack_size;
  ASSERT(__heap_end <= __stack_limit, "ZIA_RAM_FULL")
  ASSERT(_sidata + (_edata - _sdata) <= ORIGIN(FLASH) + LENGTH(FLASH), "ZIA_FLASH_FULL")

  /* Other names for the same places, used by startup files from other tools. */
  PROVIDE(__StackTop = _estack);
  PROVIDE(__stack = _estack);
  PROVIDE(__initial_sp_zia = _estack);
  PROVIDE(__data_start__ = _sdata);
  PROVIDE(__data_end__ = _edata);
  PROVIDE(__bss_start__ = _sbss);
  PROVIDE(__bss_end__ = _ebss);
  PROVIDE(_ldata = _sidata);
  PROVIDE(_data = _sdata);
  PROVIDE(_bss = _sbss);
  PROVIDE(__etext = _sidata);
  PROVIDE(end = __heap_start);
}
