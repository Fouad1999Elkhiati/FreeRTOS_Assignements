
#include <stdint.h>
#include "runtime_stats_timer.h"

/*
 * STM32F103 register addresses
 */
#define RCC_APB1ENR   (*(volatile uint32_t *)0x4002101C)

#define TIM2_BASE     0x40000000U
#define TIM2_CR1      (*(volatile uint32_t *)(TIM2_BASE + 0x00U))
#define TIM2_DIER     (*(volatile uint32_t *)(TIM2_BASE + 0x0CU))
#define TIM2_SR       (*(volatile uint32_t *)(TIM2_BASE + 0x10U))
#define TIM2_EGR      (*(volatile uint32_t *)(TIM2_BASE + 0x14U))
#define TIM2_PSC      (*(volatile uint32_t *)(TIM2_BASE + 0x28U))
#define TIM2_ARR      (*(volatile uint32_t *)(TIM2_BASE + 0x2CU))
#define TIM2_CNT      (*(volatile uint32_t *)(TIM2_BASE + 0x24U))

/* NVIC registers */
#define NVIC_ISER0    (*(volatile uint32_t *)0xE000E100)
#define NVIC_IPR      ((volatile uint8_t *)0xE000E400)

#define TIM2_IRQ_NUMBER  28U

/*
 * Set this to the actual TIM2 input clock.
 *
 * Example: 8 MHz when STM32F103 runs from
 * its default 8 MHz HSI clock with APB1 prescaler = 1.
 */
#define TIM2_CLOCK_HZ       8000000U
#define STATS_COUNTER_HZ    1000000U

/* Counts TIM2 overflows */
static volatile uint32_t timerOverflowCount = 0;

/*
 * TIM2 interrupt handler:
 * Called every 65536 counter increments.
 */
void TIM2_IRQHandler(void)
{
    if (TIM2_SR & 1U)
    {
        TIM2_SR &= ~1U;
        timerOverflowCount++;
    }
}

/*
 * Initialize TIM2 as a 1 MHz free-running counter.
 */
void vConfigureRunTimeStatsTimer(void)
{
    /* Enable TIM2 peripheral clock */
    RCC_APB1ENR |= (1U << 0);

    /* Stop timer */
    TIM2_CR1 = 0;

    /* Reset counter and overflow tracking */
    timerOverflowCount = 0;
    TIM2_CNT = 0;

    /*
     * Prescaler:
     * 8 MHz / (7 + 1) = 1 MHz
     */
    TIM2_PSC = (TIM2_CLOCK_HZ / STATS_COUNTER_HZ) - 1U;

    /* 16-bit maximum counter value */
    TIM2_ARR = 0xFFFFU;

    /* Generate update event to load prescaler */
    TIM2_EGR = 1U;

    /* Clear pending update flag */
    TIM2_SR = 0;

    /* Enable update interrupt */
    TIM2_DIER = 1U;

    /*
     * Set TIM2 interrupt priority to lowest priority.
     * Assumes 4 implemented NVIC priority bits.
     */
    NVIC_IPR[TIM2_IRQ_NUMBER] = 0xF0U;

    /* Enable TIM2 interrupt in NVIC */
    NVIC_ISER0 = (1U << TIM2_IRQ_NUMBER);

    /* Start timer */
    TIM2_CR1 |= 1U;
}

/*
 * Return an extended 32-bit counter.
 */
uint32_t ulGetRunTimeStatsCounter(void)
{
    uint32_t high;
    uint32_t low;
    uint32_t primask;

    /* Save interrupt state and briefly disable interrupts */
    __asm volatile ("mrs %0, primask" : "=r" (primask));
    __asm volatile ("cpsid i" ::: "memory");

    high = timerOverflowCount;
    low = TIM2_CNT;

    /*
     * Handle an overflow that occurred but whose
     * interrupt handler has not executed yet.
     */
    if (TIM2_SR & 1U)
    {
        high++;
        low = TIM2_CNT;
    }

    /* Restore previous interrupt state */
    __asm volatile ("msr primask, %0" :: "r" (primask) : "memory");

    return (high << 16) | (low & 0xFFFFU);
}

