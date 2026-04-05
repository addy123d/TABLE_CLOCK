#include "includes/main.h"
#include "includes/gpio.h"
#include "includes/nvic_irq.h"
#include "includes/uart.h"
#include "includes/timer1.h"
#include "includes/dma.h"
#include "includes/ws2812b.h"
#include "includes/spi.h"
#include "includes/i2c.h"
#include "includes/DS3231.h"

#define DARK_THRESHOLD 100

struct flash
{
    volatile uint32_t FLASH_ACR;
    volatile uint32_t FLASH_KEYR;
    volatile uint32_t FLASH_OPTKEYR;
    volatile uint32_t FLASH_SR;
    volatile uint32_t FLASH_CR;
    volatile uint32_t FLASH_OPTCR;
};

#define FLASH ((struct flash *)(0x40023C00))

volatile uint32_t s_ticks;
volatile uint8_t data_byte, uart1_interrupt_flag;

uint16_t debounce_count = 0;
uint8_t current_state = 0;

void SysTick_Handler()
{
    s_ticks++; // this variable should increment after every millisecond
}

void USART1_IRQHandler()
{
    uint8_t received_data;

    if (UART1->SR & BIT(5))
    {
        received_data = (uint8_t)(UART1->DR & 0xFF);
        data_byte = received_data;
        uart1_interrupt_flag = 1; // set interrupt flag
    }
}

static inline void Systick_Init(uint32_t ticks)
{
    if (ticks - 1 > 0xFFFFFF)
        return; // Systick timer is 24 bit
    SYSTICK->LOAD = ticks - 1;
    SYSTICK->VALUE = 0;

    SYSTICK->CONTROL = BIT(2) | BIT(1) | BIT(0); // enable SYSTICK
    RCC->APB2ENR = BIT(14);                      // enable SYSCFGEN
}

bool timer_expired(uint32_t *expiration_time, uint32_t delay, uint32_t now)
{
    if (now + delay < *expiration_time)
    {
        *expiration_time = 0;
    }

    if (*expiration_time == 0)
    {
        *expiration_time = now + delay;
    }

    if (*expiration_time > now)
    {
        return false;
    }

    *expiration_time = ((now - *expiration_time) > delay) ? (now + delay) : (*expiration_time + delay);
    return true;
}

// Change system clock to 100Mhz
static inline void change_system_clock()
{
    FLASH->FLASH_ACR &= ~(0x00000017);
    FLASH->FLASH_ACR |= BIT(8);   // prefetch enable
    FLASH->FLASH_ACR |= (4 << 0); // enable 4 wait states latency, as we are trying to achieve 100Mhz

    // enable HSI
    RCC->CR |= BIT(0); // Internal high-speed clock enable

    gpio_write(PIN('C', 13), 1);
    while (!(RCC->CR & BIT(1)))
        ; // Internal high-speed clock ready flag
    gpio_write(PIN('C', 13), 0);

    // configure PLL
    // 1. PLL SRC
    RCC->PLLCFGR &= ~(BIT(22)); // HSI clock selected as PLL and PLLI2S clock entry

    // 2. M = 16
    RCC->PLLCFGR &= ~(BIT(0) | BIT(1) | BIT(2) | BIT(3) | BIT(4) | BIT(5));
    RCC->PLLCFGR |= (16 << 0); // Division factor for main PLL (PLL) input clock

    // 3. N = 200
    RCC->PLLCFGR &= ~(BIT(6) | BIT(7) | BIT(8) | BIT(9) | BIT(10) | BIT(11) | BIT(12) | BIT(13) | BIT(14));
    RCC->PLLCFGR |= (200 << 6); // main PLL multiplication factor for VCO

    // 4. P = 2
    RCC->PLLCFGR &= ~(BIT(16) | BIT(17));
    RCC->PLLCFGR |= (0 << 16); // main PLL division factor for main system clock

    // enable main PLL
    RCC->CR |= BIT(24);

    gpio_write(PIN('C', 13), 1);
    while (!(RCC->CR & BIT(25)))
        ; // Main PLL (PLL) clock ready flag
    gpio_write(PIN('C', 13), 0);

    // System clock switch
    RCC->CFGR &= ~(BIT(0) | BIT(1));
    RCC->CFGR |= (2 << 0); // PLL selected as system clock

    gpio_write(PIN('C', 13), 1);
    while ((RCC->CFGR & (3 << 2)) != (2 << 2))
        ;
    gpio_write(PIN('C', 13), 0);
}


