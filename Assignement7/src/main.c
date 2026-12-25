/*
 * Assignement 7: use vPortGetHeapStats() to detect memory leaks
 * when tasks are created and deleted.
 *
 * Each cycle runs the same test twice:
 *   - with a DYNAMIC worker (xTaskCreate):       TCB + stack come from the heap
 *   - with a STATIC worker  (xTaskCreateStatic): TCB + stack are our own arrays
 *
 * Both workers allocate a buffer with pvPortMalloc() and may "forget"
 * to free it, so a leak can be shown in both cases.
 *
 * Besides the heap, the test also monitors stack use:
 *   - reported by each worker just before it deletes itself
 *   - for the static worker, by scanning its stack array after deletion
 *
 * FreeRTOSConfig.h needs:
 *   configSUPPORT_STATIC_ALLOCATION      1
 *   configSUPPORT_DYNAMIC_ALLOCATION     1
 *   configTOTAL_HEAP_SIZE                ( 4 * 1024 )
 *   configCHECK_FOR_STACK_OVERFLOW       2   (fills stacks with 0xA5)
 *   INCLUDE_vTaskDelete                  1
 *   INCLUDE_uxTaskGetStackHighWaterMark  1
 *   INCLUDE_eTaskGetState                1
 */

#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

static char stdoutBuffer[128];

/* -------------------------------------------------
 * Memory leak test settings
 * ------------------------------------------------- */

#define LEAK_TEST_ALLOC_SIZE    64      /* bytes each worker allocates               */
#define LEAK_TEST_FREE_IT       1       /* 1 = worker frees its buffer, 0 = leak     */

#define WORKER_STACK_WORDS      128
#define LEAK_TEST_STACK_WORDS   256

/* -------------------------------------------------
 * Static memory for the static worker
 * (reused at every cycle, only once the previous
 *  worker has been fully cleaned up by the idle task)
 * ------------------------------------------------- */

static StaticTask_t workerTCB;
static StackType_t  workerStack[WORKER_STACK_WORDS];

/* -------------------------------------------------
 * Static memory for the idle task
 * ------------------------------------------------- */

static StaticTask_t idleTaskTCB;
static StackType_t  idleTaskStack[configMINIMAL_STACK_SIZE];

/* -------------------------------------------------
 * Stack monitoring
 * ------------------------------------------------- */

/* FreeRTOS fills every new stack with 0xA5 bytes. Words still equal
 * to this pattern were never written by the task. */
#define STACK_FILL_WORD     ((StackType_t)0xA5A5A5A5UL)

/* Filled by the worker just before it deletes itself (both kinds). */
static volatile UBaseType_t uxWorkerMinFreeStackWords = 0;


/* =================================================
 * WORKER (same code for the dynamic and static test)
 *
 * Allocates a buffer, works a little, frees it (or not),
 * then deletes itself.
 * ================================================= */

static void vWorkerTask(void *pvParameters)
{
    void *buffer;

    (void)pvParameters;

    buffer = pvPortMalloc(LEAK_TEST_ALLOC_SIZE);    /* memory owned by the task */

    vTaskDelay(pdMS_TO_TICKS(10));                  /* "work" */

#if LEAK_TEST_FREE_IT
    vPortFree(buffer);                              /* clean up before deleting */
#else
    (void)buffer;                                   /* forgotten: leak */
#endif

    /* Last chance to measure: a dynamic task's stack is freed after deletion. */
    uxWorkerMinFreeStackWords = uxTaskGetStackHighWaterMark(NULL);

    vTaskDelete(NULL);  /* removed from the scheduler; the idle task finishes the cleanup */
}


/* =================================================
 * HEAP SNAPSHOT
 * ================================================= */

static void vPrintHeap(const char *label)
{
    HeapStats_t s;

    vPortGetHeapStats(&s);

    printf("%-15s free=%5u  allocs=%3u  frees=%3u  blocks in use=%u  tasks=%lu\n",
           label,
           (unsigned)s.xAvailableHeapSpaceInBytes,
           (unsigned)s.xNumberOfSuccessfulAllocations,
           (unsigned)s.xNumberOfSuccessfulFrees,
           (unsigned)(s.xNumberOfSuccessfulAllocations - s.xNumberOfSuccessfulFrees),
           (unsigned long)uxTaskGetNumberOfTasks());
}


/* =================================================
 * STATIC MEMORY OF A STATIC TASK: TCB + stack array
 *
 * Can be called at any time, even after the task is
 * deleted, because the arrays are ours and stay in RAM.
 * Only call it with the handle of a STATIC task.
 * ================================================= */

