/* Assignement1 Interrupts, timers and peripherals (FreeRTOS / STM32F103)
 *
 * - Configure SysTick to generate a 1 ms interrupt.
 * - Implement a millisecond counter.
 * - Create delay_ms() using the counter.
 * - Compare a busy-wait delay with interrupt-based timing.
 * - Understand interrupt service routines and volatile variables.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "timer.h"


/* ------------------------------------------------------------------ */
/* Shared variables                                                    */
/* ------------------------------------------------------------------ */

/* Incremented automatically by FreeRTOS every 1 ms */
volatile uint32_t milliseconds = 0;

/* Incremented by TestTask every second */
volatile uint32_t test_counter = 0;

/* Incremented inside the EXTI0 ISR (volatile: changed by an interrupt) */
volatile uint32_t gpio_irq_count = 0;

/* Incremented by ButtonTask each time the ISR wakes it */
volatile uint32_t button_events = 0;

/* Handle of the task the ISR wakes up */
static TaskHandle_t xButtonTaskHandle = NULL;


/* Called automatically on every FreeRTOS tick (inside the SysTick ISR) */
void vApplicationTickHook(void)
{
    milliseconds++;
}


/* Stack overflow protection */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();
    for (;;) { }
}


/*
 * Polling delay based on the FreeRTOS tick.
 * Must be called from a task after the scheduler starts.
 */
void delay_ms(uint32_t ms)
{
    TickType_t start = xTaskGetTickCount();
    TickType_t delay = pdMS_TO_TICKS(ms);

    while ((TickType_t)(xTaskGetTickCount() - start) < delay)
    {
        /* CPU remains busy while waiting */
    }
}

/* ------------------------------------------------------------------ */
/* Interrupt service routine for EXTI line 0                           */
/* The name must match the entry in your startup file's vector table.  */
/* ------------------------------------------------------------------ */
void EXTI0_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (EX_EXTI_PR & EX_EXTI_LINE0)
    {
        EX_EXTI_PR = EX_EXTI_LINE0;      /* clear flag: write 1 */

        gpio_irq_count++;                 /* keep ISR work minimal */

        if (xButtonTaskHandle != NULL)
        {
            vTaskNotifyGiveFromISR(xButtonTaskHandle, &xHigherPriorityTaskWoken);
        }
    }

    /* If ButtonTask has higher priority than the interrupted task,
     * switch to it immediately when the ISR returns. */
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}


/* ------------------------------------------------------------------ */
/* Tasks                                                               */
/* ------------------------------------------------------------------ */

/* Exercise 5 test task: busy-wait delay */
void TestTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        delay_ms(1000);
        test_counter++;
    }
}

/* Woken by the EXTI0 ISR; blocks (uses no CPU) while waiting */
void ButtonTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);  /* sleep until ISR notifies */
        button_events++;
        /* Longer work for the event goes here, not in the ISR */
    }
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */
int main(void)
{
    /* STM32F103 starts with HSI clock at 72 MHz */
    (void)Clock_Init_72MHz();
    GPIO_EXTI0_Init();

    if (xTaskCreate(TestTask, "TestTask", 128, NULL, 1, NULL) != pdPASS)
    {
        for (;;) { }
    }

    /* Higher priority than TestTask so it preempts the busy-wait */
    if (xTaskCreate(ButtonTask, "ButtonTask", 128, NULL, 2,
                    &xButtonTaskHandle) != pdPASS)
    {
        for (;;) { }
    }

    vTaskStartScheduler();

    for (;;) { }
}
