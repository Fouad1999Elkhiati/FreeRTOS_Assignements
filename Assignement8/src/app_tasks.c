#include "FreeRTOS.h"
#include "task.h"
#include "app_tasks.h"
#include "logger.h"

#define APP_STACK_SIZE 128

typedef struct
{
    const char *name;
    const char *message;
    uint32_t    periodMs;
    UBaseType_t priority;
} AppTaskConfig_t;

/* To add a periodic task, add one line here. */
static const AppTaskConfig_t appTasks[] =
{
    /* name     message               period  priority */
    { "Task1", "Task 1 is running",   1000,   2 },
    { "Task2", "Task 2 is running",    500,   3 },
};

#define APP_TASK_COUNT (sizeof(appTasks) / sizeof(appTasks[0]))

static StaticTask_t appTCB[APP_TASK_COUNT];
static StackType_t  appStack[APP_TASK_COUNT][APP_STACK_SIZE];

static void vPeriodicTask(void *pvParameters)
{
    const AppTaskConfig_t *config = pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        /* 0 = never wait: a full queue must not delay this task. */
        (void)Logger_Write(config->message, 0);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(config->periodMs));
    }
}

void AppTasks_Init(void)
{
    uint32_t i;

    for (i = 0; i < APP_TASK_COUNT; i++)
    {
        (void)xTaskCreateStatic(vPeriodicTask, appTasks[i].name, APP_STACK_SIZE,
                                (void *)&appTasks[i], appTasks[i].priority,
                                appStack[i], &appTCB[i]);
    }
}
