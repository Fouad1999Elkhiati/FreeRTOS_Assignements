#include <stdio.h>
#include <errno.h>
#include <stddef.h>
#include "FreeRTOS.h"
#include "task.h"

/* Small heap for newlib (printf/malloc), so the linker script needs no 'end' symbol */
void *_sbrk(ptrdiff_t incr)
{
    static char heap[2048];
    static char *brk = heap;

    if (brk + incr > heap + sizeof heap) {
        errno = ENOMEM;
        return (void *)-1;
    }
    char *prev = brk;
    brk += incr;
    return prev;
}

/* Empty on purpose: Renode watches this function and prints buf */
void __attribute__((noinline, used)) renode_print(const char *buf, int len)
{
    __asm__ volatile ("" ::: "memory");
    (void)buf;
    (void)len;
}

/* printf ends up here */
int _write(int fd, char *buf, int len)
{
    (void)fd;
    renode_print(buf, len);
    return len;
}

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
