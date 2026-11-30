# Chapter 1: Zero-to-Main

Learning embedded systems requires a solid understanding of how microcontrollers work under the hood. Skills like writing your own startup code and linker script become very handy and even necessary the more complex and specific your projects get. And to obtain these skills, it is crucial to understand what your MCU does before executing `main()`. In this chapter we will delve into the **zero to main** process, read the reference manual, and write our own startup code and linker script. By the end of this chapter you should understand why your MCU works the way it does and write startup code and linker scripts specific to your projects.

*Note: I will be using STM32F411CEU6 (Black Pill), but you can use any STM32 chip and its corresponding manual/datasheet.*

## Building vs Running

Before we start, I want you to understand the difference between building the code vs runtime. As you may already know, you have complete control over the chip. It will do what you tell it to. But the MCU does not know any programming language: it only understands a sequence of bits and interprets it in a specific way. Your responsibility is to provide the right sequence of those bits. But how do you do that? This is what the **building process** defines. It's the whole process of writing, collecting and organizing code (compiling, assembling, linking) to get the right sequence of bits called **machine code** that you will feed your MCU. The process of the MCU executing that code is called **runtime**.
In this chapter we will focus on building process and understand how the chip interprets our machine code during runtime.

<img src="./assets/srctobin.webp" width="600">

## How to provide the right sequence of bits?

To answer that question we want to understand the processor of the chip. Many MCUs, including STM32, use Arm Cortex-M processor. There are things the processor expects to happen and interprets the bits accordingly. Those "things" can be listed:

1. Boot from the selected memory
2. Memory mapping (aliasing)
3. Reading the vector table

Let's understand each one by one.

### Step 1: Booting from selected memory

After reset, the MCU’s boot logic reads the BOOT0 pin (and BOOT1 on some chips) to decide where to boot from. The chip has three options to boot from: Flash memory, SRAM/RAM memory, or System memory (built-in ROM bootloader). Most of the time we choose Flash memory because our code is stored there. Flash memory boot option is selected by default, but you can change it if necessary, using BOOT0/BOOT1 pins. Each memory section has its own address in the chip, and you can see it in the reference manual/datasheet in the memory mapping section.

<img src="./assets/memmap.png" width="370">

In the diagram above, we see that Flash memory starts at the address `0x08000000`. This is important to note for the next step.

And here's a general memory map picture for STM32 chips.

<img src="./assets/simple-map.png" width="500">

### Step 2: Memory mapping

At reset, the core reads two words from the very start of the address space: the word at `0x00000000` is loaded into the stack pointer, and the word at `0x00000004` is loaded into the program counter (the Reset Handler). The MCU *aliases* the selected boot memory to address 0, so with Flash selected, address `0x00000000` shows the same content as `0x08000000`. That’s why we place our code at Flash’s real address, `0x08000000`, while the processor starts reading from 0.

<img src="./assets/aliasing.png" width="450">

### Step 3: Vector table

After the reset event is triggered, boot memory is selected and memory is mapped to 0, the processor looks for the vector table, which should be the first thing in memory. What is a vector table? Think of it like your MCU's phonebook. It keeps entries needed for executing code. In the manual each entry is a row with a title and its address, but in memory it's just an array of 32-bit words which the processor knows how to interpret. You can see the vector table of your chip and its entries in the Reference Manual.

<img src="./assets/vector.png" width="500">

The very first entry (labeled "reserved" in the manual) is the initial value of the **stack pointer**. The stack grows downward, so this value is the end of RAM: RAM start + RAM size. Why does the MCU read it first? Any function needs a stack to execute, so we provide its address as the first entry. All the following entries are addresses of functions, so the processor wants to know where the stack is before it can run them. The functions in the vector table are called **handlers**, and as the name suggests, they help with handling events like interrupts or reset. The second entry is called a **Reset Handler**. This is the function that tells the processor exactly what to do after reset, and here the real zero-to-main work starts to happen. We want to provide the code for Reset Handler in our startup file, as well as the vector table in its right order.

<img src="./assets/vector.webp" width="400">

