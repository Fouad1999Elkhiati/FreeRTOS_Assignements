#ifndef TRACE_H
#define TRACE_H

#include <stdint.h>

#define TRACE_BANK_SIZE  192

typedef struct
{
    uint32_t    startTime;   /* the interval ends when the next one starts */
    const char *taskName;
} TaskTraceEvent;

typedef struct
{
    TaskTraceEvent events[TRACE_BANK_SIZE];
    uint32_t       endTime;  /* end of the last recorded interval */
    uint32_t       count;
    uint32_t       lost;
} TraceBank_t;

/* Give the hook the other bank and return the one just filled.
 * It stays valid until the next call. */
const TraceBank_t *Trace_SwapBanks(void);

#endif
