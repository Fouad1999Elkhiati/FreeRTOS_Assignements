/* startup_stm32f103.c — vecteurs + Reset_Handler pour Cortex-M3 (STM32F103C8) */
#include <stdint.h>

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;

int  main(void);

/* Handlers du noyau FreeRTOS (définis dans port.c via FreeRTOSConfig.h) */
void SVC_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

void Default_Handler(void);
void Reset_Handler(void);

#define WEAK_ALIAS __attribute__((weak, alias("Default_Handler")))

/* Exceptions système -> Default_Handler par défaut (redéfinissables) */
void NMI_Handler(void)        WEAK_ALIAS;
void HardFault_Handler(void)  WEAK_ALIAS;
void MemManage_Handler(void)  WEAK_ALIAS;
void BusFault_Handler(void)   WEAK_ALIAS;
void UsageFault_Handler(void) WEAK_ALIAS;
void DebugMon_Handler(void)   WEAK_ALIAS;

/* IRQ périphériques (STM32F103 medium density, RM0008 table 63).
 * Weak : une fonction du même nom dans main.c remplace l'alias. */
void WWDG_IRQHandler(void)            WEAK_ALIAS;
void PVD_IRQHandler(void)             WEAK_ALIAS;
void TAMPER_IRQHandler(void)          WEAK_ALIAS;
void RTC_IRQHandler(void)             WEAK_ALIAS;
void FLASH_IRQHandler(void)           WEAK_ALIAS;
void RCC_IRQHandler(void)             WEAK_ALIAS;
void EXTI0_IRQHandler(void)           WEAK_ALIAS;
void EXTI1_IRQHandler(void)           WEAK_ALIAS;
void EXTI2_IRQHandler(void)           WEAK_ALIAS;
void EXTI3_IRQHandler(void)           WEAK_ALIAS;
void EXTI4_IRQHandler(void)           WEAK_ALIAS;
void DMA1_Channel1_IRQHandler(void)   WEAK_ALIAS;
void DMA1_Channel2_IRQHandler(void)   WEAK_ALIAS;
void DMA1_Channel3_IRQHandler(void)   WEAK_ALIAS;
void DMA1_Channel4_IRQHandler(void)   WEAK_ALIAS;
void DMA1_Channel5_IRQHandler(void)   WEAK_ALIAS;
void DMA1_Channel6_IRQHandler(void)   WEAK_ALIAS;
void DMA1_Channel7_IRQHandler(void)   WEAK_ALIAS;
void ADC1_2_IRQHandler(void)          WEAK_ALIAS;
void USB_HP_CAN_TX_IRQHandler(void)   WEAK_ALIAS;
void USB_LP_CAN_RX0_IRQHandler(void)  WEAK_ALIAS;
void CAN_RX1_IRQHandler(void)         WEAK_ALIAS;
void CAN_SCE_IRQHandler(void)         WEAK_ALIAS;
void EXTI9_5_IRQHandler(void)         WEAK_ALIAS;
void TIM1_BRK_IRQHandler(void)        WEAK_ALIAS;
void TIM1_UP_IRQHandler(void)         WEAK_ALIAS;
void TIM1_TRG_COM_IRQHandler(void)    WEAK_ALIAS;
void TIM1_CC_IRQHandler(void)         WEAK_ALIAS;
void TIM2_IRQHandler(void)            WEAK_ALIAS;
void TIM3_IRQHandler(void)            WEAK_ALIAS;
void TIM4_IRQHandler(void)            WEAK_ALIAS;
void I2C1_EV_IRQHandler(void)         WEAK_ALIAS;
void I2C1_ER_IRQHandler(void)         WEAK_ALIAS;
void I2C2_EV_IRQHandler(void)         WEAK_ALIAS;
void I2C2_ER_IRQHandler(void)         WEAK_ALIAS;
void SPI1_IRQHandler(void)            WEAK_ALIAS;
void SPI2_IRQHandler(void)            WEAK_ALIAS;
void USART1_IRQHandler(void)          WEAK_ALIAS;
void USART2_IRQHandler(void)          WEAK_ALIAS;
void USART3_IRQHandler(void)          WEAK_ALIAS;
void EXTI15_10_IRQHandler(void)       WEAK_ALIAS;
void RTCAlarm_IRQHandler(void)        WEAK_ALIAS;
void USBWakeUp_IRQHandler(void)       WEAK_ALIAS;

