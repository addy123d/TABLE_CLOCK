#ifndef DMA_H
#define DMA_H

// we want DMA2 stream-1 channel-6

// we need timer and rcc dependency
#include "rcc.h"
#include "timer1.h"

// registers 
#define DMA2_BASE   0x40026400
#define DMA2_LISR   (*((volatile uint32_t *) (DMA2_BASE + 0x0000)))
#define DMA2_HISR   (*((volatile uint32_t *) (DMA2_BASE + 0x0004)))
#define DMA2_LIFCR  (*((volatile uint32_t *) (DMA2_BASE + 0x0008)))
#define DMA2_HIFCR  (*((volatile uint32_t *) (DMA2_BASE + 0x000C)))
#define DMA2_S1CR   (*((volatile uint32_t *) (DMA2_BASE + 0x0028)))
#define DMA2_S1NDTR (*((volatile uint32_t *) (DMA2_BASE + 0x002C)))
#define DMA2_S1PAR  (*((volatile uint32_t *) (DMA2_BASE + 0x0030)))
#define DMA2_S1M0AR (*((volatile uint32_t *) (DMA2_BASE + 0x0034)))
#define DMA2_S1M1AR (*((volatile uint32_t *) (DMA2_BASE + 0x0038)))
#define DMA2_S1FCR  (*((volatile uint32_t *) (DMA2_BASE + 0x003C)))


// api definition
void init_dma(void) {
    RCC->AHB1ENR |= BIT(22);  // DMA2 clock enable

    // clear control register
    DMA2_S1CR = 0;

    // wait till dma gets disabled
    while(DMA2_S1CR & (1 << 0));

    // select channel 6
    DMA2_S1CR |= (6 << 25);

    // memory increment mode 
    DMA2_S1CR |= (1 << 10);

    // direction is memory to peripheral
    // data transfer direction is memory to peripheral
    DMA2_S1CR |= (1 << 6);

    DMA2_S1CR |= (1 << 11);  // MSIZE = 01 (16-bit)
DMA2_S1CR |= (1 << 13);  // PSIZE = 01 (16-bit)

    // set memory address
    DMA2_S1M0AR = (uint32_t)dma_buffer;

    // set peripheral address
    DMA2_S1PAR = (TIMER1_BASE + 0x34);
}


#endif