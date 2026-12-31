#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"
#include "app_tasks.h"
#include "logger.h"
#include "stats.h"

#define STATS_PRIORITY   1   /* just above idle */
#define LOGGER_PRIORITY  1   /* same as Stats: fewer context switches */

static char stdoutBuffer[128];

static StaticTask_t idleTaskTCB;
static StackType_t  idleTaskStack[configMINIMAL_STACK_SIZE];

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


int main(void)
{
    setvbuf(stdout, stdoutBuffer, _IOLBF, sizeof(stdoutBuffer));

    Logger_Init(LOGGER_PRIORITY);
    Stats_Init(STATS_PRIORITY);
    AppTasks_Init();

    /* Before the scheduler starts, main() can print directly. */
    printf("All tasks created successfully.\n");

    vTaskStartScheduler();

    for (;;)
    {
    }
}
