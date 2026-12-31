#ifndef TIMER_H_
#define TIMER_H_

#include "stm32f4xx.h"
#include <stdint.h>

/* TIM2 CH1 output compare (toggle) on PA5: LD2 toggles every 1 s, no CPU needed */
void tim2_output_compare(void);

#endif /* TIMER_H_ */
