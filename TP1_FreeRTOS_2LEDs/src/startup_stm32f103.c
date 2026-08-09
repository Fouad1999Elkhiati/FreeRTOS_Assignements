/* startup_stm32f103.c — vecteurs + Reset_Handler pour Cortex-M3 (STM32F103) */
#include <stdint.h>

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;

int  main(void);

/* Handlers du noyau FreeRTOS (définis dans port.c via FreeRTOSConfig.h) */
void SVC_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

void Default_Handler(void);
void Reset_Handler(void);

/* Exceptions système -> Default_Handler par défaut (redéfinissables) */
void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));

/* Table des vecteurs : SP initial + exceptions Cortex-M3.
 * (Les IRQ périphériques ne sont pas utilisées dans ce TP.) */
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
    SysTick_Handler             /* SysTick */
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
