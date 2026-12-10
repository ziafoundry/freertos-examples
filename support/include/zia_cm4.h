/*
 * zia_cm4.h: the Cortex-M4 core for ZIA Studio programs: SysTick, NVIC, system control block, FPU and the
 * usual intrinsic functions (__enable_irq, __WFI, ...) with the names CMSIS programs use.
 *
 * Copyright (c) 2026 ZIA TECHNOLOGIES LTD. Written from the Armv7-M Architecture Reference Manual.
 * You may use, copy and change this file freely in your own programs.
 * SPDX-License-Identifier: MIT (see LICENSE).
 *
 * Included by tm4c123gh6pm.h. IRQn_Type must be defined before this file.
 */
#ifndef ZIA_CM4_H
#define ZIA_CM4_H

#include <stdint.h>

#ifndef __I
#define __I  volatile const
#endif
#ifndef __O
#define __O  volatile
#endif
#ifndef __IO
#define __IO volatile
#endif
#ifndef __IM
#define __IM  volatile const
#endif
#ifndef __OM
#define __OM  volatile
#endif
#ifndef __IOM
#define __IOM volatile
#endif

#ifndef __STATIC_INLINE
#define __STATIC_INLINE static inline
#endif
#ifndef __STATIC_FORCEINLINE
#define __STATIC_FORCEINLINE __attribute__((always_inline)) static inline
#endif
#ifndef __ASM
#define __ASM __asm
#endif
#ifndef __INLINE
#define __INLINE inline
#endif
#ifndef __WEAK
#define __WEAK __attribute__((weak))
#endif
#ifndef __PACKED
#define __PACKED __attribute__((packed))
#endif
#ifndef __ALIGNED
#define __ALIGNED(x) __attribute__((aligned(x)))
#endif
#ifndef __NO_RETURN
#define __NO_RETURN __attribute__((noreturn))
#endif
#ifndef __USED
#define __USED __attribute__((used))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------ core registers */

typedef struct {
  __IO uint32_t CTRL;    /* 0xE000E010 control and status */
  __IO uint32_t LOAD;    /* 0xE000E014 reload value */
  __IO uint32_t VAL;     /* 0xE000E018 current value */
  __I  uint32_t CALIB;   /* 0xE000E01C calibration */
} SysTick_Type;

typedef struct {
  __IO uint32_t ISER[8];         /* 0xE000E100 set enable */
  uint32_t RESERVED0[24];
  __IO uint32_t ICER[8];         /* 0xE000E180 clear enable */
  uint32_t RESERVED1[24];
  __IO uint32_t ISPR[8];         /* 0xE000E200 set pending */
  uint32_t RESERVED2[24];
  __IO uint32_t ICPR[8];         /* 0xE000E280 clear pending */
  uint32_t RESERVED3[24];
  __IO uint32_t IABR[8];         /* 0xE000E300 active */
  uint32_t RESERVED4[56];
  __IO uint8_t  IP[240];         /* 0xE000E400 priority, one byte each */
  uint32_t RESERVED5[644];
  __O  uint32_t STIR;            /* 0xE000EF00 software trigger */
} NVIC_Type;

typedef struct {
  __I  uint32_t CPUID;           /* 0xE000ED00 */
  __IO uint32_t ICSR;            /* 0xE000ED04 interrupt control and state */
  __IO uint32_t VTOR;            /* 0xE000ED08 vector table offset */
  __IO uint32_t AIRCR;           /* 0xE000ED0C application interrupt and reset control */
  __IO uint32_t SCR;             /* 0xE000ED10 system control */
  __IO uint32_t CCR;             /* 0xE000ED14 configuration and control */
  __IO uint8_t  SHP[12];         /* 0xE000ED18 system handler priorities */
  __IO uint32_t SHCSR;           /* 0xE000ED24 */
  __IO uint32_t CFSR;            /* 0xE000ED28 configurable fault status */
  __IO uint32_t HFSR;            /* 0xE000ED2C hard fault status */
  __IO uint32_t DFSR;            /* 0xE000ED30 */
  __IO uint32_t MMFAR;           /* 0xE000ED34 */
  __IO uint32_t BFAR;            /* 0xE000ED38 */
  __IO uint32_t AFSR;            /* 0xE000ED3C */
  __I  uint32_t PFR[2];
  __I  uint32_t DFR;
  __I  uint32_t ADR;
  __I  uint32_t MMFR[4];
  __I  uint32_t ISAR[5];
  uint32_t RESERVED0[5];
  __IO uint32_t CPACR;           /* 0xE000ED88 coprocessor access control (FPU) */
} SCB_Type;

