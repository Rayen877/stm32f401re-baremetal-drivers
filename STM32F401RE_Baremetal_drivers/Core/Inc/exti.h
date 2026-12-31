#ifndef EXTI_H_
#define EXTI_H_

#include "stm32f4xx.h"
#include <stdint.h>

/* EXTI line 13 on PC13 (B1), falling edge */
void exti_button_init(void);
/* Returns 1 once after a press, then clears the flag */
uint8_t exti_button_pressed(void);

#endif /* EXTI_H_ */
