



# STM32F401RE Bare-Metal Drivers

Register-level drivers for the NUCLEO-F401RE, written with CMSIS headers only (no HAL, no LL).
Each peripheral has its own `.c/.h` pair, and `main.c` selects which demo to run.
An ESP32 is used as a receiver to check the SPI communication from a PC.

**Drivers:** GPIO, EXTI, Timer (output compare), UART (polling and DMA), ADC (interrupt), SPI, I2C

## Architecture

```mermaid
flowchart TD
    main["main.c (demo selector)"] --> drivers["Drivers: gpio, exti, timer, uart, adc, spi, i2c, delay"]
    drivers --> cmsis["CMSIS register definitions"]
    cmsis --> hw["STM32F401RE, HSI 16 MHz"]
    hw -- "USART2 (ST-Link USB)" --> pc["PC terminal (PuTTY)"]
    hw -- SPI1 --> esp["ESP32 bridge"]
    esp -- USB --> pc
```

The drivers don't depend on `main.c`. Interrupt handlers live in the driver that owns the peripheral,
and only set a flag or call a short callback:

| Interrupt | File | Role |
|---|---|---|
| `EXTI15_10_IRQHandler` | `exti.c` | button press flag |
| `DMA1_Stream6_IRQHandler` | `uart.c` | end of UART transmission, calls a weak callback |
| `ADC_IRQHandler` | `adc.c` | stores the converted value |
| `SPI1_IRQHandler` | `spi.c` | optional reception into a ring buffer |

## Files

```
├── Inc/                 driver headers
├── Src/
│   ├── main.c           demo selection
│   ├── delay.c          SysTick blocking delay
│   ├── gpio.c           LED and button
│   ├── exti.c           button interrupt
│   ├── timer.c          TIM2 output compare
│   ├── uart.c           USART2, polling and DMA
│   ├── adc.c            ADC1 channel 0
│   ├── spi.c            SPI1 master
│   └── i2c.c            I2C1 master
├── esp32/esp32_bridge/  Arduino sketch for the ESP32
└── docs/images/         demo photos
```

## Drivers

| Driver | Pins | Main functions |
|---|---|---|
| GPIO | PA5 (LD2), PC13 (B1) | `gpio_led_init`, `gpio_button_init`, `led_on/off/toggle`, `button_is_pressed` |
| EXTI | PC13 | `exti_button_init`, `exti_button_pressed` |
| Timer | PA5 (TIM2_CH1) | `tim2_output_compare` |
| UART | PA2 TX, PA3 RX, 115200 8N1 | `usart_tx_rx_init`, `uart_send_string`, `usart2_dma_init`, `uart_send_string_dma` |
| ADC | PA0 (A0), 12-bit | `adc1_init`, `adc1_start_conversion`, `adc1_data_ready`, `adc1_read` |
| SPI | PB3 SCK, PB4 MISO, PB5 MOSI, PA9 CS, 1 MHz, mode 3 | `spi_gpio_init`, `spi1_config`, `spi_transmit`, `spi_transfer_recieve` |
| I2C | PB8 SCL, PB9 SDA, 100 kHz | `I2C1_init`, `I2C1_write_multiple_bytes`, `I2C1_read_byte` |

## Try it yourself

**Hardware:** NUCLEO-F401RE, USB cable. For the ADC, a potentiometer. For SPI, an ESP32 DevKit and jumper wires.

**Software:** STM32CubeIDE, PuTTY (or any serial terminal), Arduino IDE with the ESP32 board package.

1. Create an **Empty** STM32 project for NUCLEO-F401RE in STM32CubeIDE.
2. Add the CMSIS headers (from STM32CubeF4) to the include paths and define `STM32F401xE`.
3. Copy `Inc/` and `Src/` into the project, replacing the generated `main.c`.
4. In `main.c`, choose a demo, then build and flash:

```c
#define DEMO DEMO_GPIO   /* GPIO, EXTI, TIMER, UART, UART_DMA, ADC, SPI */
```

For UART and ADC demos, open the **ST-Link Virtual COM Port** at 115200 baud.

An I2C driver and `DEMO_I2C` are also included, but that demo is not validated yet.

## Demos

### GPIO
LD2 stays on while B1 is held.
https://github.com/user-attachments/assets/ebcbe719-a995-4edb-9916-8985ff82e870

### EXTI
Each press on B1 toggles LD2, using an interrupt.



https://github.com/user-attachments/assets/2e5d630a-c05e-46b8-a623-1a1510dd5fa8



### Timer
TIM2 toggles LD2 every second in hardware.



https://github.com/user-attachments/assets/39fc2c0d-c033-4445-a658-eb5fcc1f1a8f



