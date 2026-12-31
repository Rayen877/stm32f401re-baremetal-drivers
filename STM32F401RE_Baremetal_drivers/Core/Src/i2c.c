#include "i2c.h"


#define GPIOBEN (1U<<1)
#define I2C1EN (1U<<21)
#define CR1_PE (1U<<0)

#define SR2_BUSY (1U<<1)
#define CR1_START (1U<<8)
#define SR1_SB (1U<<0)
#define SR1_ADDR (1U<<1)
#define SR1_TXE (1U<<7)
#define CR1_ACK (1U <<10)
#define CR1_STOP (1U<<9)
#define SR1_RXNE (1U<<6)
#define SR1_BTF (1U<<2)


// PB8 SCL / PB9 SDA

void I2C1_init(void){

	RCC->AHB1ENR |= GPIOBEN;
	// 7ot PB8 & PB9 alternate f
	GPIOB->MODER &= ~(1U <<16);
	GPIOB->MODER |= (1U<<17);

	GPIOB->MODER &=~(1U<<18);
	GPIOB->MODER |= (1U<<19);
	//set PB8 & PB9 as AF4 (I2C)
	GPIOB->AFR[1] &=~(1<<0);
	GPIOB->AFR[1] &=~(1<<1);
	GPIOB->AFR[1] |=(1<<2);
	GPIOB->AFR[1] &=~(1<<3);

	GPIOB->AFR[1] &=~(1<<4);
	GPIOB->AFR[1] &=~(1<<5);
	GPIOB->AFR[1] |=(1<<6);
	GPIOB->AFR[1] &=~(1<<7);

	// PB8 & PB9 open drain outp
	GPIOB->OTYPER |= (1U<<8);
	GPIOB->OTYPER |= (1U<<9);
	//pull up PB8 & PB9
	GPIOB->PUPDR |=(1U<<16);
	GPIOB->PUPDR &=~(1U<<17);

	GPIOB->PUPDR |=(1U<<18);
	GPIOB->PUPDR &=~(1U<<19);
	//enable clock to I2C1
	RCC->APB1ENR |= I2C1EN;
	//enter reset mode
	I2C1->CR1 |= (1U<<15);
	//come out
	I2C1->CR1 &= ~(1U<<15);

	//set periph clk freq
	I2C1->CR2 = 16;          // APB1 = 16 MHz (HSI)
	//set standard mode ,100khz
	I2C1->CCR = 80;          // 16 MHz / (2 * 100 kHz)
	//set rise time
	I2C1->TRISE = 17;        // 1000 ns * 16 MHz + 1

	I2C1->CR1 |= CR1_PE;

}

void I2C1_read_byte(uint8_t slave_addr, uint8_t memory_addr, uint8_t* data) {

    // wait bus idle
    while(I2C1->SR2 & SR2_BUSY);

    // START
    I2C1->CR1 |= CR1_START;
    while(!(I2C1->SR1 & SR1_SB));

    // send slave address + write
    I2C1->DR = slave_addr << 1;
    while(!(I2C1->SR1 & SR1_ADDR));
    (void)I2C1->SR2; // clear ADDR

    // send memory address
    I2C1->DR = memory_addr;
    while(!(I2C1->SR1 & SR1_TXE));

    // RESTART
    I2C1->CR1 |= CR1_START;
    while(!(I2C1->SR1 & SR1_SB));

    // send slave address + read
    I2C1->DR = (slave_addr << 1) | 1;
    while(!(I2C1->SR1 & SR1_ADDR));

    // **disable ACK before clearing ADDR**
    I2C1->CR1 &= ~CR1_ACK;
    (void)I2C1->SR2; // clear ADDR

    I2C1->CR1 |= CR1_STOP;

    // wait for data
    while(!(I2C1->SR1 & SR1_RXNE));
    *data = I2C1->DR;
}

void I2C1_read_multiple_bytes(uint8_t slave_addr, uint8_t memory_addr, int n, uint8_t* data) {
    if (n <= 0) return;
    if (n == 1) {
        I2C1_read_byte(slave_addr, memory_addr, data);
        return;
    }

    while(I2C1->SR2 & SR2_BUSY);

    // START
    I2C1->CR1 |= CR1_START;
    while(!(I2C1->SR1 & SR1_SB));

    // send slave address + write
    I2C1->DR = slave_addr << 1;
    while(!(I2C1->SR1 & SR1_ADDR));
    (void)I2C1->SR2;

    // send memory address
    I2C1->DR = memory_addr;
    while(!(I2C1->SR1 & SR1_TXE));

    // RESTART
    I2C1->CR1 |= CR1_START;
    while(!(I2C1->SR1 & SR1_SB));

    // send slave address + read
    I2C1->DR = (slave_addr << 1) | 1;
    while(!(I2C1->SR1 & SR1_ADDR));

    // enable ACK for multi-byte, before clearing ADDR
    I2C1->CR1 |= CR1_ACK;
    (void)I2C1->SR2; // clear ADDR

    while(n > 0) {
        if(n == 1) {
            I2C1->CR1 &= ~CR1_ACK;
            I2C1->CR1 |= CR1_STOP;
            while(!(I2C1->SR1 & SR1_RXNE));
            *data++ = I2C1->DR;
            break;
        } else {
            while(!(I2C1->SR1 & SR1_RXNE));
            *data++ = I2C1->DR;
            n--;
        }
    }
}

void I2C1_write_multiple_bytes(uint8_t slave_addr,uint8_t memory_addr,int n,const uint8_t* data){
	//stana lin lbus yefre8
	while(I2C1->SR2 & SR2_BUSY);
	//start
	I2C1->CR1 |=CR1_START;
	//stana start flag
	while(!(I2C1->SR1 & SR1_SB));
	//ab3th slave addr + write
	I2C1->DR =slave_addr<<1;
	//stana addr flag
	while(!(I2C1->SR1 & SR1_ADDR));
	//clear addr flag
	(void)I2C1->SR2;

	//send memory addr
	I2C1->DR = memory_addr;
	for(int i=0; i<n;i++){
		//stana transmission
		while(!(I2C1->SR1 & SR1_TXE));
		//ab3th data
		I2C1->DR =*data++;

	}
	while(!(I2C1->SR1 & SR1_BTF));
	//stop
	I2C1->CR1 |=CR1_STOP;
}

