#ifndef REGISTERS_H
#define REGISTERS_H
#include <stdint.h>

#define RCC_CR ((volatile uint32_t *)0x40023800)
#define RCC_CFGR ((volatile uint32_t *)0x40023808)
#define RCC_PLLCFGR ((volatile uint32_t *)0x40023804)
#define FLASH_ACR ((volatile uint32_t *)0x40023C00)

#endif
