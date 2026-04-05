#ifndef WS2812B_H
#define WS2812B_H

#include "rcc.h" 
#include "gpio.h"


#define PULSE_BIT_0     4      // T0H = 0.35µs = ~4 cycles high
#define PULSE_BIT_1     11     // T1H = 0.9µs = ~11 cycles high


uint16_t WS2812_DIN = PIN('A', 8);

// declarations
static inline void ws2812_init(void);
void prepare_leds_flat(uint8_t *led_data, uint8_t num_leds);
void set_led_color(uint8_t led_index, uint8_t r, uint8_t g, uint8_t b);
void fill_all_leds(uint8_t r, uint8_t g, uint8_t b);
void clear_all_leds(void);
void display_leds(void);
void send_buffer(void);
void wait_and_stop(void);

static inline void ws2812_init(void){
    gpio_set_mode(WS2812_DIN, GPIO_MODE_AF);
    gpio_set_af(WS2812_DIN, 1);        // AF1 = TIM1_CH1
    gpio_set_speed(WS2812_DIN, 3);     // High speed
}

void prepare_leds_flat(uint8_t *led_data, uint8_t num_leds) {
    for(int led = 0; led < num_leds; led++) {
        uint8_t g = led_data[led * 3 + 0];
        uint8_t r = led_data[led * 3 + 1];
        uint8_t b = led_data[led * 3 + 2];

        uint8_t grb[3] = {g, r, b};

        for(int byte = 0; byte < 3; byte++) {
            for(int bit = 0; bit < 8; bit++) {
                int idx = (led * 24) + (byte * 8) + bit;
                dma_buffer[idx] = (grb[byte] & (0x80 >> bit)) ? PULSE_BIT_1 : PULSE_BIT_0;
            }
        }
    }

    int data_bits = num_leds * 24;
    for(int i = data_bits; i < (data_bits + 50); i++) {
        dma_buffer[i] = 0;
    }
}

// Update functions (call these whenever you want to change colors)
void set_led_color(uint8_t led_index, uint8_t r, uint8_t g, uint8_t b) {
    if(led_index < NUMBER_OF_LEDS) {
        led_pattern[led_index * 3 + 0] = g;
        led_pattern[led_index * 3 + 1] = r;
        led_pattern[led_index * 3 + 2] = b;
    }
}

void fill_all_leds(uint8_t r, uint8_t g, uint8_t b) {
    for(int i = 0; i < NUMBER_OF_LEDS; i++) {
        set_led_color(i, r, g, b);
    }
}

void clear_all_leds(void) {
    //memset(led_pattern, 0, NUMBER_OF_LEDS * 3);
   //flush led pattern array
   for(int i = 0; i < (NUMBER_OF_LEDS * 3); i++)
      led_pattern[i] = 0;
}

// Call this once when you want to display the current pattern
void display_leds(void) {
    prepare_leds_flat(led_pattern, NUMBER_OF_LEDS);
    send_buffer();
    wait_and_stop();
}

void send_buffer(void) {
    // Disable DMA channel
    DMA2_S1CR &= ~BIT(0);

    while(DMA2_S1CR & BIT(0));

    DMA2_S1M0AR = (uint32_t)dma_buffer;

    // Set number of data to transfer
    DMA2_S1NDTR = ((NUMBER_OF_LEDS * 24) + 50);

       // Clear any pending update event
    TIMER1_EGR = BIT(0);  // UG

    // Reset counter and enable timer
    TIMER1_CNT = 0;

    // Enable DMA channel
    DMA2_S1CR |= BIT(0);


    // Start timer
    TIMER1_CR1 |= BIT(0);
}

void wait_and_stop(void) {
    while (DMA2_S1NDTR > 0);
    
    // Stop timer
    TIMER1_CR1 &= ~BIT(0);
}


#endif