static void vPrintStaticMemory(const char *label,
                               const StackType_t *stack,
                               uint32_t stackWords,
                               TaskHandle_t handle)
{
    uint32_t unusedWords = 0;
    uint32_t stackBytes  = stackWords * sizeof(StackType_t);

    /* Cortex-M stacks grow downwards: the never-touched part is at the
     * start of the array. Count the words still holding the fill pattern. */
    while ((unusedWords < stackWords) && (stack[unusedWords] == STACK_FILL_WORD))
    {
        unusedWords++;
    }

    printf("%-15s TCB=%u B  stack=%lu B @%p  used=%lu B  never used=%lu B (%lu%%)  state=%s\n",
           label,
           (unsigned)sizeof(StaticTask_t),
           (unsigned long)stackBytes,
           (const void *)stack,
           (unsigned long)((stackWords - unusedWords) * sizeof(StackType_t)),
           (unsigned long)(unusedWords * sizeof(StackType_t)),
           (unsigned long)((unusedWords * 100UL) / stackWords),
           (eTaskGetState(handle) == eDeleted) ? "Deleted" : "Alive");
}


/* =================================================
 * STACK USE REPORTED BY THE WORKER ITSELF
 *
 * The only way for a dynamic task: its stack is
 * freed after deletion.
 * ================================================= */

static void vPrintWorkerStackUse(const char *label, uint32_t stackWords)
{
    uint32_t freeBytes = (uint32_t)uxWorkerMinFreeStackWords * sizeof(StackType_t);
    uint32_t sizeBytes = stackWords * sizeof(StackType_t);

    printf("%-15s stack=%lu B  max used=%lu B  min free=%lu B\n",
           label,
           (unsigned long)sizeBytes,
           (unsigned long)(sizeBytes - freeBytes),
           (unsigned long)freeBytes);
}


/* =================================================
 * ONE TEST: create a worker, let it run and delete
 * itself, then compare the heap before and after.
 * ================================================= */

static void vRunTest(BaseType_t xStatic)
{
    size_t before, afterCreate, afterDelete;
    UBaseType_t tasksBefore;
    TaskHandle_t worker;

    printf("\n--- %s worker ---\n", xStatic ? "STATIC" : "DYNAMIC");

    /* 1. Before creation */
    tasksBefore = uxTaskGetNumberOfTasks();
    before = xPortGetFreeHeapSize();
    vPrintHeap("Before create:");

    /* 2. Create the worker (priority 1: it runs when this task blocks) */
    if (xStatic)
    {
        /* Returns NULL only if a buffer pointer is NULL */
        worker = xTaskCreateStatic(vWorkerTask, "WorkerS",
                                   WORKER_STACK_WORDS, NULL, 1,
                                   workerStack, &workerTCB);
    }
    else
    {
        if (xTaskCreate(vWorkerTask, "WorkerD",
                        WORKER_STACK_WORDS, NULL, 1, &worker) != pdPASS)
        {
            worker = NULL;      /* not enough heap for TCB + stack */
        }
    }

    if (worker == NULL)
    {
        printf("Task creation failed (heap too small?)\n");
        vTaskDelay(portMAX_DELAY);
    }

    afterCreate = xPortGetFreeHeapSize();
    vPrintHeap("After create:");

    /* 3. Wait until the worker has deleted itself AND the idle task has
     *    cleaned it up: only then does the task count go back down.
     *    For the static worker this also makes it safe to reuse
     *    workerTCB / workerStack in the next cycle. */
    do
    {
        vTaskDelay(pdMS_TO_TICKS(10));
    } while (uxTaskGetNumberOfTasks() != tasksBefore);

    afterDelete = xPortGetFreeHeapSize();
    vPrintHeap("After delete:");

    /* Stack monitoring */
    vPrintWorkerStackUse("Stack use:", WORKER_STACK_WORDS);

    if (xStatic)
    {
        /* Static arrays still exist: inspect them after the deletion.
         * (Never do this with a dynamic task: its TCB is freed.) */
        vPrintStaticMemory("Static memory:", workerStack, WORKER_STACK_WORDS, worker);
    }

    /* 4. Verdict */
    printf("Task cost   : %u bytes from the heap (%s)\n",
           (unsigned)(before - afterCreate),
           xStatic ? "0 expected: TCB + stack are static arrays"
                   : "TCB + stack");
    printf("Not returned: %d bytes  -> %s\n",
           (int)(before - afterDelete),
           (before == afterDelete) ? "OK, no leak" : "LEAK");
}


/* =================================================
 * LEAK TEST TASK
 * ================================================= */

static void vLeakTestTask(void *pvParameters)
{
    uint32_t cycle;

    (void)pvParameters;

    for (cycle = 1; ; cycle++)
    {
        printf("\n================ Cycle %lu ================\n",
               (unsigned long)cycle);

        vRunTest(pdFALSE);      /* dynamic worker */
        vRunTest(pdTRUE);       /* static worker  */

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}


/* =================================================
 * HOOKS
 * ================================================= */

void vApplicationTickHook(void)
{
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;);
}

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

    if (xTaskCreate(vLeakTestTask, "LeakTest", LEAK_TEST_STACK_WORDS,
                    NULL, 2, NULL) != pdPASS)
    {
        printf("ERROR: could not create LeakTest (heap too small)\n");
    }
    else
    {
        vTaskStartScheduler();
    }

    for (;;)
    {
    }

    return 0;
}
