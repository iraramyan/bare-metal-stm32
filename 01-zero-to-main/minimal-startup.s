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