*Note: besides function/handler addresses and the stack pointer, the vector table also contains "reserved" entries. These slots don't point to any handler but still occupy positions, so when writing contents of the vector table in startup code, we must shift everything else.*

## Writing Minimal Startup Code

Now we know what the processor expects, so let’s give it exactly that. The purpose of startup code is, essentially, to provide vector table entries in the right order and set up the environment to execute `main()`. Startup can be written in C or Thumb assembly. Here we will use assembly because it allows you to have more control over the setup and see what the processor is exactly doing.

*Note: in this section we will write the most minimal startup code, assuming there are no global/static variables. Only after understanding the minimal setup, we will move on to writing full startup code.*

Our assembly code starts with 3 lines:

`.syntax unified`
Selects a consistent syntax for writing both Arm and Thumb assembly. Always include this line for modern code.

`.thumb`
Enables the Thumb instructions.

`.cpu cortex-m4`
Selects which processor the code is written for (replace '4' with the Cortex-M core matching your MCU).

In assembly, it's common to divide code into **sections**. A section in assembly is a named part of the file that groups related content, such as `.bss`, `.data`, etc. (we will learn about them later). We've already learned the vector table goes first in memory, so let's start from it.

*Note: startup files do not decide **the order of sections**. That's the linker's job. But the startup code must provide the right order of **entries** in the vector table.*

You can name your sections as you wish as long as they match with the linker script that we will write next. Vector table is oftentimes called `.isr_vector`, but we will call it `.vector_table` here.

First, we define a section, then write its properties.

```asm
.section .vector_table, "a", %progbits
.word stack
.word Reset_Handler
.word Default_Handler
```

Let's go through what each element of syntax means.
`.section` defines a section, `.vector_table` is the name for the section.
`"a"` is called a **section flag**. It means that the section is allocatable and the linker gives it an address in memory.
`%progbits` means the section has actual contents stored in the file (our code or data), as opposed to `%nobits`, which is for sections like `.bss` that take up space in RAM but store nothing in the file. We’ll see that later.

In this snippet, we define each entry and its corresponding value. `.word` puts a 32-bit value into the section. The first one is the stack. Usually, we call it `_estack`, but I changed the name to `stack`. Again, as long as it matches with the linker script, it's fine. Next two entries are the Reset Handler and...a Default Handler?
Since we don't delve into interrupts and other handlers except for the Reset Handler in this chapter, we will use `Default_Handler` to handle interrupts. A default handler is simply an infinite loop. In my code there's only one entry after the Reset Handler, so it turns out to handle the NMI (Non-maskable interrupt, see the [vector table above](./assets/vector.png)). But in memory, vector table contains roughly 100 entries for different interrupts, and if an interrupt fires that isn't in our table, the processor will read garbage past its end. This is a deliberate shortcut, we will write the full table later.

Next section we want to create is the `.text` section to define `Reset_Handler`. `.text` contains instructions that should be executed.

```asm
.section .text.Reset_Handler, "ax", %progbits
.type Reset_Handler, %function
.thumb_func
Reset_Handler:
  bl main

hang:
  b hang
```

The created section is called `.text.Reset_Handler`. Even though you can put all the instructions into one `.text` section, organizing them by giving specific names is more readable, and we will make the linker put together every section including `.text*` anyway.
`ax` section flags stand for "allocatable and executable". This means that the contents of this section are allocatable, and they are instructions to be executed. 

*Good to know: besides "a" and "x" section flags, we have the "w" flag. It means that the contents of the section are writable (can be changed). We will use this flag when writing full startup code.*

