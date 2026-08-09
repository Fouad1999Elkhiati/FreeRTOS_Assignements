/* TP1 — Deux tâches LED avec vTaskDelay (FreeRTOS / STM32F103)
 *
 * led1 : bascule PC13 toutes les 500 ms
 * led2 : bascule PC14 toutes les 200 ms
 * Chaque tâche écrit aussi une ligne sur USART1 (visible dans Renode)
 * pour observer l'alternance sur la console.
 */
#include "FreeRTOS.h"
#include "task.h"
#include "stm32f103.h"

/* ---------- USART1 (PA9 = TX) pour la console ---------- */
static void uart_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;
    /* PA9 en sortie alternate-function push-pull 50 MHz : nibble = 0xB */
    GPIOA->CRH &= ~(0xFU << 4);
    GPIOA->CRH |=  (0xBU << 4);
    USART1->BRR = 833;                       /* 8 MHz / 9600 bauds */
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE;
}

static void uart_puts(const char *s)
{
    while (*s) {
        while (!(USART1->SR & USART_SR_TXE)) { }
        USART1->DR = (uint32_t)(*s++) & 0xFF;
    }
}

/* ---------- LEDs : PC13 et PC14 en sortie push-pull 2 MHz ---------- */
static void gpio_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;      /* horloge GPIOC */

    /* PC13 : bits 20..23 de CRH -> sortie PP 2 MHz (0x2) */
    GPIOC->CRH &= ~(0xFU << 20);
    GPIOC->CRH |=  (0x2U << 20);

    /* PC14 : bits 24..27 de CRH -> sortie PP 2 MHz (0x2)
     * (CORRECTION : l'énoncé oubliait de configurer PC14) */
    GPIOC->CRH &= ~(0xFU << 24);
    GPIOC->CRH |=  (0x2U << 24);
}

/* ---------- Tâches ---------- */
static void led1_task(void *arg)
{
    (void)arg;
    for (;;) {                                 /* boucle infinie OBLIGATOIRE */
        GPIOC->ODR ^= (1U << 13);              /* toggle PC13 */
        uart_puts("LED1 (PC13) toggle  [500 ms]\r\n");
        vTaskDelay(pdMS_TO_TICKS(500));        /* rend le CPU 500 ms */
    }
}

static void led2_task(void *arg)
{
    (void)arg;
    for (;;) {
        GPIOC->ODR ^= (1U << 14);              /* toggle PC14 */
        uart_puts("     LED2 (PC14) toggle  [200 ms]\r\n");
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

int main(void)
{
    gpio_init();
    uart_init();
    uart_puts("\r\n=== TP1 FreeRTOS : demarrage de l'ordonnanceur ===\r\n");

    xTaskCreate(led1_task, "LED1", 128, NULL, 1, NULL);
    xTaskCreate(led2_task, "LED2", 128, NULL, 1, NULL);

    vTaskStartScheduler();                     /* = StartOS() des notes */

    for (;;) { }                               /* jamais atteint */
}
