#include "timer.h"


/* ------------------------------------------------------------------ */
/* GPIO + EXTI configuration: PA0 rising edge -> EXTI0 -> IRQ 6        */
/* ------------------------------------------------------------------ */
void GPIO_EXTI0_Init(void)
{
    /* 1. Clock for GPIOA and AFIO (AFIO is needed for the EXTI mapping) */
    EX_RCC_APB2ENR |= EX_RCC_IOPAEN | EX_RCC_AFIOEN;

    /* 2. PA0 as floating input: MODE0 = 00, CNF0 = 01 -> 0x4 */
    EX_GPIOA_CRL &= ~(0xFU << 0);
    EX_GPIOA_CRL |=  (0x4U << 0);

    /* 3. Connect EXTI line 0 to port A (EXTI0[3:0] = 0000) */
    EX_AFIO_EXTICR1 &= ~(0xFU << 0);

    /* 4. Trigger on rising edge only, unmask line 0 */
    EX_EXTI_RTSR |=  EX_EXTI_LINE0;
    EX_EXTI_FTSR &= ~EX_EXTI_LINE0;
    EX_EXTI_PR    =  EX_EXTI_LINE0;   /* clear any old pending flag (write 1) */
    EX_EXTI_IMR  |=  EX_EXTI_LINE0;

    /* 5. NVIC: lowest priority (0xF0). This is always numerically >=
     *    configMAX_SYSCALL_INTERRUPT_PRIORITY, so FromISR calls are safe. */
    EX_NVIC_IPR(EX_EXTI0_IRQn) = 0xF0;
    EX_NVIC_ICPR0 = (1U << EX_EXTI0_IRQn);  /* clear pending in NVIC */
    EX_NVIC_ISER0 = (1U << EX_EXTI0_IRQn);  /* enable IRQ 6 */
}

/*
 * Switch SYSCLK from HSI 8 MHz to PLL 72 MHz (8 MHz HSE x 9).
 * Returns 1 on success, 0 if HSE or PLL never became ready
 * (the chip then stays on HSI 8 MHz).
 */
int Clock_Init_72MHz(void)
{
    uint32_t timeout;

    /* 1. Start the external 8 MHz crystal */
    EX_RCC_CR |= EX_RCC_CR_HSEON;
    for (timeout = EX_CLOCK_TIMEOUT; !(EX_RCC_CR & EX_RCC_CR_HSERDY); timeout--)
    {
        if (timeout == 0) return 0;
    }

    /* 2. Flash must be slowed down BEFORE raising the clock */
    EX_FLASH_ACR = EX_FLASH_ACR_PRFTBE | EX_FLASH_ACR_LATENCY_2;

    /* 3. PLL: source HSE, x9; APB1 divided by 2 */
    EX_RCC_CFGR = EX_RCC_CFGR_PLLSRC_HSE
                | EX_RCC_CFGR_PLLMUL9
                | EX_RCC_CFGR_PPRE1_DIV2;

    /* 4. Start the PLL */
    EX_RCC_CR |= EX_RCC_CR_PLLON;
    for (timeout = EX_CLOCK_TIMEOUT; !(EX_RCC_CR & EX_RCC_CR_PLLRDY); timeout--)
    {
        if (timeout == 0) return 0;
    }

    /* 5. Switch the system clock to the PLL and wait until it is used */
    EX_RCC_CFGR = (EX_RCC_CFGR & ~EX_RCC_CFGR_SW_MASK) | EX_RCC_CFGR_SW_PLL;
    for (timeout = EX_CLOCK_TIMEOUT;
         (EX_RCC_CFGR & EX_RCC_CFGR_SWS_MASK) != EX_RCC_CFGR_SWS_PLL;
         timeout--)
    {
        if (timeout == 0) return 0;
    }

    return 1;
}

