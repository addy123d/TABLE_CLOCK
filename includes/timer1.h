#ifndef TIM1_CH1
#define TIM1_CH1

#include "rcc.h"

// registers
#define TIMER1_BASE  (0x40010000)
#define TIMER1_CR1   (*((volatile uint32_t *) (TIMER1_BASE + 0x00)))
#define TIMER1_CR2   (*((volatile uint32_t *) (TIMER1_BASE + 0x04)))
#define TIMER1_SMCR  (*((volatile uint32_t *) (TIMER1_BASE + 0x08)))
#define TIMER1_DIER  (*((volatile uint32_t *) (TIMER1_BASE + 0x0C)))
#define TIMER1_SR    (*((volatile uint32_t *) (TIMER1_BASE + 0x10)))
#define TIMER1_EGR   (*((volatile uint32_t *) (TIMER1_BASE + 0x14)))
#define TIMER1_CCMR1 (*((volatile uint32_t *) (TIMER1_BASE + 0x18)))
#define TIMER1_CCMR2 (*((volatile uint32_t *) (TIMER1_BASE + 0x1C)))
#define TIMER1_CCER  (*((volatile uint32_t *) (TIMER1_BASE + 0x20)))
#define TIMER1_CNT   (*((volatile uint32_t *) (TIMER1_BASE + 0x24)))
#define TIMER1_PSC   (*((volatile uint32_t *) (TIMER1_BASE + 0x28)))
#define TIMER1_ARR   (*((volatile uint32_t *) (TIMER1_BASE + 0x2C)))
#define TIMER1_RCR   (*((volatile uint32_t *) (TIMER1_BASE + 0x30)))
#define TIMER1_CCR1  (*((volatile uint32_t *) (TIMER1_BASE + 0x34)))
#define TIMER1_CCR2   (*((volatile uint32_t *) (TIMER1_BASE + 0x38)))
#define TIMER1_CCR3   (*((volatile uint32_t *) (TIMER1_BASE + 0x3C)))
#define TIMER1_CCR4   (*((volatile uint32_t *) (TIMER1_BASE + 0x40)))
#define TIMER1_BDTR   (*((volatile uint32_t *) (TIMER1_BASE + 0x44)))
#define TIMER1_DCR   (*((volatile uint32_t *) (TIMER1_BASE + 0x48)))
#define TIMER1_DMAR   (*((volatile uint32_t *) (TIMER1_BASE + 0x4C)))


#define TIMER_PERIOD    15

void init_tim1_pwm(void) {
     // Enable TIM1 clock
    RCC->APB2ENR |= BIT(0);

    // Direct register access
    TIMER1_CR1 = 0;           // Reset first
    TIMER1_PSC = 0;           // Prescaler = 0

    TIMER1_ARR = TIMER_PERIOD - 1;

    // Configure Channel 1 as PWM Mode 1
    TIMER1_CCMR1 = 0;         // Clear first
    TIMER1_CCMR1 |= (6 << 4); // OC1M = 110 (PWM mode 1)
    TIMER1_CCMR1 |= BIT(3);   // OC1PE = Preload enable

    // Enable Channel 1 output
    TIMER1_CCER = BIT(0);     // CC1E

    // Start with 0 duty cycle
    TIMER1_CCR1 = 0;

    // Enable main output
    TIMER1_BDTR = BIT(15);    // MOE

    // Enable update DMA request
    TIMER1_DIER = BIT(8);     // UDE
    TIMER1_DIER = BIT(9);     // UDE

    // Auto-reload preload enable
    TIMER1_CR1 |= BIT(7);     // ARPE

    // Generate update event
    TIMER1_EGR = BIT(0);      // UG
}

#endif