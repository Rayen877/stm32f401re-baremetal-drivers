#ifndef GPIO_H_
#define GPIO_H_

#include "stm32f4xx.h"
#include <stdint.h>

/* LD2 = PA5 (active high), B1 user button = PC13 (active low) */
void gpio_led_init(void);
void gpio_button_init(void);
void led_on(void);
void led_off(void);
void led_toggle(void);
uint8_t button_is_pressed(void);

#endif /* GPIO_H_ */
