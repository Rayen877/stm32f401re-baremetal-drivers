#ifndef SPI_H_
#define SPI_H_

#include "stm32f4xx.h"
#include <stdint.h>

/* SPI1 master, mode 3, 8-bit, 1 MHz
 * PB3 = SCK, PB4 = MISO, PB5 = MOSI, PA9 = CS (software) */
#define SPI_RX_BUFFER_SIZE 64

extern volatile uint8_t  spi_rx_buffer[SPI_RX_BUFFER_SIZE];
extern volatile uint32_t spi_rx_index;

void spi_gpio_init(void);
void spi1_config(void);
void spi_transmit(const uint8_t *data, uint32_t size);
void spi1_recieve(uint8_t *data, uint32_t size);
void spi_transfer_recieve(const uint8_t *tx_data, uint8_t *rx_data, uint32_t size);
void spi1_rx_irq_enable(void);    /* received bytes go to spi_rx_buffer */
void spi1_rx_irq_disable(void);
void cs_enable(void);
void cs_disable(void);

#endif /* SPI_H_ */
