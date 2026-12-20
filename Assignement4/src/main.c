/*
 * Assignement use of static allocation tasks by using heap_1.c
 * for deterministic memory allocations to avoid heap fragmentations
 *
 * */

#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

/* Task 1 memory */
static StaticTask_t task1TCB;
static StackType_t task1Stack[256];

/* Task 2 memory */
static StaticTask_t task2TCB;
static StackType_t task2Stack[256];

/* Idle task memory */
static StaticTask_t idleTaskTCB;
static StackType_t idleTaskStack[configMINIMAL_STACK_SIZE];

TaskHandle_t task1Handle;
TaskHandle_t task2Handle;

void vTask1(void *pvParameters)
{
    (void)pvParameters;

    while (1)
    {
	 /* Print out the name of the current task task. */
        char outbuf[128];
        setvbuf(stdout, outbuf, _IOLBF, sizeof outbuf);   /* send output one full line at a time */
        printf("Task 1 is running\n");

        /* Task 1 operations */
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void vTask2(void *pvParameters)
{
    (void)pvParameters;

    while (1)
    {
	 /* Print out the name of the current task task. */
        char outbuf[128];
        setvbuf(stdout, outbuf, _IOLBF, sizeof outbuf);   /* send output one full line at a time */
        printf("Task 2 is running\n");

        /* Task 2 operations */
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void vApplicationTickHook(void)
{
}

/* Stack overflow hook */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;);
}

/* Provide memory for the Idle Task */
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
    task1Handle = xTaskCreateStatic(
        vTask1,
        "Task1",
        256,
        NULL,
        1,
        task1Stack,
        &task1TCB
    );

    task2Handle = xTaskCreateStatic(
        vTask2,
        "Task2",
        256,
        NULL,
        2,
        task2Stack,
        &task2TCB
    );

    if ((task1Handle != NULL) && (task2Handle != NULL))
    {
        vTaskStartScheduler();
    }

    while (1)
    {
    }
    
    return 0;
}
