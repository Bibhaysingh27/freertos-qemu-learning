#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* Hardware clock configuration */
#define configCPU_CLOCK_HZ        25000000UL
#define configSYSTICK_CLOCK_HZ     1000000UL
#define configTICK_RATE_HZ         100

#define configUSE_IDLE_HOOK    0
#define configUSE_TICK_HOOK    0
#define INCLUDE_vTaskDelay    1

/* Interrupt priority configuration */
#define configMAX_SYSCALL_INTERRUPT_PRIORITY  0x50

#define INCLUDE_uxTaskPriorityGet 1

/* Runtime validation */
#define configCHECK_HANDLER_INSTALLATION       1
#define configCHECK_FOR_STACK_OVERFLOW         2

/* Scheduler configuration */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0
#define configUSE_MUTEXES 1

#define configMAX_PRIORITIES                    5
#define configMINIMAL_STACK_SIZE                128
#define configMAX_TASK_NAME_LEN                 16

#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_TICKLESS_IDLE                  0

/* Memory allocation configuration */

#define configSUPPORT_STATIC_ALLOCATION       0
#define configSUPPORT_DYNAMIC_ALLOCATION      1

#define configTOTAL_HEAP_SIZE                 (20 * 1024)
#define configAPPLICATION_ALLOCATED_HEAP      0

#define configUSE_COUNTING_SEMAPHORES 1
#define INCLUDE_vTaskSuspend 1


/* Debugging configuration */
#define configASSERT(x)                 \
    do                                  \
    {                                   \
        if ((x) == 0)                   \
        {                               \
            __asm volatile ("cpsid i"); \
            for (;;)                    \
            {                           \
            }                           \
        }                               \
    } while (0)

#endif