#include "spi.h"

#define GPIOAEN    (1U << 0)
#define GPIOBEN    (1U << 1)
#define SPI1EN     (1U << 12)
#define SR_RXNE    (1U << 0)
#define SR_TXE     (1U << 1)
#define SR_BUSY    (1U << 7)
#define CR2_RXNEIE (1U << 6)

volatile uint8_t  spi_rx_buffer[SPI_RX_BUFFER_SIZE];
volatile uint32_t spi_rx_index = 0;

void spi_gpio_init(void)
{
    RCC->AHB1ENR |= GPIOAEN | GPIOBEN;

    /* PB3, PB4, PB5 -> AF5 */
    GPIOB->MODER &= ~((3U << 6) | (3U << 8) | (3U << 10));
    GPIOB->MODER |=  ((2U << 6) | (2U << 8) | (2U << 10));
    GPIOB->AFR[0] &= ~((0xFU << 12) | (0xFU << 16) | (0xFU << 20));
    GPIOB->AFR[0] |=  ((5U << 12) | (5U << 16) | (5U << 20));

    /* PA9 output, idle high */
    cs_disable();
    GPIOA->MODER &= ~(3U << 18);
    GPIOA->MODER |=  (1U << 18);
}

void spi1_config(void)
{
    RCC->APB2ENR |= SPI1EN;
    SPI1->CR1 = (3U << 3)      /* fPCLK / 16 = 1 MHz */
              | (1U << 0)      /* CPHA = 1 */
              | (1U << 1)      /* CPOL = 1 */
              | (1U << 2)      /* master */
              | (1U << 8)      /* SSI */
              | (1U << 9);     /* SSM */
    SPI1->CR1 |= (1U << 6);    /* SPE */
}

/* Empty DR and clear a pending overrun */
static void spi_flush(void)
{
    (void)SPI1->DR;
    (void)SPI1->SR;
}

void spi_transmit(const uint8_t *data, uint32_t size)
{
    for (uint32_t i = 0; i < size; i++) {
        while (!(SPI1->SR & SR_TXE));
        SPI1->DR = data[i];
    }
    while (!(SPI1->SR & SR_TXE));
    while (SPI1->SR & SR_BUSY);
    spi_flush();
}

void spi_transfer_recieve(const uint8_t *tx_data, uint8_t *rx_data, uint32_t size)
{
    uint32_t irq = SPI1->CR2 & CR2_RXNEIE;   /* polling: keep the ISR out */
    SPI1->CR2 &= ~CR2_RXNEIE;
    spi_flush();

    for (uint32_t i = 0; i < size; i++) {
        while (!(SPI1->SR & SR_TXE));
        SPI1->DR = tx_data ? tx_data[i] : 0xFF;
        while (!(SPI1->SR & SR_RXNE));
        uint8_t byte = (uint8_t)SPI1->DR;
        if (rx_data) rx_data[i] = byte;
    }
    while (SPI1->SR & SR_BUSY);
    SPI1->CR2 |= irq;
}

void spi1_recieve(uint8_t *data, uint32_t size)
{
    spi_transfer_recieve(0, data, size);
}

void spi1_rx_irq_enable(void)
{
    spi_flush();
    NVIC_SetPriority(SPI1_IRQn, 1);
    NVIC_EnableIRQ(SPI1_IRQn);
    SPI1->CR2 |= CR2_RXNEIE;
}

void spi1_rx_irq_disable(void)
{
    SPI1->CR2 &= ~CR2_RXNEIE;
}

void SPI1_IRQHandler(void)
{
    if (SPI1->SR & SR_RXNE) {
        spi_rx_buffer[spi_rx_index++] = (uint8_t)SPI1->DR;
        if (spi_rx_index >= SPI_RX_BUFFER_SIZE) spi_rx_index = 0;
    }
}

void cs_enable(void)  { GPIOA->BSRR = (1U << 25); }  /* PA9 low  */
void cs_disable(void) { GPIOA->BSRR = (1U << 9);  }  /* PA9 high */
