#ifndef SPI_H
#define SPI_H

#include "gpio.h"
#include "rcc.h"

struct spi{
   volatile uint32_t SPI_CR1;
   volatile uint32_t SPI_CR2;
   volatile uint32_t SPI_SR;
   volatile uint32_t SPI_DR;
   volatile uint32_t SPI_CRCPR;
   volatile uint32_t SPI_RXCRCR;
   volatile uint32_t SPI_TXCRCR;
   volatile uint32_t SPI_I2SCFGR;
   volatile uint32_t SPI_I2SPR;
};

#define SPI1  ((struct spi *) 0x40013000)

static inline void spi_init(struct spi *spi){
       uint8_t af_number = 5;
       uint16_t mosi = 0;  //master output slave input
       uint16_t miso = 0;  //master input slave output
       uint16_t sclk = 0;  //serial clock

       if(spi == SPI1){
         mosi = PIN('A', 7);
         miso = PIN('A', 6);
         sclk = PIN('A', 5);

         RCC->APB2ENR |= BIT(12); //enable clock for SPI1
       }

       gpio_set_mode(mosi, GPIO_MODE_AF);
       gpio_set_speed(mosi, GPIO_HIGH_SPEED);
       gpio_set_af(mosi, af_number);

       gpio_set_mode(miso, GPIO_MODE_AF);
       gpio_set_speed(miso, GPIO_HIGH_SPEED);
       gpio_set_af(miso, af_number);

       gpio_set_mode(sclk, GPIO_MODE_AF);
       gpio_set_speed(sclk, GPIO_HIGH_SPEED);
       gpio_set_af(sclk, af_number);

       //set baud rate to fPCLK/4
       spi->SPI_CR1 &= ~BIT(3);
       spi->SPI_CR1 |= BIT(4);
       spi->SPI_CR1 &= ~BIT(5);

      //8/16 bit mode - DFF is bit 11
      spi->SPI_CR1 &= ~BIT(11); // 1- 16 bit mode
      spi->SPI_CR1 |= BIT(15);
      spi->SPI_CR1 |= BIT(14);
      spi->SPI_CR1 |= BIT(2); //master configuration
      spi->SPI_CR1 |= BIT(7);

      spi->SPI_CR1 |= BIT(1); //clock polarity - CPOL bit 1
      spi->SPI_CR1 |= BIT(0); //clock phase - CPHA bit 0

      //software slave management
      spi->SPI_CR1 |= BIT(9);

      //internal slave select
      spi->SPI_CR1 |= BIT(8);
      spi->SPI_CR2 &= ~BIT(4);

      //enable spi
      spi->SPI_CR1 |= BIT(6);

}

static inline void spi_write_byte(struct spi *spi, uint16_t latch_pin, uint8_t data){
       uint8_t frame = 0;
          gpio_write(cs_pin, 0);
          spin(100);
       	  frame = data;
       	  spi->SPI_DR = frame;
       	  while(spi->SPI_SR & BIT(1) == 0);

          spin(100);
          gpio_write(cs_pin, 1);
}

#endif