#include "FreeRTOS.h"
#include "task.h"
#include "app_tasks.h"
#include "logger.h"

#define APP_STACK_SIZE 128

/* =================================================
 * TASKS: write each one as you like
 * ================================================= */

static void vTask1(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    (void)pvParameters;

    for (;;)
    {
        (void)Logger_Write("Task 1 is running", 0);

        /* Fixed period: counted from the planned wake-up, so no drift. */
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));
    }
}

static void vTask2(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    (void)pvParameters;

    for (;;)
    {
        (void)Logger_Write("Task 2 is running", 0);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(500));
    }
}

/* =================================================
 * TASK LIST: one line per task
 * ================================================= */

typedef struct
{
    TaskFunction_t function;
    const char    *name;
    UBaseType_t    priority;
} AppTask_t;

static const AppTask_t appTasks[] =
{
    /* function  name     priority */
    { vTask1,    "Task1", 2 },
    { vTask2,    "Task2", 3 },
};

#define APP_TASK_COUNT (sizeof(appTasks) / sizeof(appTasks[0]))

static StaticTask_t appTCB[APP_TASK_COUNT];
static StackType_t  appStack[APP_TASK_COUNT][APP_STACK_SIZE];

void AppTasks_Init(void)
{
    uint32_t i;

    for (i = 0; i < APP_TASK_COUNT; i++)
    {
        (void)xTaskCreateStatic(appTasks[i].function, appTasks[i].name,
                                APP_STACK_SIZE, NULL, appTasks[i].priority,
                                appStack[i], &appTCB[i]);
    }
}
