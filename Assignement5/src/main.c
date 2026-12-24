/*
 * Assignement5 dedicated to use Task query and statistics related APIs (for debugging)
 *
 *　　1. void vTaskList( char * pcWriteBuffer) creates a table listing all task information (task name, priority, historical minimum stack size). 
      Parameter: pcWriteBuffer: Storage area for the task status information table. It must be large and can be applied for dynamically.
 *
 *      Name: The name assigned to the task when it is created.
 *　　　State: The mission's robust state information, B is the blocking state, R is the ready state, S is the hanging state, D is the deleting state, and X is the running state.
 * 　 　Priority: Task priority.
 * 　 　Stack: The “high water mark” of the task stack, which is the minimum remaining size of the stack history.
 * 　 　Num: Task number. This number is unique and can be used to distinguish multiple tasks when they use the same task name.
 *    2. vTaskGetRunTimeStats() provides the total time each task obtains CPU usage rights. 
 *      The macros configGENERATE_RUN_TIME_STATS and configUSE_STATS_FORMATTING_FUNCTIONS must both be 1
 *　  　Several macro definitions also need to be implemented: portCONFIGURE_TIMER_FOR_RUN_TIME_STATS(). 
 *      This macro is used to initialize a peripheral to provide the time base required for time statistics functions, generally a timer/counter. 
 *      At this point, it's sufficient for the base to be 10~20 times higher than the FreeRTOS system clock. US grade.
 *　　  portGET_RUN_TIME_COUNTER_VALUE() or portALT_GET_RUN_TIME_COUNTER_VALUE(Time), just implement one of these two macros.
 *      These two macros are used to provide the time value of the current time base. It's quite troublesome; refer to the development manual.
 */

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

/* -------------------------------------------------
 * Static memory for Task 1
 * ------------------------------------------------- */

static StaticTask_t task1TCB;
static StackType_t task1Stack[TASK1_STACK_SIZE];

static TaskHandle_t task1Handle = NULL;

/* -------------------------------------------------
 * Static memory for Task 2
 * ------------------------------------------------- */

static StaticTask_t task2TCB;
static StackType_t task2Stack[TASK2_STACK_SIZE];

static TaskHandle_t task2Handle = NULL;

/* -------------------------------------------------
 * Dynamic memory for Statistics Task
 * ------------------------------------------------- */

static TaskHandle_t statsTaskHandle = NULL;

/* -------------------------------------------------
 * Static memory for Idle Task
 * ------------------------------------------------- */

static StaticTask_t idleTaskTCB;
static StackType_t idleTaskStack[configMINIMAL_STACK_SIZE];

/* -------------------------------------------------
 * Output buffer
 * ------------------------------------------------- */

static char stdoutBuffer[128];


/* =================================================
 * TASK 1 - Static allocation
 * ================================================= */

void vTask1(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        printf("Task 1 is running\n");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}


/* =================================================
 * TASK 2 - Static allocation
 * ================================================= */

void vTask2(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        printf("Task 2 is running\n");

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}


/* =================================================
 * TASK 3 - Statistics (Dynamic allocation)
 * ================================================= */

void vStatsTask(void *pvParameters)
{
    (void)pvParameters;

    static char taskListBuffer[TASK_LIST_BUFFER_SIZE];
    static char runtimeStatsBuffer[RUNTIME_BUFFER_SIZE];

    for (;;)
    {
        printf("\n");
        printf("========================================\n");
        printf("          TASK LIST\n");
        printf("========================================\n");

        vTaskList(taskListBuffer);

        printf("%s\n", taskListBuffer);

        printf("\n");
        printf("========================================\n");
        printf("       RUNTIME STATISTICS\n");
        printf("========================================\n");

        vTaskGetRunTimeStats(runtimeStatsBuffer);

        printf("%s\n", runtimeStatsBuffer);

        printf("========================================\n");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}


/* =================================================
 * Tick Hook
 * ================================================= */

void vApplicationTickHook(void)
{
}


/* =================================================
 * Stack Overflow Hook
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
 * Idle Task - Static allocation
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
    /* Configure line-buffered stdout */
    setvbuf(stdout, stdoutBuffer, _IOLBF, sizeof(stdoutBuffer));


    /* ---------------------------------------------
     * Create Task 1 - Static allocation
     * --------------------------------------------- */

    task1Handle = xTaskCreateStatic(
        vTask1,
        "Task1",
        TASK1_STACK_SIZE,
        NULL,
        1,
        task1Stack,
        &task1TCB
    );


    /* ---------------------------------------------
     * Create Task 2 - Static allocation
     * --------------------------------------------- */

    task2Handle = xTaskCreateStatic(
        vTask2,
        "Task2",
        TASK2_STACK_SIZE,
        NULL,
        2,
        task2Stack,
        &task2TCB
    );


    /* ---------------------------------------------
     * Create Statistics Task - Dynamic allocation
     * --------------------------------------------- */

    BaseType_t statsTaskCreated = xTaskCreate(
        vStatsTask,
        "Stats",
        STATS_STACK_SIZE,
        NULL,
        1,
        &statsTaskHandle
    );


    /* ---------------------------------------------
     * Check task creation
     * --------------------------------------------- */

    if ((task1Handle != NULL) &&
        (task2Handle != NULL) &&
        (statsTaskCreated == pdPASS))
    {
        printf("All tasks created successfully.\n");

        vTaskStartScheduler();
    }
    else
    {
        printf("ERROR: Task creation failed.\n");
    }


    /* Scheduler should never return */
    for (;;)
    {
    }

    return 0;
}