void clearDisplay(void){
    gpio_write(display1_switch, 0); // assuming low to enable
    gpio_write(display2_switch, 0); // disable second
    gpio_write(display3_switch, 0); // disable third
    gpio_write(display4_switch, 0); // disable fourth
}

void display_handler(uint16_t value)
{

    // Display first digit
    spi_write_byte(SPI1, cs_pin, digits[value / 1000]);
    gpio_write(display1_switch, 1); // assuming low to enable
    gpio_write(display2_switch, 0); // disable second
    gpio_write(display3_switch, 0); // disable third
    gpio_write(display4_switch, 0); // disable fourth
    for (volatile uint32_t i = 0; i < MULTIPLEX_DELAY; i++)
        ; // short delay

    // Display second digit
    spi_write_byte(SPI1, cs_pin, digits[(value / 100) % 10]);
    gpio_write(display1_switch, 0); // disable first
    gpio_write(display2_switch, 1); // enable second
    gpio_write(display3_switch, 0); // disable third
    gpio_write(display4_switch, 0); // disable fourth
    for (volatile uint32_t i = 0; i < MULTIPLEX_DELAY; i++)
        ; // short delay

    // Display third digit
    spi_write_byte(SPI1, cs_pin, digits[(value / 10) % 10]);
    gpio_write(display1_switch, 0); // disable first
    gpio_write(display2_switch, 0); // disable second
    gpio_write(display3_switch, 1); // enable third
    gpio_write(display4_switch, 0); // disable fourth
    for (volatile uint32_t i = 0; i < MULTIPLEX_DELAY; i++)
        ; // short delay

    // Display fourth digit
    spi_write_byte(SPI1, cs_pin, digits[value % 10]);
    gpio_write(display1_switch, 0); // disable first
    gpio_write(display2_switch, 0); // disable second
    gpio_write(display3_switch, 0); // disable third
    gpio_write(display4_switch, 1); // enable fourth
    for (volatile uint32_t i = 0; i < MULTIPLEX_DELAY; i++)
        ; // short delay
}

uint16_t runCounter(void)
{
    static uint16_t counter = 0;
    static uint32_t increment_timer = 0;

    increment_timer = increment_timer + 1;

    if (increment_timer >= 100)
    {
        counter++;
        increment_timer = 0;
    }

    if (counter > 9999)
        counter = 0;

    return counter;
}

uint16_t calculateTime(void)
{
    uint16_t time = 0;
    uint8_t hour_in_bcd = i2c_read(DS3231_SLAVE_ADDR, DS3231_HOURS_REG_ADDR);
    uint16_t hour_in_decimal = ((hour_in_bcd >> 4) * 10) + (hour_in_bcd & 0x0F);

    uint8_t minutes_in_bcd = i2c_read(DS3231_SLAVE_ADDR, DS3231_MINUTES_REG_ADDR);
    uint16_t minutes_in_decimal = ((minutes_in_bcd >> 4) * 10) + (minutes_in_bcd & 0x0F);

    time = ((hour_in_decimal / 10) * 1000) + ((hour_in_decimal % 10) * 100) + ((minutes_in_decimal / 10) * 10) + (minutes_in_decimal % 10);

    return time;
}


void sampleLDR(uint8_t *sw){
  uint8_t ldr_state = gpio_read(ldr_detection);

  if(ldr_state == current_state){
    if(debounce_count < DARK_THRESHOLD){
        debounce_count = debounce_count + 1;
    }

    if(debounce_count == DARK_THRESHOLD){
        *sw = ldr_state ? 1 : 0;
    }
  }else{
    debounce_count = 0;
  }

  current_state = ldr_state;
}

