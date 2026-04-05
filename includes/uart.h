#ifndef UART_H
#define UART_H

#include "main.h"
#include "gpio.h"
#include "rcc.h"

// registers
struct uart{
   volatile uint32_t SR;
   volatile uint32_t DR;
   volatile uint32_t BRR;
   volatile uint32_t CR1;
   volatile uint32_t CR2;
   volatile uint32_t CR3;
   volatile uint32_t GTPR;
};


// register mapping
#define UART1 ((struct uart *) 0x40011000)
#define UART2 ((struct uart *) 0x40004400)
#define UART6 ((struct uart *) 0x40011400)

// api definition
static inline void UART_Init(struct uart *uart, uint32_t baud){
	uint8_t af = 7;		// alternate function
	uint16_t rx = 0;
	uint16_t tx = 0;

	//for RCC Registers -> Pg No 120 and 121 of reference manual
	if(uart == UART1){
	  RCC->APB2ENR |= BIT(4);
	  tx = PIN('A', 9);
	  rx = PIN('A', 10);
	}

	if(uart == UART2){
	  RCC->APB1ENR |= BIT(17);
	  tx = PIN('A', 2);
	  rx = PIN('A', 3);
	}

	if(uart == UART6){
	  RCC->APB2ENR |= BIT(5);
	  tx = PIN('A', 11);
	  rx = PIN('A', 12);
	}

	gpio_set_mode(tx, GPIO_MODE_AF);
	gpio_set_af(tx, af);

	gpio_set_mode(rx, GPIO_MODE_AF);
	gpio_set_af(rx, af);

	//uart->CR1 = 0; //first reset register
	// uart->BRR = 0x683; //9600 baud rate, with 16Mhz clock
	uart->BRR = 0x28B0; //9600 baud, with 100Mhz clock
	uart->CR1 |= BIT(13) | BIT(5) | BIT(3) | BIT(2);

	nvic_irq_enable(NVIC_USART1);
    nvic_irq_set_priority(NVIC_USART1, 3);

}

static inline void uart_write_byte(struct uart *uart, uint8_t byte) {
  uart->DR = byte;
  while ((uart->SR & BIT(7)) == 0) spin(1);
}

static inline bool uart_read_ready(struct uart *uart, uint8_t byte){
 return (uart->SR & BIT(5));
}

static inline uint8_t uart_read_byte(struct uart *uart){
 return (uint8_t)(uart->DR & 0xFF);
}

static inline void uart_write_str(struct uart *uart, const uint8_t *str){
    while(*str != '\0'){
		uart_write_byte(uart, *str);
		str = str + 1;
	}
}


#endif