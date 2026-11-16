# Chapter 1: Zero-to-Main

Learning embedded systems requires solid understanding of how microcontrollers work under the hood. Skills like writing your own startup code and linker script become very handy and even necessary the more complex and specific your projects get. And to obtain these skills, it is crucial to understand what your MCU does before executing `main()`. In this chapter we will delve into the **zero to main** process, read the reference manual, and write our own startup code and linker script. By the end of this chapter you should understand why your MCU works the way it does and be able to explain how.

*Note: I will be using STM32F411CEU6 (Black Pill), but you can use any ST chip and its corresponding manual/datasheet.*

## Building vs Running

Before we start, I want you to understand the difference between building the code vs runtime. As you may already know, you have the total control over the chip. It will do what you tell it to (assuming no RTOS). But the MCU does not know any programming language: it only understands a sequence bits and interprets it in a specific way. So your responsibility is to provide the right sequence of those bits. But how to do that? This is what the **building process** defines. It's the whole process of writing, collecting and organizing code (compiling, linking) to get the right sequence of bits (machine code) that you will feed your MCU. And the MCU executing that code is called the **runtime**.

## How to provide the right sequence of bits?

To answer that question we want to understand the processor of the chip. Most MCUs use ARM Cortex-M processor [check out Cortex-M guide](https://community.arm.com/cfs-file/__key/telligent-evolution-components-attachments/01-2142-00-00-00-00-52-96/White-Paper-_2D00_-Cortex_2D00_M-for-Beginners-_2D00_-2016-_2800_final-v3_2900_.pdf). There are things the processor expects to happen and interprets the bits accordingly. Those "things" can be listed:

1. Boot from the selected memory
2. Memory mapping
3. Look for the vector table

Let's understand each one by one.

### Step 1: Booting from selected memory

After you press reset, the processor selects where to boot from. The chip has 3 memory options to boot from: Flash memory, SRAM/RAM memory, or System memory(built-in ROM bootloader). Most of the time we choose Flash memory as our code is stored there. Flash memory boot option is selected by default, but you can change it with necessity, with the BOOT0 and BOOT1 pins. Each memory section has its own address in the chip, and you can see it in the reference manual/datasheet in the memory mapping section.

![memory mapping](./assets/memorymap.png)

We see here, Flash memory starts at the address `0x08000000`. This is important to note for the next step.

### Step 2: Memory mapping

The processor is physically designed to read and fetch instructions from the 0 address `0x00000000`. The boot memory is *aliased* to 0, so the same content appears on both sides.

### Step 3: Vector table

After the reset event is triggered, boot memory is selected and memory is mapped to 0, the processor looks for the vector table, which should be the first thing in memory. What is a vector table? Think of it like your MCU's phone-book. It keeps entries needed for executing code. Each entry is a row with a title and its address (in the manual), but in memory it's just an array of 32-bit words which the processor knows how to interpret. You can see the vector table of your chip in its Reference Manual.

![vector table](./assets/vector.png)

The very first entry (the "reserved" one), is the address of the top of the stack, or the **stack pointer**. The stack grows downward, so its address is calculated as the very top of SRAM/RAM (we will need this later). Why does the MCU read it first? Any function needs a stack to execute, so we provide its address as the first entry. All the following entries are functions, so you want to know where the stack is to execute them. The functions in the vector table are called **handlers**, and as the name suggests, they help with handling events like interrupts or reset. The second entry is called a **Reset Handler**. This is the function that tells the processor exactly what to do after reset, and here the real zero-to-main work starts to happen. We want to provide the code for Reset Handler in our startup file, as well as the vector table in its right order.

## Writing Startup Code

Now we know what the processor expects, so let’s give it exactly that. The purpose of a startup code is, essentially, to provide vector table entries in the right order and set up the environment to execute `main()`. The startup can be written in C or Thumb assembly, but it's more preferable to use assembly. Assembly allows you to have more control over the setup and it's easier to debug.

Any assembly code starts with 3 lines:


`.syntax unified`
Selects a consistent syntax for writing both ARM and Thumb assembly

`.thumb`
Enables the Thumb instructions

`.cpu cortex-m4`
Selects which processor the code is written for (replace the "4" with the one matching your chip)

Then we start to write **sections**. A section in assembly is a named part of the file that groups related content, such as .bss, .data, etc. (we will learn about them later). A section we will start from is the vector table section. You can name it as you wish as long as it matches with the linker script (link to the chapter). Vector table is oftentimes called `.isr_vector`, but we will call it `.vector_table` as it's more understandable.

At first we define a section, then write its properties.

```asm
.section .vector_table, "a", %progbits
.word stack
.word Reset_Handler
.word Default_Handler
```

Let's go through what each element of syntax means. `.section` defines a section, `.vector_table` here is the name for the section. `"a"` means that the section contains . And `%progbits` means the data contains actual 





