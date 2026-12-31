#include "timer.h"

#define GPIOAEN (1U << 0)
#define TIM2EN  (1U << 0)

void tim2_output_compare(void)
{
    RCC->AHB1ENR |= GPIOAEN;
    GPIOA->MODER &= ~(3U << 10);
    GPIOA->MODER |=  (2U << 10);         /* PA5 alternate function */
    GPIOA->AFR[0] &= ~(0xFU << 20);
    GPIOA->AFR[0] |=  (1U << 20);        /* AF1 = TIM2_CH1 */

    RCC->APB1ENR |= TIM2EN;
    TIM2->PSC = 1600 - 1;                /* 16 MHz / 1600 = 10 kHz */
    TIM2->ARR = 10000 - 1;               /* 1 s */
    TIM2->CCMR1 &= ~(7U << 4);
    TIM2->CCMR1 |=  (3U << 4);           /* toggle on match */
    TIM2->CCR1 = 0;
    TIM2->CCER |= (1U << 0);             /* enable CH1 output */
    TIM2->EGR = 1U;                      /* load PSC now */
    TIM2->CNT = 0;
    TIM2->CR1 = 1U;
}
