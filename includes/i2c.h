#ifndef I2C_H
#define I2C_H

#include "main.h"
#include "gpio.h"
#include "rcc.h"

// registers
struct i2c{
   volatile uint32_t I2C_CR1;
   volatile uint32_t I2C_CR2;
   volatile uint32_t I2C_OAR1;
   volatile uint32_t I2C_OAR2;
   volatile uint32_t I2C_DR;
   volatile uint32_t I2C_SR1;
   volatile uint32_t I2C_SR2;
   volatile uint32_t I2C_CCR;
   volatile uint32_t I2C_TRISE;
   volatile uint32_t I2C_FLTR;
};

// mapping
#define I2C1  ((struct i2c *) 0x40005400)
#define GPIOB_OTYPER (*((volatile uint32_t *)(0x40020400 + 0x04)))

void i2c_master_init(void) {
    // Enable clocks
    RCC->APB1ENR |= BIT(21);  // I2C1 clock
    RCC->AHB1ENR |= BIT(1);    // GPIOB clock

    // Get GPIOB pointer
    struct gpio *gpiob = GPIO(1);


    // Configure PB8=SCL, PB9=SDA as AF6 (I2C1)
    gpio_set_mode(PIN('B', 6), GPIO_MODE_AF);
    gpio_set_af(PIN('B', 6), 4);  //SCL
    gpio_set_mode(PIN('B', 7), GPIO_MODE_AF);
    gpio_set_af(PIN('B', 7), 4);  //SDA

    gpio_set_speed(PIN('B', 6), GPIO_HIGH_SPEED);
    gpio_set_speed(PIN('B', 7), GPIO_HIGH_SPEED);
        // Set to open-drain (CRITICAL!)
    gpiob->OTYPER |= (1 << 6) | (1 << 7);

    // Enable internal pull-ups
    gpiob->PUPDR &= ~((3 << 12) | (3 << 14));
    gpiob->PUPDR |= (1 << 12) | (1 << 14);

    // Disable I2C
    I2C1->I2C_CR1 |= BIT(15); //i2c under reset
    I2C1->I2C_CR1 = 0;

    I2C1->I2C_CR2 |= (10 << 0); // 10Mhz periph clock
    I2C1->I2C_CCR |= (50 << 0);

    I2C1->I2C_TRISE |= (11 << 0); // program TRISE to 11 for 100khz
    // set own address to 00 - not really used in master mode
    I2C1->I2C_OAR1 |= (0x00 << 1);
    I2C1->I2C_OAR1 |= (1 << 14); // bit 14 should be kept at 1 according to the datasheet

    // Enable I2C
    I2C1->I2C_CR1 = BIT(0);  // PE
}

static inline void __i2c_start() {
    I2C1->I2C_CR1 |= BIT(8);
    while(!(I2C1->I2C_SR1 & BIT(0)));
}

static inline void __i2c_stop() {
    I2C1->I2C_CR1 |= BIT(9);
    while(!(I2C1->I2C_SR2 & BIT(1)));
}

void i2c_write(uint8_t slave_addr, uint8_t regaddr, uint8_t data) {
    // send start condition
    __i2c_start();

    // send chipaddr in write mode
    // wait until address is sent
    I2C1->I2C_DR = (slave_addr << 1);
    while (!(I2C1->I2C_SR1 & BIT(1)));
    // dummy read to clear flags
    (void)I2C1->I2C_SR2; // clear addr condition

    // send MAP byte with auto increment off
    // wait until byte transfer complete (BTF)
    I2C1->I2C_DR = regaddr;
    while (!(I2C1->I2C_SR1 & BIT(2)));

    // send data
    // wait until byte transfer complete
    I2C1->I2C_DR = data;
    while (!(I2C1->I2C_SR1 & BIT(2)));

    // send stop condition
    __i2c_stop();
}

uint8_t i2c_read(uint8_t slave_addr, uint8_t regaddr) {
    uint8_t reg;

    gpio_write(PIN('C', 13), 0);
    // send start condition
    __i2c_start();
    //gpio_write(PIN('C', 13), 1);

    // send chipaddr in write mode
    // wait until address is sent
    I2C1->I2C_DR = slave_addr << 1;
    while (!(I2C1->I2C_SR1 & BIT(1)));
    gpio_write(PIN('C', 13), 1);

    // dummy read to clear flags
    (void)I2C1->I2C_SR2; // clear addr condition

    // send MAP byte with auto increment off
    // wait until byte transfer complete (BTF)
    I2C1->I2C_DR = regaddr;
    while (!(I2C1->I2C_SR1 & BIT(2)));

    // restart transmission by sending stop & start
    __i2c_stop();
    __i2c_start();

    // send chipaddr in read mode. LSB is 1
    // wait until address is sent
    I2C1->I2C_DR = (slave_addr << 1) | 0x01; // read
    while (!(I2C1->I2C_SR1 & BIT(1)));
    // dummy read to clear flags
    (void)I2C1->I2C_SR2; // clear addr condition

    // wait until receive buffer is not empty
    while (!(I2C1->I2C_SR1 & BIT(6)));
    // read content
    reg = (uint8_t)I2C1->I2C_DR;

    // send stop condition
    __i2c_stop();

    return reg;
}

#endif