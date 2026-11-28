#include "registers.h"

void clock_init(void) {

    *RCC_CR |= (1U << 16);
    while (!(*RCC_CR & (1U << 17))) {}
    *RCC_CFGR &= ~3U;
    *RCC_CFGR |= 1U;
    while (!(*RCC_CFGR & (1U << 2))) {}

    *RCC_PLLCFGR |= (1U << 22);
    *RCC_PLLCFGR &= ~63U;
    *RCC_PLLCFGR |= 25U;
    *RCC_PLLCFGR &= ~(511U << 6);
    *RCC_PLLCFGR |= (200U << 6);
    *RCC_PLLCFGR &= ~(3U << 16);

    *FLASH_ACR &= ~15U;
    *FLASH_ACR |= 3U;
    *FLASH_ACR |= (1U << 8);
    *FLASH_ACR |= (1U << 9);
    *FLASH_ACR |= (1U << 10);

    *RCC_CFGR &= ~(7U << 10);
    *RCC_CFGR |= (4U << 10);

    *RCC_CR |= (1U << 24);
    while (!(*RCC_CR & (1U << 25))) {}
    *RCC_CFGR &= ~3U;
    *RCC_CFGR |= 2U;
    while (!(*RCC_CFGR & (2U << 2))) {}
}
