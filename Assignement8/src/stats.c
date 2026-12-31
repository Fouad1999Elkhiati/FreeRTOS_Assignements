#include <stdio.h>
#include <string.h>

#include "stats.h"
#include "task.h"
#include "trace.h"
#include "logger.h"

#define STATS_STACK_SIZE   512
#define STATS_PERIOD_MS    5000
#define RUNTIME_TIMER_HZ   1250000UL
#define COUNTS_PER_TICK    (RUNTIME_TIMER_HZ / configTICK_RATE_HZ)
#define COUNTS_TO_US(c)    ((uint32_t)(((uint64_t)(c) * 1000000UL) / RUNTIME_TIMER_HZ))

#define LINE_60  "============================================================"
#define DASH_60  "------------------------------------------------------------"
#define LINE_40  "========================================"

static StaticTask_t statsTaskTCB;
static StackType_t  statsTaskStack[STATS_STACK_SIZE];
static char         statsTextBuffer[configSTATS_BUFFER_MAX_LENGTH];

/* Stats has a low priority, so it can wait for space in the queue. */
static void prvPrint(const char *line)
{
    (void)Logger_Write(line, portMAX_DELAY);
}

/* Send a multi-line text one line at a time. */
static void prvPrintLines(char *text)
{
    char *line = text;
    char *end;

    while ((end = strchr(line, '\n')) != NULL)
    {
        *end = '\0';
        if ((end > line) && (end[-1] == '\r'))
        {
            end[-1] = '\0';
        }
        prvPrint(line);
        line = end + 1;
    }
}

static void prvPrintTitle(const char *title)
{
    prvPrint("");
    prvPrint(LINE_40);
    prvPrint(title);
    prvPrint(LINE_40);
}

static void prvPrintTimeline(const TraceBank_t *bank)
{
    char     line[LOG_MSG_SIZE];
    uint32_t i;

    prvPrint("");
    prvPrint(LINE_60);
    prvPrint("                  TASK EXECUTION TIMELINE");
    prvPrint(LINE_60);
    prvPrint("No.   Task         Start (ticks)   Duration (us)");
    prvPrint(DASH_60);

    for (i = 0; i < bank->count; i++)
    {
        snprintf(line, sizeof(line), "%-5lu %-12s %-15lu %-15lu",
                 (unsigned long)i,
                 bank->events[i].taskName,
                 (unsigned long)(bank->events[i].startTime / COUNTS_PER_TICK),
                 (unsigned long)COUNTS_TO_US(bank->events[i].duration));
        prvPrint(line);
    }

    prvPrint(DASH_60);

    snprintf(line, sizeof(line), "Recorded events : %lu", (unsigned long)bank->count);
    prvPrint(line);
    snprintf(line, sizeof(line), "Lost events     : %lu", (unsigned long)bank->lost);
    prvPrint(line);
    snprintf(line, sizeof(line), "Lost messages   : %lu", (unsigned long)Logger_GetLost());
    prvPrint(line);

    prvPrint(LINE_60);
    snprintf(line, sizeof(line), "Start in ticks (1 tick = %lu ms), duration in us.",
             (unsigned long)(1000UL / configTICK_RATE_HZ));
    prvPrint(line);
}

static void vStatsTask(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    (void)pvParameters;

    for (;;)
    {
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(STATS_PERIOD_MS));

        prvPrintTimeline(Trace_SwapBanks());

        prvPrintTitle("               TASK LIST");
        vTaskList(statsTextBuffer);
        prvPrintLines(statsTextBuffer);

        prvPrintTitle("           RUNTIME STATISTICS");
        vTaskGetRunTimeStats(statsTextBuffer);
        prvPrintLines(statsTextBuffer);
        prvPrint(LINE_40);
    }
}

void Stats_Init(UBaseType_t priority)
{
    (void)xTaskCreateStatic(vStatsTask, "Stats", STATS_STACK_SIZE, NULL,
                            priority, statsTaskStack, &statsTaskTCB);
}
