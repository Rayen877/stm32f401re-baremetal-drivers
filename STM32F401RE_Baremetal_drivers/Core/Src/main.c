/*
 * STM32F401RE Nucleo - bare-metal drivers demo
 * Pick ONE demo below, build, flash.
 */
#include <stdio.h>
#include "delay.h"
#include "gpio.h"
#include "exti.h"
#include "timer.h"
#include "uart.h"
#include "adc.h"
#include "spi.h"
#include "i2c.h"

#define DEMO_GPIO      1   /* LD2 follows the B1 button          */
#define DEMO_EXTI      2   /* each press toggles LD2 (interrupt) */
#define DEMO_TIMER     3   /* TIM2 toggles LD2 every second      */
#define DEMO_UART      4   /* UART without DMA                   */
#define DEMO_UART_DMA  5   /* UART with DMA                      */
#define DEMO_ADC       6   /* ADC interrupt, value sent on UART  */
#define DEMO_SPI       7   /* SPI -> ESP32                       */
#define DEMO_I2C       8   /* I2C -> ESP32                       */

#define DEMO DEMO_I2C

#define ESP32_I2C_ADDR 0x42
#define SPI_FRAME_SIZE 32

#if DEMO == DEMO_GPIO

static void demo_run(void)
{
    gpio_led_init();
    gpio_button_init();
    while (1) {
        if (button_is_pressed()) led_on();
        else                     led_off();
    }
}

#elif DEMO == DEMO_EXTI

static void demo_run(void)
{
    gpio_led_init();
    exti_button_init();
    while (1) {
        if (exti_button_pressed()) {
            led_toggle();
            delay_ms(200);                 /* debounce */
            (void)exti_button_pressed();   /* drop bounces */
        }
    }
}

#elif DEMO == DEMO_TIMER

static void demo_run(void)
{
    tim2_output_compare();
    while (1) {
    }
}

#elif DEMO == DEMO_UART

static void demo_run(void)
{
    char msg[48];
    uint32_t count = 0;

    usart_tx_rx_init();
    while (1) {
        snprintf(msg, sizeof(msg), "Hello without DMA #%lu\r\n", (unsigned long)count++);
        uart_send_string(USART2, msg);
        delay_ms(1000);
    }
}

#elif DEMO == DEMO_UART_DMA

/* Called from the DMA interrupt: LD2 toggles on each completed transfer */
void uart_dma_tx_complete_callback(void)
{
    led_toggle();
}

static void demo_run(void)
{
    static char msg[48];   /* static: DMA reads it after the call returns */
    uint32_t count = 0;

    gpio_led_init();
    usart_tx_rx_init();
    usart2_dma_init();
    while (1) {
        if (!uart_dma_busy()) {
            snprintf(msg, sizeof(msg), "Hello with DMA #%lu\r\n", (unsigned long)count++);
            uart_send_string_dma(msg);
        }
        delay_ms(1000);
    }
}

#elif DEMO == DEMO_ADC

static void demo_run(void)
{
    char msg[48];

    usart_tx_rx_init();
    adc1_init();
    while (1) {
        adc1_start_conversion();
        delay_ms(500);
        if (adc1_data_ready()) {
            uint32_t raw = adc1_read();
            snprintf(msg, sizeof(msg), "ADC: %lu (%lu mV)\r\n",
                     (unsigned long)raw, (unsigned long)(raw * 3300U / 4095U));
            uart_send_string(USART2, msg);
        }
    }
}

#elif DEMO == DEMO_SPI

static void demo_run(void)
{
    char frame[SPI_FRAME_SIZE] = {0};
    uint32_t count = 0;

    spi_gpio_init();
    spi1_config();
    while (1) {
        snprintf(frame, sizeof(frame), "Hello ESP32 over SPI #%lu", (unsigned long)count++);
        cs_enable();
        spi_transmit((const uint8_t *)frame, SPI_FRAME_SIZE);
        cs_disable();
        delay_ms(1000);
    }
}

#elif DEMO == DEMO_I2C

static void demo_run(void)
{
    char msg[32];
    uint32_t count = 0;

    I2C1_init();
    while (1) {
        int len = snprintf(msg, sizeof(msg), "Hello over I2C #%lu", (unsigned long)count++);
        /* memory address 0x00, then the text */
        I2C1_write_multiple_bytes(ESP32_I2C_ADDR, 0x00, len, (const uint8_t *)msg);
        delay_ms(1000);
    }
}

#else
#error "Unknown DEMO value"
#endif

int main(void)
{
    demo_run();
    return 0;
}
