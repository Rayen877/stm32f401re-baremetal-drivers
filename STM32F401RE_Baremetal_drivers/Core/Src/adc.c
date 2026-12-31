#include "adc.h"

#define GPIOAEN (1U << 0)
#define ADC1EN  (1U << 8)

static volatile uint16_t adc_value = 0;
static volatile uint8_t  adc_ready = 0;

void adc1_init(void)
{
    RCC->AHB1ENR |= GPIOAEN;
    GPIOA->MODER |= (3U << 0);          /* PA0 analog */
    GPIOA->PUPDR &= ~(3U << 0);

    RCC->APB2ENR |= ADC1EN;
    ADC1->CR1 &= ~(3U << 24);           /* 12 bit */
    ADC1->CR1 |=  (1U << 5);            /* EOCIE */
    ADC1->CR2 &= ~(1U << 11);           /* right aligned */
    ADC1->CR2 &= ~(1U << 1);            /* single conversion */
    ADC1->SMPR2 |= (7U << 0);           /* 480 cycles */
    ADC1->SQR1 &= ~(0xFU << 20);        /* 1 conversion */
    ADC1->SQR3 &= ~(0x1FU << 0);        /* channel 0 */
    ADC1->CR2 |= (1U << 0);             /* ADON */

    NVIC_SetPriority(ADC_IRQn, 2);
    NVIC_EnableIRQ(ADC_IRQn);
}

void adc1_start_conversion(void)
{
    ADC1->CR2 |= (1U << 30);            /* SWSTART */
}

uint8_t adc1_data_ready(void)
{
    return adc_ready;
}

uint16_t adc1_read(void)
{
    adc_ready = 0;
    return adc_value;
}

void ADC_IRQHandler(void)
{
    if (ADC1->SR & (1U << 1)) {         /* EOC */
        adc_value = (uint16_t)ADC1->DR; /* reading DR clears EOC */
        adc_ready = 1;
    }
}
