#ifndef LOGGER_H
#define LOGGER_H

#include "FreeRTOS.h"

#define LOG_MSG_SIZE      64   /* 1 length byte + 62 characters + newline */
#define LOG_QUEUE_LENGTH  8

void       Logger_Init(UBaseType_t priority);

/* Copy one line to the log queue. ticksToWait = 0: never blocks the caller. */
BaseType_t Logger_Write(const char *text, TickType_t ticksToWait);
uint32_t   Logger_GetLost(void);

#endif
