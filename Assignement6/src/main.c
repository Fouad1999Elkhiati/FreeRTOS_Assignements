#include <stdio.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

/* -------------------------------------------------
 * Task configuration
 * ------------------------------------------------- */

#define TASK1_STACK_SIZE       256
#define TASK2_STACK_SIZE       256
#define STATS_STACK_SIZE       512

#define TASK_LIST_BUFFER_SIZE  512
#define RUNTIME_BUFFER_SIZE    512

#define TRACE_BUFFER_SIZE      256
#define TRACE_DURATION_MS      5000

/* -------------------------------------------------
 * Time conversion
 *
 * RUNTIME_TIMER_HZ must match the TIM2 count rate set
 * in runtime_stats_timer.c (measured: ~1250 counts/ms).
 * ------------------------------------------------- */

#define RUNTIME_TIMER_HZ       1250000UL
#define COUNTS_PER_TICK        (RUNTIME_TIMER_HZ / configTICK_RATE_HZ)
#define COUNTS_TO_US(c)        ((uint32_t)(((uint64_t)(c) * 1000000UL) / RUNTIME_TIMER_HZ))

/* -------------------------------------------------
 * Task 1 - Static allocation
 * ------------------------------------------------- */

static StaticTask_t task1TCB;
static StackType_t task1Stack[TASK1_STACK_SIZE];
static TaskHandle_t task1Handle = NULL;

/* -------------------------------------------------
 * Task 2 - Static allocation
 * ------------------------------------------------- */

static StaticTask_t task2TCB;
static StackType_t task2Stack[TASK2_STACK_SIZE];
static TaskHandle_t task2Handle = NULL;

/* -------------------------------------------------
 * Stats task - Static allocation
 * ------------------------------------------------- */

static StaticTask_t statsTaskTCB;
static StackType_t statsTaskStack[STATS_STACK_SIZE];
static TaskHandle_t statsTaskHandle = NULL;

/* -------------------------------------------------
 * Idle task - Static allocation
 * ------------------------------------------------- */

static StaticTask_t idleTaskTCB;
static StackType_t idleTaskStack[configMINIMAL_STACK_SIZE];

/* -------------------------------------------------
 * Standard output
 * ------------------------------------------------- */

static char stdoutBuffer[128];

/* -------------------------------------------------
 * Task execution trace
 * ------------------------------------------------- */

typedef struct
{
    uint32_t startTime;
    uint32_t duration;
    const char *taskName;

} TaskTraceEvent;

static TaskTraceEvent traceBuffer[TRACE_BUFFER_SIZE];

static volatile uint32_t traceIndex = 0;
static volatile uint32_t traceOverflow = 0;

static volatile BaseType_t traceEnabled = pdFALSE;
static volatile BaseType_t traceHasCurrentTask = pdFALSE;

static uint32_t currentTaskStartTime;
static const char *currentTaskName = NULL;


/* =================================================
 * TRACE HOOK
 *
 * Called every time the scheduler switches to a task.
 *
 * IMPORTANT:
 * This function executes in the context-switch path.
 * It uses the hardware runtime counter instead of
 * task-context tick APIs.
 * ================================================= */

void vTaskTraceSwitchedIn(void)
{
    uint32_t now;
    uint32_t index;

    if (traceEnabled != pdTRUE)
    {
        return;
    }

    /* Read hardware runtime counter. */

    now = (uint32_t)portGET_RUN_TIME_COUNTER_VALUE();

    /* Close the previous task's execution interval. */

    if (traceHasCurrentTask == pdTRUE)
    {
        index = traceIndex;

        if (index < TRACE_BUFFER_SIZE)
        {
            traceBuffer[index].startTime = currentTaskStartTime;

            traceBuffer[index].duration =
                now - currentTaskStartTime;

            traceBuffer[index].taskName = currentTaskName;

            traceIndex = index + 1;
        }
        else
        {
            traceOverflow++;
        }
    }

    /* Start recording the newly scheduled task. */

    currentTaskStartTime = now;

    currentTaskName = pcTaskGetName(NULL);

    traceHasCurrentTask = pdTRUE;
}


/* =================================================
 * STOP RECORDING AND PRINT EXECUTION TIMELINE
 *
 * Called from the Stats task.
 * ================================================= */

static void vPrintExecutionTimeline(void)
{
    uint32_t now;
    uint32_t count;
    uint32_t overflow;
    uint32_t i;

    /* Stop recording atomically. */

    taskENTER_CRITICAL();

    traceEnabled = pdFALSE;

    now = (uint32_t)portGET_RUN_TIME_COUNTER_VALUE();

    /* Close the final execution interval. */

    if (traceHasCurrentTask == pdTRUE)
    {
        if (traceIndex < TRACE_BUFFER_SIZE)
        {
            traceBuffer[traceIndex].startTime =
                currentTaskStartTime;

            traceBuffer[traceIndex].duration =
                now - currentTaskStartTime;

            traceBuffer[traceIndex].taskName =
                currentTaskName;

            traceIndex++;
        }
        else
        {
            traceOverflow++;
        }

        traceHasCurrentTask = pdFALSE;
    }

    count = traceIndex;
    overflow = traceOverflow;

    taskEXIT_CRITICAL();

    /* Print the recorded timeline. */

    printf("\n");
    printf("============================================================\n");
    printf("                  TASK EXECUTION TIMELINE\n");
    printf("============================================================\n");

    printf("%-5s %-12s %-15s %-15s\n",
           "No.",
           "Task",
           "Start (ticks)",
           "Duration (us)");

    printf("------------------------------------------------------------\n");

    for (i = 0; i < count; i++)
    {
        printf("%-5lu %-12s %-15lu %-15lu\n",
               (unsigned long)i,
               traceBuffer[i].taskName,
               (unsigned long)(traceBuffer[i].startTime / COUNTS_PER_TICK),
               (unsigned long)COUNTS_TO_US(traceBuffer[i].duration));
    }

    printf("------------------------------------------------------------\n");

    printf("Recorded events : %lu\n", (unsigned long)count);
    printf("Lost events     : %lu\n", (unsigned long)overflow);

    printf("============================================================\n");
    printf("Start in ticks (1 tick = %lu ms), duration in microseconds.\n",
           (unsigned long)(1000UL / configTICK_RATE_HZ));
}


