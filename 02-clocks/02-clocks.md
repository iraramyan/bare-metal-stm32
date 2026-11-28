# Chapter 2: Clocks
You've probably seen a function such as `clock_init()` or `clock_setup()` in startup code, called before `main()`. Its purpose is to set up the MCU's system clock.
But why do we need to configure a clock in the first place? Without a clock, the processor cannot execute instructions. Yet in the previous chapter, writing our own startup code, we didn't initialize any clock and everything still worked. So...how?
In this chapter we will discuss clocks, what they are, why we need them and write our own clock setup.

## What is a clock?
The first thing to understand about clocks is **oscillators**. An oscillator is a circuit that generates clock signal. It's like a signal that alternates between LOW and HIGH at a certain frequency. This repeating signal produced by oscillators is what we call a **clock signal**. The processor relies on this signal to execute instructions and coordinate its operations.
In STM32, there are two types of oscillators: **HSI (High-Speed Internal)** and **HSE (High-Speed External)**. HSI is a circuit built inside the chip, meanwhile HSE is a more precise crystal oscillator located on the board. The picture below shows an example of HSE crystal.
![example of crystal](./assets/crystal-osc.png)

The main difference between oscillators is their frequency and precision. HSI is usually 16MHz, meanwhile HSE is 25MHz. So HSE gives more precision, even though its startup is slower.

After booting, the processor uses HSI by default and operates at 16MHz (this is why everything worked without initializing a clock). If we want more precision, we write a clock setup function to switch to HSE. But 25MHz isn't the highest frequency the processor can operate at. Microcontrollers in the STM32 family can operate at up to 800MHz (depends on the model, make sure to check the reference manual). So we can accelerate the clock to get the most out of it. To do that, we use **PLL (Phase-Locked Loop)**. PLL is a circuit used to generate stable clock signals from a reference clock. It allows the CPU to operate at higher frequencies. We will talk about PLL more when we write our clock configuration.

## Peripheral clocks
Peripherals are grouped into buses (AHB1, APB1, APB2), and each bus has its own clock speed and its own maximum. If you've worked with peripherals before, you've probably had to turn a peripheral's clock on before writing to it, or forgotten and wondered why nothing worked.

After reset, most peripheral clocks are switched off to save power, so the first step is always to enable the peripheral's clock in RCC.

Buses have different speeds because some peripherals can't handle a fast clock, and sharing one clock would force everything to run at the slowest speed. This matters after you speed up SYSCLK with the PLL. For example, on the STM32F411, if SYSCLK is 100 MHz, you must set the APB1 prescaler to 2 so APB1 stays within its 50 MHz limit. An important rule to remember: **never run something faster than it can handle**.

> Note: When an APB prescaler isn't 1, the timers on that bus run at 2x the bus clock speed. For example with APB prescaler 2, TIM2 which sits on APB1 bus will run at 100MHz instead of 50MHz.

## The four clock principles 
Before writing our clock configuration, we should consider the four clock principles. Knowing these principles will make the order of clock initialization and registers more logical.

1. Peripherals are off until their clock is on.
2. Never switch to something that is not ready.
3. Never run something faster than it can handle.
4. Configure while it's off, then turn it on.

## Writing clock configuration
In this section we will understand more details about clocks by writing an initialization code and applying the principles above.

As we said, after boot the system source clock is HSI. The first step will be to switch to HSE. Let's start from defining some registers. To turn on and switch to HSE, we will need `RCC_CR` and `RCC_CFGR`. See the reference manual of your chip to see the exact addresses and offsets of registers.

```c
// file: registers.h
#ifndef REGISTERS_H
#define REGISTERS_H
#include <stdint.h>

#define RCC_CR ((volatile uint32_t *)0x40023800)
#define RCC_CFGR ((volatile uint32_t *)0x40023808)
```
Then, turn on the HSE clock by writing to the **HSEON** bit in the control register. It takes a moment for the crystal to oscillate and stabilize, so we must wait for it to be ready before switching to it (**HSERDY** bit). After the waiting, we will switch to it (**SW** bit field) and read the status (**SWS** bit field) to make sure it's our source clock now. 

```c
// file: clock_init.c
#include "registers.h"

void clock_init(void) {
    // turn on HSE
    *RCC_CR |= (1U << 16); // HSEON, bit 16
    // wait until it's ready
    while (!(*RCC_CR & (1U << 17))) {} // HSERDY, bit 17
    // switch to HSE
    *RCC_CFGR &= ~3U; // clear SW field, bits 0-1
    *RCC_CFGR |= 1U; // set SW to 01 (that's the code for HSE)
    // confirm the source clock is HSE
    while (!(*RCC_CFGR & (1U << 2))) {} // SWS bit field, bits 2-3
```

Now we will speed up the clock to 100MHz. We will configure PLL using `RCC_PLLCFGR` register. Append it to the registers.

```c
// file: registers.h
#define RCC_PLLCFGR ((volatile uint32_t *)0x40023804)
```

Remember that PLL can be configured only while it's off (it's off after reset), that's principle 4!
At first, we will select HSE as PLL clock source by writing to the **PLLSRC** bit. We then start the PLL configuration by setting up M, N and P values (bit fields **PLLM, PLLN, PLLP**). But first, there are important rules to know about those values. To get the desired frequency, we use the following formula:

*OSCILLATOR -> /M -> \*N -> /P -> SYSTEM CLOCK*

The oscillator is the input (25MHz in our case). First, we divide it by M value. The result must be in range **1-2MHz**. Then, we multiply it by N value. The result after N is called the **VCO** frequency, and the **100-432 MHz** limit applies to it. And then, finally, divide by P value, which can only be **2, 4, 6 or 8**. You can choose different combinations to achieve 100MHz, for example both *M=25, N=200, P=2* and *M=25, N=400, P=4* will do. 

```c
// file: clock_init.c

        // select HSE as PLL source
        *RCC_PLLCFGR |= (1U << 22); // PLLSRC, bit 22. HSE=1, HSI=0
        // set M value to 25
        *RCC_PLLCFGR &= ~63U; // clear PLLM, bits 0-5
        *RCC_PLLCFGR |= 25U; // set PLLM to 25
        // set N value to 200
        *RCC_PLLCFGR &= ~(511U << 6); // clear PLLN, bits 6-14
        *RCC_PLLCFGR |= (200U << 6); // set PLLN to 200
        // set P value to 2
        *RCC_PLLCFGR &= ~(3U << 16); // clear PLLP, bits 16-17
        // the code for P=2 is 00, so clearing is enough
```