typedef struct {
  uint32_t RESERVED0[1];
  __IO uint32_t FPCCR;           /* 0xE000EF34 */
  __IO uint32_t FPCAR;           /* 0xE000EF38 */
  __IO uint32_t FPDSCR;          /* 0xE000EF3C */
} FPU_Type;

#define SCS_BASE        0xE000E000UL
#define SysTick_BASE    (SCS_BASE + 0x0010UL)
#define NVIC_BASE       (SCS_BASE + 0x0100UL)
#define SCB_BASE        (SCS_BASE + 0x0D00UL)
#define FPU_BASE        (SCS_BASE + 0x0F30UL)

#define SysTick         ((SysTick_Type *) SysTick_BASE)
#define NVIC            ((NVIC_Type *) NVIC_BASE)
#define SCB             ((SCB_Type *) SCB_BASE)
#define FPU             ((FPU_Type *) FPU_BASE)

#define SysTick_CTRL_COUNTFLAG_Msk  (1UL << 16)
#define SysTick_CTRL_CLKSOURCE_Msk  (1UL << 2)
#define SysTick_CTRL_TICKINT_Msk    (1UL << 1)
#define SysTick_CTRL_ENABLE_Msk     (1UL << 0)
#define SysTick_LOAD_RELOAD_Msk     (0xFFFFFFUL)
#define SysTick_VAL_CURRENT_Msk     (0xFFFFFFUL)

#define SCB_ICSR_PENDSVSET_Msk      (1UL << 28)
#define SCB_ICSR_PENDSTSET_Msk      (1UL << 26)
#define SCB_AIRCR_VECTKEY_Pos       16U
#define SCB_AIRCR_SYSRESETREQ_Msk   (1UL << 2)
#define SCB_SCR_SLEEPDEEP_Msk       (1UL << 2)

/* ------------------------------------------------------------------ intrinsics */

__STATIC_FORCEINLINE void __enable_irq(void)  { __ASM volatile ("cpsie i" : : : "memory"); }
__STATIC_FORCEINLINE void __disable_irq(void) { __ASM volatile ("cpsid i" : : : "memory"); }
__STATIC_FORCEINLINE void __enable_fault_irq(void)  { __ASM volatile ("cpsie f" : : : "memory"); }
__STATIC_FORCEINLINE void __disable_fault_irq(void) { __ASM volatile ("cpsid f" : : : "memory"); }
__STATIC_FORCEINLINE void __NOP(void) { __ASM volatile ("nop"); }
__STATIC_FORCEINLINE void __WFI(void) { __ASM volatile ("wfi" : : : "memory"); }
__STATIC_FORCEINLINE void __WFE(void) { __ASM volatile ("wfe" : : : "memory"); }
__STATIC_FORCEINLINE void __SEV(void) { __ASM volatile ("sev"); }
__STATIC_FORCEINLINE void __ISB(void) { __ASM volatile ("isb 0xF" : : : "memory"); }
__STATIC_FORCEINLINE void __DSB(void) { __ASM volatile ("dsb 0xF" : : : "memory"); }
__STATIC_FORCEINLINE void __DMB(void) { __ASM volatile ("dmb 0xF" : : : "memory"); }

__STATIC_FORCEINLINE uint32_t __get_PRIMASK(void) { uint32_t r; __ASM volatile ("mrs %0, primask" : "=r" (r) :: "memory"); return r; }
__STATIC_FORCEINLINE void __set_PRIMASK(uint32_t v) { __ASM volatile ("msr primask, %0" : : "r" (v) : "memory"); }
__STATIC_FORCEINLINE uint32_t __get_BASEPRI(void) { uint32_t r; __ASM volatile ("mrs %0, basepri" : "=r" (r)); return r; }
__STATIC_FORCEINLINE void __set_BASEPRI(uint32_t v) { __ASM volatile ("msr basepri, %0" : : "r" (v) : "memory"); }
__STATIC_FORCEINLINE uint32_t __get_CONTROL(void) { uint32_t r; __ASM volatile ("mrs %0, control" : "=r" (r)); return r; }
__STATIC_FORCEINLINE void __set_CONTROL(uint32_t v) { __ASM volatile ("msr control, %0" : : "r" (v) : "memory"); __ISB(); }
__STATIC_FORCEINLINE uint32_t __get_MSP(void) { uint32_t r; __ASM volatile ("mrs %0, msp" : "=r" (r)); return r; }
__STATIC_FORCEINLINE void __set_MSP(uint32_t v) { __ASM volatile ("msr msp, %0" : : "r" (v) : ); }
__STATIC_FORCEINLINE uint32_t __get_PSP(void) { uint32_t r; __ASM volatile ("mrs %0, psp" : "=r" (r)); return r; }
__STATIC_FORCEINLINE void __set_PSP(uint32_t v) { __ASM volatile ("msr psp, %0" : : "r" (v) : ); }
__STATIC_FORCEINLINE uint32_t __get_IPSR(void) { uint32_t r; __ASM volatile ("mrs %0, ipsr" : "=r" (r)); return r; }
__STATIC_FORCEINLINE uint32_t __RBIT(uint32_t v) { uint32_t r; __ASM ("rbit %0, %1" : "=r" (r) : "r" (v)); return r; }
__STATIC_FORCEINLINE uint32_t __REV(uint32_t v) { return __builtin_bswap32(v); }
__STATIC_FORCEINLINE uint8_t __CLZ(uint32_t v) { return v == 0U ? 32U : (uint8_t)__builtin_clz(v); }

