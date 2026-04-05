#ifndef MAIN_H
#define MAIN_H

#include <inttypes.h>
#include <stdbool.h>

/*
        a
       ___
   f |     | b
       ___
        g
   e |     | c
       ___
        d

    bit 0 - dp
    bit 1 - c
    bit 2 - d
    bit 3 - e
    bit 4 - b
    bit 5 - a
    bit 6 - f
    bit 7 - g

    value -  7 (g) | 6 (f) | 5 (a) | 4 (b) | 3 (e) | 2 (d) | 1 (c) | 0 (dp)  HEX
      0      0       1       1       1       1       1       1       0       0x7E
      1      0       0       0       1       0       0       1       0       0x12
      2      1       0       1       1       1       1       0       0       0xBC
      3      1       0       1       1       0       1       1       0       0xB6
      4      1       1       0       1       0       0       1       0       0xD2
      5      1       1       1       0       0       1       1       0       0xE6
      6      1       1       1       0       1       1       1       0       0xEE
      7      0       0       1       1       0       0       1       0       0x32
      8      1       1       1       1       1       1       1       0       0xFE
      9      1       1       1       1       0       0       1       0       0xF2
 */

uint8_t digits[10] = {
                      0x7E,
                      0x12,
                      0xBC,
                      0xB6,
                      0xD2,
                      0xE6,
                      0xEE,
                      0x32,
                      0xFE,
                      0xF2
};


struct systick{
   volatile uint32_t CONTROL;
   volatile uint32_t LOAD;
   volatile uint32_t VALUE;
   volatile uint32_t CALIB;
};

#define BIT(x) (1UL << (x))
///to read regarding systick timer for cortex m4, refer this link: https://www.google.com/url?sa=t&source=web&rct=j&opi=89978449&url=https://www.st.com/resource/en/programming_manual/pm0214-stm32-cortexm4-mcus-and-mpus-programming-manual-stmicroelectronics.pdf&ved=2ahUKEwiA6Oy11J-IAxUt8DgGHUWVHlAQFnoECBkQAQ&usg=AOvVaw0Wm2Kvb6UMOUO7rWx3Zup9
#define SYSTICK ((struct systick *) 0xE000E010)

#define FREQ 16000000
#define MULTIPLEX_DELAY 30000

#define NUMBER_OF_LEDS 12
uint16_t dma_buffer[(NUMBER_OF_LEDS * 24) + 50];
uint8_t led_pattern[NUMBER_OF_LEDS * 3] = {0, 0, 100, //1
                                                  0, 100, 0, //2
                                                  15, 0, 0, //3
                                                  0, 35, 15}; //4


// Enum values are per datasheet: 0, 1, 2, 3
enum { GPIO_MODE_INPUT, GPIO_MODE_OUTPUT, GPIO_MODE_AF, GPIO_MODE_ANALOG };


static inline void spin(volatile uint32_t count) {
  while (count--) asm("nop");
}

#endif