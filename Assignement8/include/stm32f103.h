/* stm32f103.h — registres minimaux du STM32F103 utilisés par le TP.
 * Auto-suffisant : évite de dépendre du pack CMSIS de ST.
 */
#ifndef STM32F103_H
#define STM32F103_H

#include <stdint.h>

#define __IO volatile

/* --- RCC --- */
typedef struct {
    __IO uint32_t CR;
    __IO uint32_t CFGR;
    __IO uint32_t CIR;
    __IO uint32_t APB2RSTR;
    __IO uint32_t APB1RSTR;
    __IO uint32_t AHBENR;
    __IO uint32_t APB2ENR;   /* offset 0x18 */
    __IO uint32_t APB1ENR;   /* offset 0x1C */
    __IO uint32_t BDCR;
    __IO uint32_t CSR;
} RCC_TypeDef;

/* --- GPIO --- */
typedef struct {
    __IO uint32_t CRL;   /* 0x00 */
    __IO uint32_t CRH;   /* 0x04 */
    __IO uint32_t IDR;   /* 0x08 */
    __IO uint32_t ODR;   /* 0x0C */
    __IO uint32_t BSRR;  /* 0x10 */
    __IO uint32_t BRR;   /* 0x14 */
    __IO uint32_t LCKR;  /* 0x18 */
} GPIO_TypeDef;

/* --- USART --- */
typedef struct {
    __IO uint32_t SR;    /* 0x00 */
    __IO uint32_t DR;    /* 0x04 */
    __IO uint32_t BRR;   /* 0x08 */
    __IO uint32_t CR1;   /* 0x0C */
    __IO uint32_t CR2;   /* 0x10 */
    __IO uint32_t CR3;   /* 0x14 */
    __IO uint32_t GTPR;  /* 0x18 */
} USART_TypeDef;

/* Adresses de base */
#define RCC    ((RCC_TypeDef  *) 0x40021000UL)
#define GPIOA  ((GPIO_TypeDef *) 0x40010800UL)
#define GPIOC  ((GPIO_TypeDef *) 0x40011000UL)
#define USART1 ((USART_TypeDef*) 0x40013800UL)

/* Bits d'horloge APB2 */
#define RCC_APB2ENR_IOPAEN   (1U << 2)   /* GPIOA */
#define RCC_APB2ENR_IOPCEN   (1U << 4)   /* GPIOC */
#define RCC_APB2ENR_USART1EN (1U << 14)  /* USART1 */

/* Bits USART */
#define USART_SR_TXE   (1U << 7)
#define USART_CR1_UE   (1U << 13)
#define USART_CR1_TE   (1U << 3)

#endif /* STM32F103_H */