### UART (polling)
A counter message is sent every second.

![UART demo](docs/images/uart.png)

### UART with DMA
Same, sent by DMA. LD2 toggles after each completed transfer.

![UART DMA demo](docs/images/uart_dma.png)

### ADC
Connect a potentiometer between 3V3 and GND, wiper on A0. The raw value and millivolts are printed every 500 ms.

![ADC demo](docs/images/adc.png)

### I2C with ESP32
The Nucleo sends a counter message to the ESP32 (address `0x42`) every second.

| Nucleo | ESP32 |
|---|---|
| PB8 (D15) | GPIO22 (SCL) |
| PB9 (D14) | GPIO21 (SDA) |
| GND | GND |

Flash the ESP32 sketch, start the ESP32, then reset the Nucleo. Open the ESP32's COM port at 115200 baud.
Add 4.7 kΩ pull-ups to 3.3 V if the bus is unreliable.

![I2C demo](docs/images/i2c.png)

### SPI with ESP32

| Nucleo | ESP32 |
|---|---|
| PB3 (D3) | GPIO18 (SCK) |
| PB4 (D5) | GPIO19 (MISO) |
| PB5 (D4) | GPIO23 (MOSI) |
| PA9 (D8) | GPIO5 (CS) |
| GND | GND |

Flash the sketch below ("ESP32 Dev Module"), then open the **ESP32's** COM port at 115200 baud.

![SPI demo](docs/images/spi.png)

## ESP32 code

`esp32_bridge.ino`. It listens on SPI, I2C and UART (GPIO16) and prints what it receives over USB.

<details>
<summary>Show the sketch</summary>

```cpp
/*
 * ESP32 (classic DevKit) bridge: receives UART, I2C and SPI from the Nucleo
 * and prints everything to the PC over USB (PuTTY, 115200 baud).
 */
#include <Wire.h>
#include <driver/spi_slave.h>

#define UART_RX   16
#define I2C_SDA   21
#define I2C_SCL   22
#define I2C_ADDR  0x42
#define SPI_SCK   18
#define SPI_MISO  19
#define SPI_MOSI  23
#define SPI_CS    5
#define SPI_SIZE  32

/* I2C */
static char i2cBuf[64];
static volatile bool i2cReady = false;

void onI2CReceive(int n) {
  int i = 0;
  if (Wire.available()) Wire.read();          // skip the memory address byte
  while (Wire.available()) {
    char c = Wire.read();
    if (!i2cReady && i < (int)sizeof(i2cBuf) - 1) i2cBuf[i++] = c;
  }
  if (!i2cReady && i > 0) {
    i2cBuf[i] = '\0';
    i2cReady = true;
  }
}

/* SPI */
static uint8_t spiRx[SPI_SIZE] __attribute__((aligned(4)));
static spi_slave_transaction_t spiTrans;

void spiQueue() {
  memset(spiRx, 0, sizeof(spiRx));
  memset(&spiTrans, 0, sizeof(spiTrans));
  spiTrans.length = SPI_SIZE * 8;
  spiTrans.rx_buffer = spiRx;
  spi_slave_queue_trans(SPI3_HOST, &spiTrans, 0);
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, UART_RX, -1);

  Wire.onReceive(onI2CReceive);
  Wire.begin((uint8_t)I2C_ADDR, I2C_SDA, I2C_SCL, 100000);

  spi_bus_config_t bus = {};
  bus.mosi_io_num = SPI_MOSI;
  bus.miso_io_num = SPI_MISO;
  bus.sclk_io_num = SPI_SCK;
  bus.quadwp_io_num = -1;
  bus.quadhd_io_num = -1;

  spi_slave_interface_config_t slv = {};
  slv.spics_io_num = SPI_CS;
  slv.queue_size = 1;
  slv.mode = 3;

  pinMode(SPI_CS, INPUT_PULLUP);
  spi_slave_initialize(SPI3_HOST, &bus, &slv, SPI_DMA_DISABLED);
  spiQueue();

  Serial.println("ESP32 bridge ready");
}

void loop() {
  static String line;
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') {
      Serial.print("[UART] " + line + "\r\n");
      line = "";
    } else if (c != '\r' && line.length() < 120) {
      line += c;
    }
  }

  if (i2cReady) {
    Serial.printf("[I2C]  %s\r\n", i2cBuf);
    i2cReady = false;
  }

  spi_slave_transaction_t *done;
  if (spi_slave_get_trans_result(SPI3_HOST, &done, 0) == ESP_OK) {
    spiRx[SPI_SIZE - 1] = '\0';
    Serial.printf("[SPI]  %s\r\n", (char *)spiRx);
    spiQueue();
  }
}
```

</details>
