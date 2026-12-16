#ifndef TIMER_H
#define TIMER_H

#include "stm32f103.h"
#include <stdint.h>

/* ------------------------------------------------------------------ */
/* Register addresses (RM0008), prefixed to avoid clashing with        */
/* definitions in stm32f103.h                                          */
/* ------------------------------------------------------------------ */
#define EX_REG32(addr)      (*(volatile uint32_t *)(addr))
#define EX_REG8(addr)       (*(volatile uint8_t  *)(addr))

#define EX_RCC_APB2ENR      EX_REG32(0x40021018)
#define EX_GPIOA_CRL        EX_REG32(0x40010800)
#define EX_AFIO_EXTICR1     EX_REG32(0x40010008)

#define EX_EXTI_IMR         EX_REG32(0x40010400)
#define EX_EXTI_RTSR        EX_REG32(0x40010408)
#define EX_EXTI_FTSR        EX_REG32(0x4001040C)
#define EX_EXTI_PR          EX_REG32(0x40010414)

#define EX_NVIC_ISER0       EX_REG32(0xE000E100)
#define EX_NVIC_ICPR0       EX_REG32(0xE000E280)
#define EX_NVIC_IPR(n)      EX_REG8(0xE000E400 + (n))

#define EX_RCC_IOPAEN       (1U << 2)
#define EX_RCC_AFIOEN       (1U << 0)
#define EX_EXTI0_IRQn       6U
#define EX_EXTI_LINE0       (1U << 0)

/* --- Clock registers (RM0008) --- */
#define EX_RCC_CR           EX_REG32(0x40021000)
#define EX_RCC_CFGR         EX_REG32(0x40021004)
#define EX_FLASH_ACR        EX_REG32(0x40022000)

#define EX_RCC_CR_HSEON     (1U << 16)
#define EX_RCC_CR_HSERDY    (1U << 17)
#define EX_RCC_CR_PLLON     (1U << 24)
#define EX_RCC_CR_PLLRDY    (1U << 25)

#define EX_RCC_CFGR_SW_MASK    (0x3U << 0)
#define EX_RCC_CFGR_SW_PLL     (0x2U << 0)
#define EX_RCC_CFGR_SWS_MASK   (0x3U << 2)
#define EX_RCC_CFGR_SWS_PLL    (0x2U << 2)
#define EX_RCC_CFGR_PPRE1_DIV2 (0x4U << 8)   /* APB1 = HCLK/2 (max 36 MHz) */
#define EX_RCC_CFGR_PLLSRC_HSE (1U << 16)
#define EX_RCC_CFGR_PLLMUL9    (0x7U << 18)  /* 8 MHz x 9 = 72 MHz */

#define EX_FLASH_ACR_LATENCY_2 (0x2U << 0)   /* 2 wait states for 48-72 MHz */
#define EX_FLASH_ACR_PRFTBE    (1U << 4)     /* prefetch buffer on */

#define EX_CLOCK_TIMEOUT       100000U

void GPIO_EXTI0_Init(void);

int Clock_Init_72MHz(void);

#endif