#ifndef REGISTERS_H
#define REGISTERS_H

#define RCC_APB1ENR ((volatile uint32_t *)0x40023840)
#define RCC_AHB1ENR ((volatile uint32_t *)0x40023830)
#define GPIOB_MODER ((volatile uint32_t *)0x40020400)
#define GPIOB_AFRL ((volatile uint32_t *)0x40020420)
#define GPIOB_ODR ((volatile uint32_t *)0x40020414)
#define GPIOB_OTYPER ((volatile uint32_t *)0x40020404)
#define GPIOB_PUPDR ((volatile uint32_t *)0x4002040C)
#define IIC_CCR ((volatile uint32_t *)0x4000541C)
#define IIC_TRISE ((volatile uint32_t *)0x40005420)
#define IIC_CR2 ((volatile uint32_t *)0x40005404)
#define IIC_CR1 ((volatile uint32_t *)0x40005400)
#define IIC_SR1 ((volatile uint32_t *)0x40005414)
#define IIC_SR2 ((volatile uint32_t *)0x40005418)
#define IIC_DR ((volatile uint32_t *)0x40005410)

#endif