/* =================================================
 * TASK 1
 * ================================================= */

void vTask1(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    (void)pvParameters;

    for (;;)
    {
        printf("Task 1 is running\n");

        /* Fixed period: counted from the planned wake-up, so no drift. */
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));
    }
}


/* =================================================
 * TASK 2
 * ================================================= */

void vTask2(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    (void)pvParameters;

    for (;;)
    {
        printf("Task 2 is running\n");

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(500));
    }
}


/* =================================================
 * STATS TASK
 * ================================================= */

void vStatsTask(void *pvParameters)
{
    static char taskListBuffer[TASK_LIST_BUFFER_SIZE];
    static char runtimeStatsBuffer[RUNTIME_BUFFER_SIZE];

    /* Reference time for the fixed period: set ONCE, before the loop. */
    TickType_t xLastWakeTime = xTaskGetTickCount();

    (void)pvParameters;

    for (;;)
    {
        /* Wake up exactly every TRACE_DURATION_MS (no drift). */

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(TRACE_DURATION_MS));

        /* Stop recording and print this period's timeline. */

        vPrintExecutionTimeline();

        /* Display task states. */

        printf("\n");
        printf("========================================\n");
        printf("               TASK LIST\n");
        printf("========================================\n");

        vTaskList(taskListBuffer);

        printf("%s\n", taskListBuffer);

        /* Display cumulative runtime statistics. */

        printf("\n");
        printf("========================================\n");
        printf("           RUNTIME STATISTICS\n");
        printf("========================================\n");

        vTaskGetRunTimeStats(runtimeStatsBuffer);

        printf("%s\n", runtimeStatsBuffer);

        printf("========================================\n");

        /* Reset the trace buffer and start a new recording period. */

        taskENTER_CRITICAL();

        traceIndex = 0;
        traceOverflow = 0;
        traceHasCurrentTask = pdFALSE;
        traceEnabled = pdTRUE;

        taskEXIT_CRITICAL();
    }
}


/* =================================================
 * TICK HOOK
 * ================================================= */

void vApplicationTickHook(void)
{
}


/* =================================================
 * STACK OVERFLOW HOOK
 * ================================================= */

void vApplicationStackOverflowHook(
    TaskHandle_t xTask,
    char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();

    for (;;)
    {
    }
}


/* =================================================
 * IDLE TASK STATIC MEMORY
 * ================================================= */

void vApplicationGetIdleTaskMemory(
    StaticTask_t **ppxIdleTaskTCBBuffer,
    StackType_t **ppxIdleTaskStackBuffer,
    configSTACK_DEPTH_TYPE *pulIdleTaskStackSize)
{
    *ppxIdleTaskTCBBuffer = &idleTaskTCB;

    *ppxIdleTaskStackBuffer = idleTaskStack;

    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}


/* =================================================
 * MAIN
 * ================================================= */

int main(void)
{
    setvbuf(stdout, stdoutBuffer, _IOLBF, sizeof(stdoutBuffer));

    /* Create Task 1. */

    task1Handle = xTaskCreateStatic(
        vTask1,
        "Task1",
        TASK1_STACK_SIZE,
        NULL,
        1,
        task1Stack,
        &task1TCB
    );

    /* Create Task 2. */

    task2Handle = xTaskCreateStatic(
        vTask2,
        "Task2",
        TASK2_STACK_SIZE,
        NULL,
        2,
        task2Stack,
        &task2TCB
    );

    /* Create Stats task. */

    statsTaskHandle = xTaskCreateStatic(
        vStatsTask,
        "Stats",
        STATS_STACK_SIZE,
        NULL,
        3,              /* highest: its printing is never interrupted */
        statsTaskStack,
        &statsTaskTCB
    );

    /* Check task creation. */

    if ((task1Handle != NULL) &&
        (task2Handle != NULL) &&
        (statsTaskHandle != NULL))
    {
        printf("All tasks created successfully.\n");

        /* The runtime-stats timer is configured by
         * vTaskStartScheduler() (configGENERATE_RUN_TIME_STATS). */

        /* Enable tracing before starting the scheduler. */

        traceEnabled = pdTRUE;

        vTaskStartScheduler();
    }
    else
    {
        printf("ERROR: Task creation failed.\n");
    }

    for (;;)
    {
    }

    return 0;
}
