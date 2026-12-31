#include "uart.h"
#include <string.h>

#define APB1_CLK      16000000U
#define GPIOAEN       (1U << 0)
#define DMA1EN        (1U << 21)
#define USART2EN      (1U << 17)
#define CHSEL4        (4U << 25)
#define DMA_MEM_INC   (1U << 10)
#define DMA_DIR_M2P   (1U << 6)
#define DMA_TCIE      (1U << 4)
#define DMA_TEIE      (1U << 2)
#define DMA_EN        (1U << 0)
#define UART_CR3_DMAT (1U << 7)
#define HISR_TEIF6    (1U << 19)
#define HISR_TCIF6    (1U << 21)
#define HIFCR_ALL6    ((1U<<16) | (1U<<18) | (1U<<19) | (1U<<20) | (1U<<21))

static volatile uint8_t tx_busy = 0;

void usart_tx_rx_init(void)
{
    RCC->AHB1ENR |= GPIOAEN;

    /* PA2, PA3 -> AF7 */
    GPIOA->MODER &= ~((3U << 4) | (3U << 6));
    GPIOA->MODER |=  ((2U << 4) | (2U << 6));
    GPIOA->AFR[0] &= ~((0xFU << 8) | (0xFU << 12));
    GPIOA->AFR[0] |=  ((7U << 8) | (7U << 12));

    RCC->APB1ENR |= USART2EN;
    set_uart_baudrate(USART2, APB1_CLK, 115200);
    USART2->CR1 = (1U << 3) | (1U << 2);   /* TE, RE */
    USART2->CR1 |= (1U << 13);             /* UE */
}

void set_uart_baudrate(USART_TypeDef *USARTx, uint32_t PeriphClk, uint32_t baudrate)
{
    USARTx->BRR = compute_uart_div(PeriphClk, baudrate);
}

uint16_t compute_uart_div(uint32_t PeriphClk, uint32_t baudrate)
{
    return (uint16_t)((PeriphClk + (baudrate / 2U)) / baudrate);
}

/* ---------- Without DMA ---------- */

void uart_write(USART_TypeDef *USARTx, uint8_t ch)
{
    if (USARTx == USART2) {
        while (tx_busy);                   /* don't mix with a DMA transfer */
    }
    while (!(USARTx->SR & (1U << 7)));     /* TXE */
    USARTx->DR = ch;
}

char uart_read(USART_TypeDef *USARTx)
{
    while (!(USARTx->SR & (1U << 5)));     /* RXNE */
    return (char)USARTx->DR;
}

void uart_send_string(USART_TypeDef *USARTx, const char *str)
{
    while (*str) {
        uart_write(USARTx, (uint8_t)*str++);
    }
}

/* ---------- With DMA ---------- */

void usart2_dma_init(void)
{
    RCC->AHB1ENR |= DMA1EN;

    DMA1_Stream6->CR &= ~DMA_EN;
    while (DMA1_Stream6->CR & DMA_EN);
    DMA1->HIFCR = HIFCR_ALL6;

    DMA1_Stream6->PAR = (uint32_t)&USART2->DR;
    DMA1_Stream6->CR  = CHSEL4 | DMA_MEM_INC | DMA_DIR_M2P | DMA_TCIE | DMA_TEIE;
    DMA1_Stream6->FCR = 0;                 /* direct mode */

    USART2->CR3 |= UART_CR3_DMAT;
    NVIC_EnableIRQ(DMA1_Stream6_IRQn);
}

uint8_t uart_send_string_dma(const char *str)
{
    uint32_t len = strlen(str);
    if (tx_busy || len == 0U || len > 0xFFFFU) return 0U;

    tx_busy = 1;
    DMA1->HIFCR = HIFCR_ALL6;
    DMA1_Stream6->M0AR = (uint32_t)str;
    DMA1_Stream6->NDTR = len;
    DMA1_Stream6->CR |= DMA_EN;
    return 1U;
}

uint8_t uart_dma_busy(void)
{
    return tx_busy;
}

__WEAK void uart_dma_tx_complete_callback(void)
{
}

void DMA1_Stream6_IRQHandler(void)
{
    if (DMA1->HISR & HISR_TCIF6) {
        DMA1->HIFCR = HISR_TCIF6;
        tx_busy = 0;
        uart_dma_tx_complete_callback();
    }
    if (DMA1->HISR & HISR_TEIF6) {
        DMA1->HIFCR = HISR_TEIF6;
        tx_busy = 0;
    }
}
