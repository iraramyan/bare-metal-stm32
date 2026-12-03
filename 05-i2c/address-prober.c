#include "registers.h"
#include <stdint.h>

void iic_init(void) {
        *RCC_APB1ENR |= (1U << 21);
        *RCC_AHB1ENR |= (1U << 1);

        *GPIOB_MODER &= ~(0b11 << 12);
        *GPIOB_MODER |= (0b10 << 12);
        *GPIOB_MODER &= ~(0b11 << 14);
        *GPIOB_MODER |= (0b10 << 14);

        *GPIOB_AFRL &= ~(0b1111 << 24);
        *GPIOB_AFRL |= (4U << 24);
        *GPIOB_AFRL &= ~(0b1111 << 28);
        *GPIOB_AFRL |= (4U << 28);

        *GPIOB_OTYPER |= (1U << 6);
        *GPIOB_OTYPER |= (1U << 7);

        /*
        *GPIOB_PUPDR &= ~(0b11 << 12);
        *GPIOB_PUPDR |= (0b01 << 12);
        *GPIOB_PUPDR &= ~(0b11 << 14);
        *GPIOB_PUPDR |= (0b01 << 14);
        */

        *IIC_CR2 &= ~0b111111;
        *IIC_CR2 |= 16;
        *IIC_CCR = 80;
        *IIC_TRISE = 17;
        *IIC_CR1 |= 1U;
}

void led(void) {
        *GPIOB_ODR |= 1U;
}

void probe(uint8_t addr) {
// START

        while (*IIC_SR2 & 0b10) {}
        *IIC_CR1 |= (1U << 8);
        while (!(*IIC_SR1 & 1U)) {}

// ADDRESSING

        *IIC_DR = addr << 1;
        while (!(*IIC_SR1 & 0b10 || *IIC_SR1 &  0b10000000000)) {}
        if (*IIC_SR1 & 0b10) {
                led();
                (void)*IIC_SR1;
                (void)*IIC_SR2;
        }
        else if (*IIC_SR1 & 0b10000000000) {
                *IIC_SR1 &= ~(1U << 10);
        }

// STOP

        *IIC_CR1 |= (1U << 9);
}

int main(void) {
         iic_init();
        // set PB0 as output (led)
        *GPIOB_MODER &= ~0b11;
        *GPIOB_MODER |= 1U;
        probe(0x3C);
}
