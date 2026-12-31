#ifndef I2C_H_
#define I2C_H_

#include "stm32f4xx.h"
#include <stdint.h>

/* I2C1 master, 100 kHz. PB8 = SCL, PB9 = SDA. slave_addr is the 7-bit address. */
void I2C1_init(void);
void I2C1_read_byte(uint8_t slave_addr, uint8_t memory_addr, uint8_t *data);
void I2C1_read_multiple_bytes(uint8_t slave_addr, uint8_t memory_addr, int n, uint8_t *data);
void I2C1_write_multiple_bytes(uint8_t slave_addr, uint8_t memory_addr, int n, const uint8_t *data);

#endif /* I2C_H_ */
