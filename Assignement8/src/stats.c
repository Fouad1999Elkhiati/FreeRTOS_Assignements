#include <string.h>

#include "stats.h"
#include "task.h"
#include "trace.h"
#include "logger.h"

#define STATS_STACK_SIZE   256
#define STATS_PERIOD_MS    5000
#define RUNTIME_TIMER_HZ   1250000UL
#define COUNTS_PER_TICK    (RUNTIME_TIMER_HZ / configTICK_RATE_HZ)
/* 1 count = 0.8 us, so us = counts - counts / 5 (rounded up): 32-bit only. */
#define COUNTS_TO_US(c)    ((c) - (((c) + 4UL) / 5UL))

#if (RUNTIME_TIMER_HZ != 1250000UL) || (configTICK_RATE_HZ != 1000)
#error "Update COUNTS_TO_US() and the printed tick duration"
#endif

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

/* Add text, then spaces up to the column width. Much faster than snprintf. */
static char *prvAddText(char *out, const char *text, uint32_t width)
{
    while (*text != '\0')
    {
        *out++ = *text++;
        if (width > 0U)
        {
            width--;
        }
    }
    while (width > 0U)
    {
        *out++ = ' ';
        width--;
    }
    *out = '\0';
    return out;
}

static char *prvAddNumber(char *out, uint32_t value, uint32_t width)
{
    char  digits[11];
    char *p = &digits[10];

    *p = '\0';
    do
    {
        *--p = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    return prvAddText(out, p, width);
}

static void prvPrintValue(const char *label, uint32_t value)
{
    char line[LOG_MSG_SIZE];

    (void)prvAddNumber(prvAddText(line, label, 0), value, 0);
    prvPrint(line);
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
        const TaskTraceEvent *event = &bank->events[i];
        uint32_t end = (i + 1U < bank->count) ? event[1].startTime : bank->endTime;
        char    *out = line;

        out = prvAddNumber(out, i, 6);
        out = prvAddText(out, event->taskName, 13);
        out = prvAddNumber(out, event->startTime / COUNTS_PER_TICK, 16);
        (void)prvAddNumber(out, COUNTS_TO_US(end - event->startTime), 0);
        prvPrint(line);
    }

    prvPrint(DASH_60);

    prvPrintValue("Recorded events : ", bank->count);
    prvPrintValue("Lost events     : ", bank->lost);
    prvPrintValue("Lost messages   : ", Logger_GetLost());

    prvPrint(LINE_60);
    prvPrint("Start in ticks (1 tick = 1 ms), duration in us.");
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
