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

.word 0

.rept 21
.word Default_Handler
.endr

.rept 4
.word 0
.endr

.rept 16
.word Default_Handler
.endr

.word 0

.rept 3
.word Default_Handler
.endr

.rept 4
.word 0
.endr

.word Default_Handler
.word 0

.rept 3
.word Default_Handler
.endr

.rept 4
.word 0
.endr

.rept 5
.word Default_Handler
.endr

.rept 6
.word 0
.endr

.rept 7
.word Default_Handler
.endr

.rept 7
.word 0
.endr

.word Default_Handler
.word 0
.word 0

.rept 2
.word Default_Handler
.endr
