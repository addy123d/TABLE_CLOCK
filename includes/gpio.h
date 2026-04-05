#ifndef GPIO_H
#define GPIO_H

#include "rcc.h"

// registers
struct gpio{
	volatile uint32_t MODER;
  	volatile uint32_t OTYPER;
	volatile uint32_t OSPEEDR;
	volatile uint32_t PUPDR;
	volatile uint32_t IDR;
	volatile uint32_t ODR;
	volatile uint32_t BSRR;
	volatile uint32_t LCKR;
	volatile uint32_t AFR[2];
};



// register mapping
#define GPIO(bank) ((struct gpio *) (0x40020000 + 0x400 * (bank)))
#define PIN(bank, num) (((bank - 'A') << 8) | (num))
#define PINNO(pin) (pin & 255) //extract pin number 9 from B9
#define PINBANK(pin) (pin >> 8)


typedef enum{
  GPIO_LOW_SPEED,
  GPIO_MEDIUM_SPEED,
  GPIO_FAST_SPEED,
  GPIO_HIGH_SPEED
} gpio_speed;


// pins
#define onboard_led      PIN('C', 13)
#define cs_pin           PIN('A', 3)
#define display1_switch  PIN('C', 14)
#define display2_switch  PIN('B', 3)
#define display3_switch  PIN('B', 4)
#define display4_switch  PIN('B', 5)
#define ldr_detection    PIN('B', 12)

// declarations
static inline void gpio_set_mode(uint16_t pin, uint8_t mode);
static inline void gpio_set_speed(uint16_t pin, uint8_t speed);
static inline void gpio_write(uint16_t pin, bool value);
static inline bool gpio_read(uint16_t pin);
static inline void gpio_set_af(uint16_t pin, uint8_t af_number);


// api definition

static inline void gpio_set_mode(uint16_t pin, uint8_t mode){
	struct gpio *gpio = GPIO(PINBANK(pin));
	RCC->AHB1ENR |= BIT(PINBANK(pin));

	uint8_t n = PINNO(pin);
	gpio->MODER &= ~(3U << (n * 2));
	gpio->MODER |= (mode & 3) << (n * 2);
}

static inline void gpio_set_speed(uint16_t pin, uint8_t speed){
        struct gpio *gpio = GPIO(PINBANK(pin));

        uint8_t n = PINNO(pin);

        gpio->OSPEEDR &= ~(3U << (n * 2));
        gpio->OSPEEDR |= (speed & 3) << (n * 2);

}

static inline void gpio_write(uint16_t pin, bool value){
	struct gpio *gpio = GPIO(PINBANK(pin));
        gpio->BSRR = BIT(PINNO(pin)) << (value ? 0 : 16);
}

static inline bool gpio_read(uint16_t pin){
        struct gpio *gpio = GPIO(PINBANK(pin));
        uint16_t pin_number = PINNO(pin);

        return (gpio->IDR & BIT(pin_number));
}

//For alternate function, refer pg no 161 of STM32F411CEU6 reference manual
static inline void gpio_set_af(uint16_t pin, uint8_t af_number){
	struct gpio *gpio = GPIO(PINBANK(pin));
        int pin_number = PINNO(pin);

	//Note:
	//pin_number >> 3 is equivalent to (pin_number / 8)
	//pin_number & 7 is equivalent to (pin_number % 8)

	gpio->AFR[pin_number>>3] &= ~(15UL << ((pin_number & 7)*4));
	gpio->AFR[pin_number>>3] |= ((uint32_t) af_number << ((pin_number & 7)*4));
}

static void gpio_init(void){
	gpio_set_mode(onboard_led, GPIO_MODE_OUTPUT);              // led attached on dev board
    gpio_set_mode(cs_pin, GPIO_MODE_OUTPUT);           // latch pin on sn74hc595n shift register

    gpio_set_mode(display1_switch, GPIO_MODE_OUTPUT);  // common anode trigger for display 1
    gpio_set_mode(display2_switch, GPIO_MODE_OUTPUT);  // common anode trigger for display 2
    gpio_set_mode(display3_switch, GPIO_MODE_OUTPUT);  // common anode trigger for display 3
    gpio_set_mode(display4_switch, GPIO_MODE_OUTPUT);  // common anode trigger for display 4

	gpio_set_mode(ldr_detection, GPIO_MODE_INPUT);     // detects brightness

    gpio_write(cs_pin, 1);
}


#endif