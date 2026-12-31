#ifndef ADC_H_
#define ADC_H_

#include "stm32f4xx.h"
#include <stdint.h>

/* ADC1 channel 0 (PA0 / A0), 12-bit, single conversion, EOC interrupt */
void adc1_init(void);
void adc1_start_conversion(void);
uint8_t adc1_data_ready(void);
uint16_t adc1_read(void);          /* last converted value, clears "ready" */

#endif /* ADC_H_ */
