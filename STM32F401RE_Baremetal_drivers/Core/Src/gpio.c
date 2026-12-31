#include "gpio.h"

#define GPIOAEN (1U << 0)
#define GPIOCEN (1U << 2)
#define LED_PIN (1U << 5)
#define BTN_PIN (1U << 13)

void gpio_led_init(void)
{
    RCC->AHB1ENR |= GPIOAEN;
    GPIOA->MODER &= ~(3U << 10);
    GPIOA->MODER |=  (1U << 10);   /* PA5 output */
}

void gpio_button_init(void)
{
    RCC->AHB1ENR |= GPIOCEN;
    GPIOC->MODER &= ~(3U << 26);   /* PC13 input (external pull-up on the board) */
}

void led_on(void)     { GPIOA->BSRR = LED_PIN; }
void led_off(void)    { GPIOA->BSRR = LED_PIN << 16; }
void led_toggle(void) { GPIOA->ODR ^= LED_PIN; }

uint8_t button_is_pressed(void)
{
    return (GPIOC->IDR & BTN_PIN) ? 0U : 1U;
}
