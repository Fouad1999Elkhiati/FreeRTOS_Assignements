#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "runtime_stats_timer.h"

/* --- Base matérielle --- */
#define configCPU_CLOCK_HZ                    ( 72000000UL )   /* HSI 8 MHz */
#define configTICK_RATE_HZ                    ( 1000 )        /* tick = 1 ms */

/* --- Ordonnanceur --- */
#define configUSE_PREEMPTION                  1
#define configUSE_TIME_SLICING                1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configMAX_PRIORITIES                  ( 5 )
#define configMINIMAL_STACK_SIZE              ( 128 )
#define configMAX_TASK_NAME_LEN               ( 12 )
#define configUSE_16_BIT_TICKS                0
#define configIDLE_SHOULD_YIELD               1

/* --- Mémoire --- */
#define configSUPPORT_STATIC_ALLOCATION       1
#define configSUPPORT_DYNAMIC_ALLOCATION      1
#define configTOTAL_HEAP_SIZE                 ( 768 )   /* only vTaskList() and vTaskGetRunTimeStats() use it */

/* --- Hooks (désactivés) --- */
#define configUSE_IDLE_HOOK                   0
#define configUSE_TICK_HOOK                   0
#define configCHECK_FOR_STACK_OVERFLOW        2
//#define configUSE_MALLOC_FAILED_HOOK          0

/* --- Fonctionnalités optionnelles --- */
#define configUSE_MUTEXES                     0
#define configUSE_RECURSIVE_MUTEXES           0
#define configUSE_COUNTING_SEMAPHORES         0
#define configUSE_TIMERS                      0
#define configQUEUE_REGISTRY_SIZE             0

/* --- assert (boucle bloquante en cas d'erreur) --- */
#define configASSERT(x) \
    do { \
        if ((x) == 0) { \
            taskDISABLE_INTERRUPTS(); \
            for (;;) {} \
        } \
    } while (0)

/* --- API à inclure --- */
#define INCLUDE_vTaskDelay                    1
#define INCLUDE_vTaskDelayUntil               1
#define INCLUDE_vTaskPrioritySet              1
#define INCLUDE_uxTaskPriorityGet             1
#define INCLUDE_vTaskDelete                   1
#define INCLUDE_vTaskSuspend                  1

/* --- Cortex-M3 : priorités d'interruption --- */
#define configPRIO_BITS                       4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY       15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  5
#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/* --- Mappage des handlers CMSIS <-> FreeRTOS (port ARM_CM3) --- */
#define vPortSVCHandler       SVC_Handler
#define xPortPendSVHandler    PendSV_Handler
#define xPortSysTickHandler   SysTick_Handler

/* Runtime statistics */
#define configUSE_TRACE_FACILITY             1
#define configGENERATE_RUN_TIME_STATS        1
#define configUSE_STATS_FORMATTING_FUNCTIONS 1
#define configSTATS_BUFFER_MAX_LENGTH        512

/* Task name API */
#define INCLUDE_pcTaskGetName                1

/* Hardware timer used for runtime statistics */
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS() \
    vConfigureRunTimeStatsTimer()

#define portGET_RUN_TIME_COUNTER_VALUE() \
    ulGetRunTimeStatsCounter()

void vTaskTraceSwitchedIn(void);

#define traceTASK_SWITCHED_IN() \
    vTaskTraceSwitchedIn()

#endif /* FREERTOS_CONFIG_H */
