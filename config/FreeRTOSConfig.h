/* FreeRTOSConfig.h: the settings of the FreeRTOS kernel for the ZIA TM4C123G board. */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* Clock: ZIA Studio starts the chip at 50 MHz, as a Keil Tiva project does. Change this if you change the clock. */
#define configCPU_CLOCK_HZ                      50000000UL
#define configTICK_RATE_HZ                      1000        /* one tick = 1 ms, so pdMS_TO_TICKS(250) is 250 */

/* Scheduler */
#define configUSE_PREEMPTION                    1           /* a higher priority task that becomes ready runs at once */
#define configUSE_TIME_SLICING                  1           /* tasks of the same priority take turns each tick */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1           /* uses the CLZ instruction; at most 32 priorities */
#define configUSE_TICKLESS_IDLE                 0
#define configMAX_PRIORITIES                    8           /* 0 (idle) to 7 */
#define configIDLE_SHOULD_YIELD                 1
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS

/* Tasks */
#define configMINIMAL_STACK_SIZE                256         /* in words of 4 bytes: 1 KB (printf of a float needs about 600 bytes) */
#define configMAX_TASK_NAME_LEN                 16
#define configUSE_TASK_NOTIFICATIONS            1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES   1

/* Memory: 32 KB of RAM on the chip; the kernel's heap (heap_4) takes 16 KB of it */
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0
#define configTOTAL_HEAP_SIZE                   (16 * 1024)

/* Queues, semaphores, mutexes, software timers */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configQUEUE_REGISTRY_SIZE               8           /* queues and semaphores that may get a name (vQueueAddToRegistry) */
#define configUSE_QUEUE_SETS                    0
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH                10
#define configTIMER_TASK_STACK_DEPTH            256

/* Hooks and checks: ZIA Studio has a default for each hook; write your own function to replace it */
#define configUSE_IDLE_HOOK                     1           /* the default sleeps (WFI) until the next interrupt */
#define configUSE_TICK_HOOK                     0
#define configCHECK_FOR_STACK_OVERFLOW          2           /* the default stops the program and names the task */
#define configUSE_MALLOC_FAILED_HOOK            1
#define configUSE_TRACE_FACILITY                1           /* uxTaskGetSystemState, vTaskListTasks */
#define configUSE_STATS_FORMATTING_FUNCTIONS    1
#define configGENERATE_RUN_TIME_STATS           0
#define configCHECK_HANDLER_INSTALLATION        1

/* Interrupt priorities. The TM4C123 has 3 priority bits: 0 (highest) to 7 (lowest).
   An interrupt that calls a ...FromISR function must have priority 5, 6 or 7 (NVIC_SetPriority(irq, 5)). */
#define configPRIO_BITS                         3
#define configKERNEL_INTERRUPT_PRIORITY         (7 << (8 - configPRIO_BITS))   /* 0xE0: SysTick and PendSV */
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    (5 << (8 - configPRIO_BITS))   /* 0xA0 */

/* A failed check stops the program in zia_freertos_assert; the debugger shows the file and line. */
void zia_freertos_assert(const char *file, int line);
#define configASSERT(x)  do { if (!(x)) zia_freertos_assert(__FILE__, __LINE__); } while (0)

/* Functions the program may use */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_xSemaphoreGetMutexHolder        1
#define INCLUDE_xTimerPendFunctionCall          1

#endif
