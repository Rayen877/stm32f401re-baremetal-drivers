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
