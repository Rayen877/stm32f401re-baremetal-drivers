#ifndef DELAY_H_
#define DELAY_H_

#include "stm32f4xx.h"
#include <stdint.h>

/* Blocking delay based on SysTick (HSI 16 MHz) */
void delay_ms(uint32_t ms);

#endif /* DELAY_H_ */