/* ------------------------------------------------------------------ NVIC functions */

__STATIC_INLINE void NVIC_EnableIRQ(IRQn_Type n) {
  if ((int32_t)n >= 0) NVIC->ISER[((uint32_t)n) >> 5] = 1UL << (((uint32_t)n) & 31U);
}
__STATIC_INLINE void NVIC_DisableIRQ(IRQn_Type n) {
  if ((int32_t)n >= 0) { NVIC->ICER[((uint32_t)n) >> 5] = 1UL << (((uint32_t)n) & 31U); __DSB(); __ISB(); }
}
__STATIC_INLINE uint32_t NVIC_GetEnableIRQ(IRQn_Type n) {
  return (int32_t)n >= 0 ? ((NVIC->ISER[((uint32_t)n) >> 5] >> (((uint32_t)n) & 31U)) & 1U) : 0U;
}
__STATIC_INLINE void NVIC_SetPendingIRQ(IRQn_Type n) {
  if ((int32_t)n >= 0) NVIC->ISPR[((uint32_t)n) >> 5] = 1UL << (((uint32_t)n) & 31U);
}
__STATIC_INLINE void NVIC_ClearPendingIRQ(IRQn_Type n) {
  if ((int32_t)n >= 0) NVIC->ICPR[((uint32_t)n) >> 5] = 1UL << (((uint32_t)n) & 31U);
}
__STATIC_INLINE uint32_t NVIC_GetPendingIRQ(IRQn_Type n) {
  return (int32_t)n >= 0 ? ((NVIC->ISPR[((uint32_t)n) >> 5] >> (((uint32_t)n) & 31U)) & 1U) : 0U;
}
__STATIC_INLINE void NVIC_SetPriority(IRQn_Type n, uint32_t priority) {
  uint8_t v = (uint8_t)((priority << (8U - __NVIC_PRIO_BITS)) & 0xFFU);
  if ((int32_t)n >= 0) NVIC->IP[(uint32_t)n] = v;
  else SCB->SHP[(((uint32_t)n) & 0xFU) - 4U] = v;
}
__STATIC_INLINE uint32_t NVIC_GetPriority(IRQn_Type n) {
  if ((int32_t)n >= 0) return (uint32_t)NVIC->IP[(uint32_t)n] >> (8U - __NVIC_PRIO_BITS);
  return (uint32_t)SCB->SHP[(((uint32_t)n) & 0xFU) - 4U] >> (8U - __NVIC_PRIO_BITS);
}
__STATIC_INLINE void NVIC_SystemReset(void) {
  __DSB();
  SCB->AIRCR = (0x5FAUL << SCB_AIRCR_VECTKEY_Pos) | SCB_AIRCR_SYSRESETREQ_Msk;
  __DSB();
  for (;;) { __NOP(); }
}

/* Starts SysTick with an interrupt every `ticks` core clocks. Returns 1 when ticks is too large. */
__STATIC_INLINE uint32_t SysTick_Config(uint32_t ticks) {
  if ((ticks - 1UL) > SysTick_LOAD_RELOAD_Msk) return 1UL;
  SysTick->LOAD = ticks - 1UL;
  NVIC_SetPriority(SysTick_IRQn, (1UL << __NVIC_PRIO_BITS) - 1UL);
  SysTick->VAL = 0UL;
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
  return 0UL;
}

/* Core clock in Hz: 50 MHz, set by SystemInit before main (as in a Keil Tiva project); a project's own
 * system file may change it. */
extern uint32_t SystemCoreClock;
void SystemInit(void);
void SystemCoreClockUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* ZIA_CM4_H */
