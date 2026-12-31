#include <stdio.h>
#include <string.h>

#include "logger.h"
#include "task.h"
#include "queue.h"

#define LOGGER_STACK_SIZE 256

typedef struct
{
    char text[LOG_MSG_SIZE];
} LogMessage_t;

static StaticQueue_t logQueueControl;
static uint8_t       logQueueStorage[LOG_QUEUE_LENGTH * sizeof(LogMessage_t)];
static QueueHandle_t logQueue = NULL;
static volatile uint32_t logLost = 0;

static StaticTask_t loggerTCB;
static StackType_t  loggerStack[LOGGER_STACK_SIZE];

/* The only task that prints: no lock is needed around printf. */
static void vLoggerTask(void *pvParameters)
{
    LogMessage_t msg;

    (void)pvParameters;

    for (;;)
    {
        if (xQueueReceive(logQueue, &msg, portMAX_DELAY) == pdTRUE)
        {
            printf("%s\n", msg.text);
        }
    }
}

void Logger_Init(UBaseType_t priority)
{
    logQueue = xQueueCreateStatic(LOG_QUEUE_LENGTH, sizeof(LogMessage_t),
                                  logQueueStorage, &logQueueControl);

    (void)xTaskCreateStatic(vLoggerTask, "Logger", LOGGER_STACK_SIZE, NULL,
                            priority, loggerStack, &loggerTCB);
}

BaseType_t Logger_Write(const char *text, TickType_t ticksToWait)
{
    LogMessage_t msg;

    strncpy(msg.text, text, sizeof(msg.text) - 1U);
    msg.text[sizeof(msg.text) - 1U] = '\0';

    if (xQueueSend(logQueue, &msg, ticksToWait) != pdTRUE)
    {
        taskENTER_CRITICAL();
        logLost++;
        taskEXIT_CRITICAL();
        return pdFALSE;
    }
    return pdTRUE;
}

uint32_t Logger_GetLost(void)
{
    return logLost;
}
