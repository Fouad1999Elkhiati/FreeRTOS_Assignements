#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

void vTask1( void * pvParameters )
{
    (void)pvParameters;

    for( ;; )
    {
        /* Print out the name of the current task task. */
        char outbuf[128];
        setvbuf(stdout, outbuf, _IOLBF, sizeof outbuf);   /* send output one full line at a time */
        printf("Task 1 is running\n");

        /* Delay for a period. */
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void vTask2( void * pvParameters )
{
    (void)pvParameters;

    /* As per most tasks, this task is implemented in an infinite loop. */
    for( ;; )
    {
        /* Print out the name of this task. */
        char outbuf[128];
        setvbuf(stdout, outbuf, _IOLBF, sizeof outbuf);   /* send output one full line at a time */
        printf("Task 2 is running\n");

        /* Delay for a period. */
        vTaskDelay(pdMS_TO_TICKS(2000));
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

int main( void )
{
    char outbuf[128];

    /* Configure stdout before the first printf(). */
    setvbuf(stdout, outbuf, _IOLBF, sizeof(outbuf));
    
    BaseType_t task1_result;
    BaseType_t task2_result;

    /*
     * Variables declared here may no longer exist after starting the FreeRTOS
     * scheduler. Do not attempt to access variables declared on the stack used
     * by main() from tasks.
     */

    /*
     * Create one of the two tasks. Note that a real application should check
     * the return value of the xTaskCreate() call to ensure the task was
     * created successfully.
     */
    task1_result = 
	    xTaskCreate( vTask1,  /* Pointer to the function that implements the task.*/
                 "Task 1",/* Text name for the task. */
                 256,    /* Stack depth in words. */
                 NULL,    /* This example does not use the task parameter. */
                 1,       /* This task will run at priority 1. */
                 NULL );  /* This example does not use the task handle. */

    /* Create the other task in exactly the same way and at the same priority.*/
    task2_result =
	    xTaskCreate( vTask2, 
			    "Task 2", 
			    256, 
			    NULL, 
			    1, 
			    NULL );
    
    if (task1_result != pdPASS || task2_result != pdPASS)
    {
        for (;;)
        {
        }
    }

    /* Start the scheduler so the tasks start executing. */
    vTaskStartScheduler();

    /*
     * If all is well main() will not reach here because the scheduler will now
     * be running the created tasks. If main() does reach here then there was
     * not enough heap memory to create either the idle or timer tasks
     * (described later in this book). Chapter 3 provides more information on
     * heap memory management.
     */
    for( ;; );

    return 0;
}
