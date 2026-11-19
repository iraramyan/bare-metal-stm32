ENTRY(Reset_Handler)

MEMORY
{
        FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 512K
        RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

stack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
        .vector_table :
        {
                . = ALIGN(4);
                KEEP(*(.vector_table))
        } >FLASH


        .text :
        {
                . = ALIGN(4);
                *(.text*)
        } >FLASH


        .rodata :
        {
                . = ALIGN(4);
                *(.rodata*)
        } >FLASH 


        .data :
        {
                . = ALIGN(4);
                sdata = .;
                *(.data*)
                edata = .;
                
        } >RAM AT>FLASH

        sidata = LOADADDR(.data);


        .bss :
        {
                . = ALIGN(4);
                sbss = .;
                *(.bss*)
                *(COMMON)
                ebss = .;
        } >RAM
}
