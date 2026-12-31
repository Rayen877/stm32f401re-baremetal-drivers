#include "exti.h"
#include "gpio.h"

#define SYSCFGEN (1U << 14)
#define LINE13   (1U << 13)

static volatile uint8_t button_flag = 0;

void exti_button_init(void)
{
    gpio_button_init();
    RCC->APB2ENR |= SYSCFGEN;

    SYSCFG->EXTICR[3] &= ~(0xFU << 4);
    SYSCFG->EXTICR[3] |=  (0x2U << 4);   /* line 13 -> port C */

    EXTI->FTSR |= LINE13;                /* press = falling edge */
    EXTI->PR    = LINE13;                /* drop any stale request */
    EXTI->IMR  |= LINE13;

    NVIC_SetPriority(EXTI15_10_IRQn, 3);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

uint8_t exti_button_pressed(void)
{
    if (!button_flag) return 0U;
    button_flag = 0;
    return 1U;
}

void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & LINE13) {
        EXTI->PR = LINE13;               /* write 1 to clear */
        button_flag = 1;
    }
}
