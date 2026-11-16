# Chapter 1: Zero-to-Main

Learning embedded systems requires solid understanding of how microcontrollers work under the hood. Skills like writing your own startup code and linker script become very handy and even necessary the more complex and specific your projects get. And to obtain these skills, it is crucial to understand what your MCU does before executing `main()`. In this chapter we will delve into the **zero to main** process, read the reference manual, and write our own startup code and linker script. By the end of this chapter you should understand why your MCU works the way it does and be able to explain how.

*Note: I will be using STM32F411CEU6 (Black Pill), but you can use any ST chip and its corresponding manual/datasheet.*

## Building vs Running

Before we start, I want you to understand the difference between building the code vs runtime. As you may already know, you have the total control over the chip. It will do what you tell it to (assert no RTOS). But the MCU does not know any programming language: it only understands a sequence bits and interprets it in a specific way. So your responsibility is to provide the right sequence of those bits. But how to do that? This is what the **building process** defines. It's the whole process of writing, collecting and organizing code to get the right sequence of bits (machine code) that you will feed your MCU. And the MCU executing that code is called the **runtime**.

## How to provide the right sequence of bits?

To answer that question we want to understand the processor of the chip. Most MCUs use ARM Cortex-M processor [check out Cortex-M guide](https://community.arm.com/cfs-file/__key/telligent-evolution-components-attachments/01-2142-00-00-00-00-52-96/White-Paper-_2D00_-Cortex_2D00_M-for-Beginners-_2D00_-2016-_2800_final-v3_2900_.pdf). There are things the processor expects to happen and interprets the bits accordingly. Those "things" can be listed:

1. Boot from the selected memory
2. Memory mapping
3. Look for the vector table

Let's understand each one by one.

### Step 1: Booting from selected memory

After you press reset, the processor selects where to boot from. The chip has 3 memory options to boot from: Flash memory, SRAM/RAM memory, or System memory. Most of the time, especially working with [ST-Links](https://www.st.com/en/development-tools/st-link-v2.html), we choose Flash memory as our code is stored there. Flash memory boot option is selected by default, but you can change it with necessity. Each memory section has its own address in the chip, and you can see it in the reference manual/datasheet in a memory mapping section.

![memory mapping](./assets/memorymap.png)

### Step 2: Memory mapping















