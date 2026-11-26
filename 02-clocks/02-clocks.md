# Chapter 2: Clocks
You've probably seen a function such as `clock_init()` or `clock_setup()` in startup codes, called before `main()`. It's purpose is to set up the MCU's system clock.
But why do we need to configure a clock in the first place? Without a clock, the processor cannot execute instrucitons. Yet in the previous chapter, writing our own startup code, we didn't initialize any clock and everything still worked. So...how?
In this chapter we will discuss clocks, what they are, why we need them and write our own clock setup.

## What is a clock?
The first thing to understand about clocks is **oscillators**. An oscillator is a circuit that generates clock signal. It's like a signal that alternates between LOW and HIGH in a certain frequency. This repeating signal produced by oscillators is what we call a **clock signal**. The processor relies on this signal to execute instructions and coordinate its operations.
In STM32, there are two types of oscillators: **HSI (High-Speen Internal)** and **HSE (High-Speed External)**. HSI is a circuit built inside the chip, meanwhile HSE is a more precise crystal oscillator on the chip. The picture below shows an example of HSE crystal.
![example of crystal](./assets/crystal-osc.png)

The main difference between oscillators is their frequency and precision. HSI is usually 16MHz, meanwhile HSE is 25MHz. So HSE gives more precision, even though its startup is slower.

After booting, the processor uses HSI by default and operates at 16MHz (this is why everything worked without initializing a clock). If we want more precision, we write a clock setup function to switch to HSE. But 25MHz isn't the highest frequency the processor can operate at. Microcontrollers in the STM32 family can operate at up to 800MHz (depends on the model, make sure to check the reference manual). So we can accelerate the clock to get the most out of it. To do that, we use **PLL (Phase-Locked Loop)**. PLL is a circuit used to generate stable clock signals from a reference clock. It allows the CPU to operate at higher frequencies. We will talk about PLL more when we write our clock configuration.

## Peripheral clocks