/* Table des vecteurs : SP initial + 15 exceptions Cortex-M3 + 43 IRQ */
__attribute__((section(".isr_vector"), used))
void (* const g_vectors[])(void) = {
    (void (*)(void))(&_estack), /* 0x00 : sommet de pile */
    Reset_Handler,              /* 0x04 : reset */
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    0, 0, 0, 0,                 /* réservé */
    SVC_Handler,                /* SVCall */
    DebugMon_Handler,
    0,                          /* réservé */
    PendSV_Handler,             /* PendSV */
    SysTick_Handler,            /* SysTick */

    /* IRQ externes (le numéro = position après SysTick) */
    WWDG_IRQHandler,            /*  0 : 0x40 */
    PVD_IRQHandler,             /*  1 */
    TAMPER_IRQHandler,          /*  2 */
    RTC_IRQHandler,             /*  3 */
    FLASH_IRQHandler,           /*  4 */
    RCC_IRQHandler,             /*  5 */
    EXTI0_IRQHandler,           /*  6 : 0x58  <-- PA0 */
    EXTI1_IRQHandler,           /*  7 */
    EXTI2_IRQHandler,           /*  8 */
    EXTI3_IRQHandler,           /*  9 */
    EXTI4_IRQHandler,           /* 10 */
    DMA1_Channel1_IRQHandler,   /* 11 */
    DMA1_Channel2_IRQHandler,   /* 12 */
    DMA1_Channel3_IRQHandler,   /* 13 */
    DMA1_Channel4_IRQHandler,   /* 14 */
    DMA1_Channel5_IRQHandler,   /* 15 */
    DMA1_Channel6_IRQHandler,   /* 16 */
    DMA1_Channel7_IRQHandler,   /* 17 */
    ADC1_2_IRQHandler,          /* 18 */
    USB_HP_CAN_TX_IRQHandler,   /* 19 */
    USB_LP_CAN_RX0_IRQHandler,  /* 20 */
    CAN_RX1_IRQHandler,         /* 21 */
    CAN_SCE_IRQHandler,         /* 22 */
    EXTI9_5_IRQHandler,         /* 23 */
    TIM1_BRK_IRQHandler,        /* 24 */
    TIM1_UP_IRQHandler,         /* 25 */
    TIM1_TRG_COM_IRQHandler,    /* 26 */
    TIM1_CC_IRQHandler,         /* 27 */
    TIM2_IRQHandler,            /* 28 */
    TIM3_IRQHandler,            /* 29 */
    TIM4_IRQHandler,            /* 30 */
    I2C1_EV_IRQHandler,         /* 31 */
    I2C1_ER_IRQHandler,         /* 32 */
    I2C2_EV_IRQHandler,         /* 33 */
    I2C2_ER_IRQHandler,         /* 34 */
    SPI1_IRQHandler,            /* 35 */
    SPI2_IRQHandler,            /* 36 */
    USART1_IRQHandler,          /* 37 */
    USART2_IRQHandler,          /* 38 */
    USART3_IRQHandler,          /* 39 */
    EXTI15_10_IRQHandler,       /* 40 */
    RTCAlarm_IRQHandler,        /* 41 */
    USBWakeUp_IRQHandler,       /* 42 */
};

void Reset_Handler(void)
{
    /* Copier .data (flash -> RAM) */
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) { *dst++ = *src++; }

    /* Mettre .bss à zéro */
    dst = &_sbss;
    while (dst < &_ebss) { *dst++ = 0; }

    main();
    for (;;) { }
}

void Default_Handler(void)
{
    for (;;) { }
}