`%progbits`, as we already know, tells the assembler that the section contains actual data.
`.type Reset_Handler` marks `Reset_Handler` a function (`%function`), and `.thumb_func` makes the assembler set the **Thumb bit**. This matters because Cortex-M can only run Thumb code, and the processor reads bit 0 of every address it jumps to. If it’s 0, the processor thinks you’re asking for Arm mode and faults. That’s why every function address in the vector table must be odd.
`Reset_Handler:` and `hang:` are called **labels**. They simply mark a location inside the object file so the code can jump to it or use it.
Then we have the `bl main` instruction. `bl` means "branch and put the return address inside the Link Register" (see the Arm Cortex-M manual). Branch means jumping to a chunk of code or a location. Here we are branching to the `main()` function (finally, our execution will happen soon!!). But...where is that `main()`? How will the processor know where to jump? And `main()` is not the only **unresolved symbol** here (objects the assembler doesn't know about yet are called unresolved symbols). We notice that `stack` value is not provided either. At this stage the code will still assemble, assuming that the linker will provide missing data. The linker will look through all the files linked and look for the missing ones.

Sometimes, for readability, we explicitly tell the assembler that `main()` lives in another file with `.extern main`. This is purely documentation as the assembler treats any undefined symbol as external anyway.

```asm
.extern main
```

After `main()` is executed, we have an infinite loop (`b hang`, which just jumps to itself) just in case it returns. In embedded, the main function must not return, but just in case it does, and we have no OS to handle it, we enter an infinite loop.

*What if there was no infinite loop? What would happen if the main function returned and there was nothing to handle?*
This is an important question to understand. After `main()` returns, the processor simply continues with instructions after `bl main`. If nothing comes after the `main()`, there are no instructions to execute. It might execute unintended instructions or interpret other bits as instructions, and would most likely end in a HardFault. So it's safer to make it enter an infinite loop and wait forever. Without it, execution would run past the end of the function into whatever bytes come next. But remember that in embedded, by convention, `main()` never returns.

Another thing we want to add above is

```asm
.global Reset_Handler
```

This makes `Reset_Handler` visible to the linker.

Let's define another section for the `Default_Handler`, called `.text.Default_Handler`.

```asm
.section .text.Default_Handler, "ax", %progbits
.type Default_Handler, %function
.thumb_func
Default_Handler:
  b Default_Handler
```

We are already familiar with the first three lines of this snippet.
As mentioned before, `Default_Handler` is simply an infinite loop to handle all the interrupts that come after Reset Handler. `Default_Handler:` and `b Default_Handler` create that infinite loop where `Default_Handler` jumps to itself. You can make `Default_Handler` visible to the linker explicitly, with the following line on top:

```asm
.global Default_Handler
```

And finally, our minimal startup code is ready!!

```asm
.syntax unified
.thumb
.cpu cortex-m4

.extern main
.global Reset_Handler
.global Default_Handler

.section .vector_table, "a", %progbits
.word stack
.word Reset_Handler
.word Default_Handler

.section .text.Reset_Handler, "ax", %progbits
.type Reset_Handler, %function
.thumb_func
Reset_Handler:
        bl main
hang:
        b hang

.section .text.Default_Handler, "ax", %progbits
.type Default_Handler, %function
.thumb_func
Default_Handler:
        b Default_Handler
```
[See minimal-startup.s file](./minimal-startup.s)

## Understanding What Full Startup Code Does

Minimal startup code we wrote above is fine for quick small tests, but when it comes to real projects (especially those with global/static variables in the code), we must write startup fully.

I've mentioned global and static variables quite a few times throughout the chapter. What are they and why do we care so much about them? These variables have static duration, meaning they exist throughout the program's execution and do not get created and destroyed on each function call.
**Global variables** are commonly understood as file-scope variables, defined outside of any function. The `static` keyword can also be used for variables declared inside functions. Unlike ordinary local variables, these retain their values between function calls because they also have static storage duration.

Consider this snippet of code:

```c
int counter = 10;
int result;

int main(void) {
    static int number = 1;
}
```

Every variable in this code is global or static. Our program expects them to be at their addresses in RAM with the right values already there. But after reset, RAM contains undefined values, so we cannot be sure if it holds zeros or particular values in places we expect. Hence we want to do that manually, in the startup.

Notice something in the code? All the variables have initial values except for `result`. Variables like `result` are called **uninitialized**, and those that hold initial values are called **initialized**. In fact, "uninitialized" is just a name. The C language guarantees zero-initialization for objects with static storage duration that have no explicit initializer.

### Initialized Data (.data)

Initialized variables have their initial values stored in Flash memory. RAM loses its contents at power-off, so the initial values must live in Flash. But variables must be writable at runtime, so they must live in RAM. Hence the copy.
We arrange two locations for `.data`:
1. **LMA (Load Memory Address)** -> where the initial contents are stored, in Flash
2. **VMA (Virtual Memory Address)** -> where it's supposed to reside during execution, in RAM

*Note: despite the name, there is no virtual memory on this MCU. VMA simply means the address the code will use at runtime*

In startup code we copy initialized variables from LMA to VMA.

### Uninitialized Data (.bss)

Uninitialized data, as mentioned, should be cleared (zeroed) in RAM and reside inside `.bss` section in RAM. Note that variables that are initialized to zero should also reside inside the `.bss` section. 

A question arises: *why don't we put both initialized and zero-initialized data inside the `.data` section?*
Technically, we could, by writing a specific startup code and linker script. However, there's a smart reason why we don't do that.
You see, we store the initial values of initialized variables in a separate section in Flash memory because we need those values to initialize the corresponding variables in RAM. The startup code copies these values from Flash to RAM, ensuring that our variables have the initial values expected by the C program.
However, for zero-initialized data, we already know what its initial value should be: zero. So, instead of storing zero-values in Flash, we simply clear the corresponding space in RAM during startup.
If we stored all those zero-values in Flash, we would unnecessarily waste storage space. Since MCU Flash memory is often limited, we want to avoid that.

To summarize how a full startup code looks like, we will recall what we learned so far:

1. Vector table with its entries in the right order
2. Copying initialized data
3. Zeroing uninitialized data

## Writing Full Startup Code

Let's get our hands dirty and write full startup code. At first, I will keep a few things from the minimal file:

```asm
.syntax unified
.thumb
.cpu cortex-m4

.extern main
.global Reset_Handler
.global Default_Handler

.section .text.Default_Handler, "ax", %progbits
.type Default_Handler, %function
.thumb_func
Default_Handler:
        b Default_Handler

.section .text.Reset_Handler, "ax", %progbits
.type Reset_Handler, %function
.thumb_func
Reset_Handler:
        bl main
hang:
        b hang
```

*Note 1: in startup code, the order of sections doesn't matter.*
*Note 2: I removed the vector table on purpose, it will be added later*

### Step 1: Copying Initialized Data

Initialized data should be copied after reset, before entering `main()`, so write the code inside Reset Handler: after `Reset_Handler` definition and before `bl main`.

Let's understand data copying instructions one by one:

```asm
ldr r0, =sdata
ldr r1, =edata
ldr r2, =sidata
movs r3, #0
b LoopCopyData
```

The very first question you might ask: what is `sdata`, `edata`, `sidata`? These values are unresolved symbols that we will provide in the linker script. Here is what each means:

| Symbol |               Definition                  |
|--------|-------------------------------------------|
| sdata  | Start address of `.data` section in RAM   |
| edata  | End address of `.data` section in RAM     |
| sidata | Start address of `.data` section in Flash |

<img src="./assets/memory.png" width="500">

`ldr` in Thumb assembly is an instruction for loading a value. The instructions follow this general syntax:

**INSTRUCTION (dest), (src)**

So the first 3 lines load a value inside **registers** r0, r1 and r2.

What exactly do they load? You see an `=` next to `sdata` and the other symbols. This tells the assembler to load the addresses of these symbols into the registers. So, for example, if `sdata`, `edata`, and `sidata` have addresses `0x20000000`, `0x20000008`, and `0x08000100` respectively, the registers will look like this:

| Register | What it stores | Address of |
|----------|----------------|------------|
| r0       | 0x20000000     | sdata      |
| r1       | 0x20000008     | edata      | 
| r2       | 0x08000100     | sidata     |

Next instruction is `movs r3, #0`. `movs` stores the immediate value `#0` inside the r3 register. So the full table of what the registers hold will look like this:

| Register | What it stores | Address of |
|----------|----------------|------------|
| r0       | 0x20000000     | sdata      |
| r1       | 0x20000008     | edata      | 
| r2       | 0x08000100     | sidata     |
| r3       | 0              | -          |

So far we have prepared the registers for the copying process.
Next, with the `b LoopCopyData` instruction, we jump to the copying loop. Let's write it.

```asm
LoopCopyData:
  adds r4, r0, r3
  cmp r4, r1
  bcc CopyData
```
This is a boundary-checking loop. Before copying, we want to make sure we haven't reached the end of the `.data` section.

`adds r4, r0, r3` is a three-operand instruction. It adds the values inside registers r0 and r3 and stores the result in r4. In other words, we add the starting address of `.data` in RAM to the current offset (r3). The result is the address where the next word will be copied.
Then we compare this address with the end of the .data section using the `cmp r4, r1` instruction.

`bcc CopyData` instruction is an unsigned comparison that checks if we are lower than `edata`. If so, then we can branch to `CopyData` which will (finally) copy data.

And our registers look like this:

| Register | What it stores | Meaning |
|----------|----------------|------------|
| r0       | 0x20000000     | sdata      |
| r1       | 0x20000008     | edata      | 
| r2       | 0x08000100     | sidata     |
| r3       | 0              | Current offset        |
| r4       | 0x20000000     | Destination address |

```asm
CopyData:
  ldr r4, [r2, r3]
  str r4, [r0, r3]
  adds r3, r3, #4
```

At first, let's understand what `[r2, r3]` does. It calculates a memory address by adding the values inside r2 and r3. In our case, this is the beginning of initialized data in Flash plus the current offset.
Then, `ldr r4, [r2, r3]` loads the 32-bit value stored at that memory address into r4.
Next, `str r4, [r0, r3]` stores the value inside r4 at the memory address calculated by adding r0 and r3. In other words, we copy the word from Flash into RAM.
The next instruction increments r3 by 4 because a word is 4 bytes long. This moves our offset to the next word.

### Step 2: Zeroing Uninitialized Data

The process of zeroing data is similar to what we just wrote.

We start from preparing the registers.

```asm
ldr r2, =sbss
ldr r4, =ebss
movs r3, #0
b LoopZeroData
```

Just like `sdata` and `edata`, `.bss` has its section start and end symbols too: `sbss` and `ebss`.

*Question for the reader: why isn't there `sibss`?*

And we are storing their addresses inside r2 and r4 respectively. And inside r3, we store `#0`. But here `#0` is not an offset but a zero that we use to clear RAM with. What's more, we do not have any offset here. Instead, we will increment the address inside r2 directly.
Then we jump to the boundary-checking loop, just like before.

```asm
LoopZeroData:
  cmp r2, r4
  bcc ZeroData
```

Here we are simply checking if we have reached end of the `.bss` section. Then, if not, we jump to the zeroing loop:

```asm
ZeroData:
  str r3, [r2]
  adds r2, r2, #4
```

What happens is that we store r3 (which holds 0) into RAM. After that we increment the address inside r2 by word-size.

Now we can see what `Reset_Handler` looks like:


```asm
Reset_Handler:
  ldr r0, =sdata
  ldr r1, =edata
  ldr r2, =sidata
  movs r3, #0
  b LoopCopyData

CopyData:
  ldr r4, [r2, r3]
  str r4, [r0, r3]
  adds r3, r3, #4

LoopCopyData:
  adds r4, r0, r3
  cmp r4, r1
  bcc CopyData

  ldr r2, =sbss
  ldr r4, =ebss
  movs r3, #0
  b LoopZeroData

ZeroData:
  str  r3, [r2]
  adds r2, r2, #4

LoopZeroData:
  cmp r2, r4
  bcc ZeroData

  bl main

hang:
  b hang
```

*Note: I changed the order of chunks so that it has the right logical flow.*

Now I want us to return to the vector table we temporarily abandoned. As we said, it contains roughly 100 entries, which the processor interprets as addresses for interrupt handlers. If an interrupt fires and we don't have the entry defined for it, it will interpret bytes that happen to reside at that position in memory as a handler address. Since we don't discuss interrupts in this chapter, we will replace every interrupt with a `Default_Handler`. Also consider the "reserved" entries that we should not ignore. We will place a `0` in their slots.
Introducing a very handy instruction called `.rept N`. This instruction repeats the line of code followed by it until `.endr`. For example:
```asm
.rept 3
.word Default_Handler
.endr
```

Is the same as:
```asm
.word Default_Handler
.word Default_Handler
.word Default_Handler
```

So let's use it to rewrite the vector table.

```asm
.section .vector_table, "a", %progbits
.word stack
.word Reset_Handler

.rept 5
.word Default_Handler
.endr

.rept 4
.word 0
.endr

.rept 2
.word Default_Handler
.endr

// etc...
```

*Note: the final vector table has more entries than this. You can see it in the [full startup code file](./full-startup.s)*

Now our processor will handle every interrupt with an infinite loop instead of interpreting random bytes as handler addresses (yay :D). [See the full startup code](./full-startup.s)

### The .rodata section

Before moving on, there's a section left I want to talk about. It's called `.rodata` or read-only data. This is a section in Flash where the constant variables reside. They are in Flash because our code doesn't write to them, but rather we read from them, so there is no need to copy into RAM.

## Understanding Linking

Throughout this chapter I've said "we'll provide this in linker", "that's linker's job", and so on quite often. In this section we will understand what linker actually does. Linker has two main jobs:

1. Relocation
2. Symbol resolution

**Relocation** means, in simple words, organizing memory. We've talked about sections like `.text`, `.data`, etc. Linker merges these sections together and assigns final addresses to them.

Besides relocation, the linker does **symbol resolution**. It matches every reference to a function or a variable (e.g. `stack`, `Reset_Handler`, `main` and so on). 

Working with MCUs and Arm systems, the linker produces **ELF** files (Executable and Linkable Format). But the chip itself cannot use ELF, so it's usually converted to `.bin` or `.hex`.

## Writing Linker Script

For bare-metal work, it's important to provide a linker script with the right order of sections:

1. **Vector table** > FLASH
2. **Text** > FLASH
3. **Rodata** > FLASH
4. **Data** > FLASH
5. **Data** > RAM
6. **Bss** > RAM

Linker script is written in a special linker language called **GNU ld's linker script language**.

The first thing to do in a linker script is to set the entry point. This matters for debuggers or loaders.

```ld
ENTRY(Reset_Handler)
```

The linker itself doesn't know the addresses and lengths of our Flash and RAM. So we must provide both, and leave address calculations to the linker. (To know those values specific to your MCU, see the Reference Manual). Linker will calculate the rest.

```ld
MEMORY
{
	FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 512K
	RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}
```

The syntax is simple:

`NAME (permissions) : ORIGIN = start_address, LENGTH = length`

The `rx`, `rwx` look like ordinary permissions but instead they are hints to the linker that the Flash memory contents aren't written at runtime, meanwhile RAM must be writable.

Then we will calculate the address of the stack using the `RAM` memory that we defined. As we know, stack is the very top address in RAM, so we will calculate it as ORIGIN + LENGTH.

```ld
stack = ORIGIN(RAM) + LENGTH(RAM);
```

*Note: every symbol's name in the linker script MUST match with the corresponding name in startup. You can name your sections and variables whatever you want as long as they match in startup and linker script.* 

Now it's time for the most interesting part. We will organize memory in the right order.
As we learned, first comes the vector table.

```ld
SECTIONS
{
	.vector_table :
	{
		. = ALIGN(4);
		KEEP(*(.vector_table))
	} >FLASH
```

First, we write the name of the section we are creating. A `.` means the current location in memory. `ALIGN(4)` means we want to go to the location that is a multiple of 4. We do it because that's how the startup code was written, assuming our addresses are multiples of 4.
The `KEEP()` tells the linker to not discard this section, even if it's unused. The reason we add this is that the linker can discard sections if they appear to be unused (when **--gc-sections** is on). We don't want that to happen because our program flow depends on the vector table, so we use `KEEP` to prevent it from being removed. 
An `*` added before the section name is called a **wildcard**. It means we want the linker to search for this name in every object file given, without us having to provide which file contains it.
The `>` operator specifies which memory region the section should be placed in. For the vector table, we want it to be in Flash memory.

Next, we add the `.text` section.

```ld	
	.text :
	{
		. = ALIGN(4);
		*(.text*)
	} >FLASH

```

Use the same syntax for the `.text` section. It also lives in Flash, and we also want to start from an address that is a multiple of 4. But notice that here we don't add `KEEP()`. The reason is that `.text` is reachable from the entry point, so the linker sees it's used. But vector table is an odd one because nothing in the code references it, so the linker can throw it away, assuming it's dead code.

The `*` after `.text` means we collect and put together every section whose name starts with `.text`.

`.rodata` will be created the same way:

```ld
	.rodata :
	{
		. = ALIGN(4);
		*(.rodata*)
	} >FLASH
```

Now for the `.data` section, we must also provide the value of `sidata`, `sdata` and `edata`, as well as create it in both Flash and RAM.



```ld
	.data :
	{
		. = ALIGN(4);
		sdata = .;
		*(.data*)
		. = ALIGN(4);
		edata = .;
		
	} >RAM AT >FLASH

	sidata = LOADADDR(.data);

```

`sdata = .` sets the `sdata` variable to be our current address, which is the beginning of `.data` section in RAM. Same is done with `edata` after all the variables belonging to `.data` are loaded.
Notice we align before `.edata`. We do it because the startup code assumes all the addresses are multiples of 4.

Next, you see `>RAM AT>FLASH`. The first part (`>RAM`) places the section inside the RAM, determining its VMA. `AT >FLASH` determines its LMA and allocates space for the initial contents in Flash.

The next line gets us the address of `sidata`. Why don't we derive the address of `sidata` using `.`, inside the block? It's because `LOADADDR()` retrieves the actual load address in Flash, whereas the `.` inside tracks the address in RAM. 

Create `.bss` section next:

```ld
	.bss :
	{
		. = ALIGN(4);
		sbss = .;
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		ebss = .;
	} >RAM
}
```
`.bss` is defined the same way. `COMMON` is a special section name that comes from how compilers historically handled uninitialized variables. Old compilers could place such variables into a section called "COMMON" rather than the `.bss` section. Even though modern compilers place all the uninitialized data inside `.bss`, we still add this line into the script as a safety net.

That's the whole linker script. The full linker script is available in [linker.ld](./linker.ld).

## Summary

This chapter explains what an STM32 (Arm Cortex-M) does between reset and `main()` and explains how to write your own startup code and linker script.

What the processor expects after reset: The chip boots from the selected memory, which is aliased to address 0x00000000. The processor then reads the vector table, which must come first in memory. Its first entry is the initial stack pointer (the end of RAM), and the second is the Reset Handler. The remaining entries are interrupt handlers, with zeros in the "reserved" slots.

Startup code (assembly): The minimal version has a short vector table, a `Reset_Handler` that calls `main()` and then loops forever, and a `Default_Handler` that is just an infinite loop. This only works without global or static variables. The full version also prepares RAM before `main()`: it copies initialized variables (`.data`) from Flash to RAM, and zeroes uninitialized ones (`.bss`), which saves Flash space since no zeros need to be stored. Constants (`.rodata`) stay in Flash. The vector table is expanded to about 100 entries using `.rept`.

Linking and the linker script: The linker does relocation (assigning final addresses to sections) and symbol resolution (matching names like main and stack to their definitions). The linker script defines the entry point, Flash and RAM regions and the stack address. It places the sections in order: vector table, `.text`, `.rodata`, then `.data` (in RAM, but stored in Flash with AT >FLASH), and `.bss`. It also provides the symbols the startup code needs (sdata, edata, sidata, sbss, ebss).

The startup code and linker script work as a pair, and their symbol names must match. The linker lays out memory, and the startup code uses that layout to set up RAM before running `main()`.
