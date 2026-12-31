#include "FreeRTOS.h"
#include "task.h"
#include "trace.h"

static TraceBank_t       traceBank[2];
static volatile uint32_t activeBank = 0;

static uint32_t    currentTaskStartTime;
static const char *currentTaskName = NULL;

/* Called by the kernel on every context switch. */
void vTaskTraceSwitchedIn(void)
{
    uint32_t     now  = (uint32_t)portGET_RUN_TIME_COUNTER_VALUE();
    TraceBank_t *bank = &traceBank[activeBank];

    if (currentTaskName != NULL)
    {
        if (bank->count < TRACE_BANK_SIZE)
        {
            TaskTraceEvent *event = &bank->events[bank->count];

            event->startTime = currentTaskStartTime;
            event->duration  = now - currentTaskStartTime;
            event->taskName  = currentTaskName;
            bank->count++;
        }
        else
        {
            bank->lost++;
        }
    }

    currentTaskStartTime = now;
    currentTaskName      = pcTaskGetName(NULL);
}

const TraceBank_t *Trace_SwapBanks(void)
{
    uint32_t full;

    taskENTER_CRITICAL();

    full       = activeBank;
    activeBank = full ^ 1U;
    traceBank[activeBank].count = 0;
    traceBank[activeBank].lost  = 0;

    taskEXIT_CRITICAL();

    return &traceBank[full];
}
