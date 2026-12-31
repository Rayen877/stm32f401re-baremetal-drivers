#ifndef UART_H_
#define UART_H_

#include "stm32f4xx.h"
#include <stdint.h>

/* USART2: PA2 = TX, PA3 = RX. TX also available through DMA1 Stream6 Ch4. */
void usart_tx_rx_init(void);                 /* 115200 8N1 */

/* Without DMA (blocking) */
void uart_write(USART_TypeDef *USARTx, uint8_t ch);
char uart_read(USART_TypeDef *USARTx);
void uart_send_string(USART_TypeDef *USARTx, const char *str);

/* With DMA (non-blocking) */
void usart2_dma_init(void);
/* Returns 0 if a transfer is already running. str must stay valid until done. */
uint8_t uart_send_string_dma(const char *str);
uint8_t uart_dma_busy(void);
void uart_dma_tx_complete_callback(void);    /* weak, override if needed */

void set_uart_baudrate(USART_TypeDef *USARTx, uint32_t PeriphClk, uint32_t baudrate);
uint16_t compute_uart_div(uint32_t PeriphClk, uint32_t baudrate);

#endif /* UART_H_ */