int main(void)
{
    change_system_clock(); // change system clock to 100Mhz

    // Init Systick Handler
    Systick_Init(FREQ / 1000); // to create 1ms delay
    UART_Init(UART1, 9600);
    spi_init(SPI1);
    i2c_master_init();
    gpio_init();

    for (volatile uint32_t i = 0; i < 10000000; i++)
        ;

    uint32_t timer = 0; // if i leave this uninitialised, then it will have some garbage value


    // initialise ws2812 led pin
    ws2812_init();

    // initialise timer 1 channel in pwm mode
    init_tim1_pwm();

    // initialise DMA
    init_dma();

    clear_all_leds();
    fill_all_leds(0, 0, 10);
    display_leds();

    // clear all segments first
    spi_write_byte(SPI1, cs_pin, 0x00);

    gpio_write(onboard_led, 1);

#ifdef DEBUG
    uint8_t seconds = i2c_read(0x68, 0x00);
    uint8_t minutes = i2c_read(0x68, 0x01);
    uint8_t hours = i2c_read(0x68, 0x02);

    uart_write_byte(UART1, hours);
    uart_write_byte(UART1, minutes);
    uart_write_byte(UART1, seconds);
#endif

    uint16_t time_in_decimal = 0;
    uint8_t night_switch = 0; // by default night switch will be off

    time_in_decimal = calculateTime();
    display_handler(time_in_decimal); // display time initially

    // if (time_in_decimal >= 2200 || time_in_decimal < 700){
    //     night_switch = 1; // initialise night switch at startup
    //     clearDisplay();
    // }

    uint8_t night_state = gpio_read(ldr_detection);

    if(ldr_detection){
        night_switch = 1;
        clearDisplay();
    }

    while (1)
    {
        if (timer_expired(&timer, 1000, s_ticks)) //  execeute calculate Time procedure every 1000ms(1s)
        {
            time_in_decimal = calculateTime();
        }

        sampleLDR(&night_switch);

        if (night_switch){ /* if it's night time, switch off display operations */
            clearDisplay();
            continue;
        }

        display_handler(time_in_decimal); // only function to exist in superloop
    }

    return 0;
}

// Startup code
__attribute__((naked, noreturn)) void _reset(void)
{
    // memset .bss to zero, and copy .data section to RAM region
    extern long _sbss, _ebss, _sdata, _edata, _sidata;
    for (long *dst = &_sbss; dst < &_ebss; dst++)
        *dst = 0;
    for (long *dst = &_sdata, *src = &_sidata; dst < &_edata;)
        *dst++ = *src++;

    main(); // Call main()
    for (;;)
        (void)0; // Infinite loop in the case if main() returns
}

extern void _estack(void); // Defined in link.ld

// 16 standard and 86 STM32-specific handlers
__attribute__((section(".vectors"))) void (*const tab[16 + 86])(void) = {
    _estack,          // 0
    _reset,           // 1
    0,                // 2
    0,                // 3
    0,                // 4
    0,                // 5
    0,                // 6
    0,                // 7
    0,                // 8
    0,                // 9
    0,                // 10
    0,                // 11
    0,                // 12
    0,                // 13
    0,                // 14
    SysTick_Handler,  // 15
    0,                // 0 Window WatchDog
    0,                // 1 PVD through EXTI Line detection
    0,                // 2
    0,                // 3
    0,                // 4
    0,                // 5
    0,                // 6
    0,                // 7
    0,                // 8
    0,                // 9
    0,                // 10
    0,                // 11
    0,                // 12
    0,                // 13
    0,                // 14
    0,                // 15
    0,                // 16
    0,                // 17
    0,                // 18
    0,                // 19
    0,                // 20
    0,                // 21
    0,                // 22
    0,                // 23
    0,                // 24
    0,                // 25
    0,                // 26
    0,                // 27
    0,                // 28
    0,                // 29
    0,                // 30
    0,                // 31
    0,                // 32
    0,                // 33
    0,                // 34
    0,                // 35
    0,                // 36
    USART1_IRQHandler // 37 USART1
};
