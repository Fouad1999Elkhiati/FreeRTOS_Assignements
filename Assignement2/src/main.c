#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

static int startValue = 25;
TaskHandle_t myTaskHandle = NULL;

void myTask1(void *p)
{
    int count = *(int *)p;

    static char outbuf[128];
    setvbuf(stdout, outbuf, _IOLBF, sizeof outbuf);   /* send output one full line at a time */

    while (1) {
        printf("Hello, world! : %d\n", count++);
        vTaskDelay(pdMS_TO_TICKS(1000));

        if (count == 30)
            vTaskDelete(NULL);          /* deletes this task */
    }
}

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

int main(void)
{
    xTaskCreate(myTask1, "Task1", 512, &startValue, 1, &myTaskHandle);
    vTaskStartScheduler();

    while (1) {
    }
    return 0;
}
