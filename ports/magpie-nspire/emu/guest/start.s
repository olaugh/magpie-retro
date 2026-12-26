@ entry: the emulator gives r0, r1 = the free RAM, sp = its end, lr = where returning ends the program with r0
        .syntax unified
        .arm
        .section .text.start,"ax"
        .globl _start
        .type _start,%function
_start: ldr     r2, =sys_heap
        str     r0, [r2]
        ldr     r2, =sys_heapend
        str     r1, [r2]
        push    {r4, lr}
        bl      main
        pop     {r4, pc}
        .size _start,.-_start
        .ltorg
        .bss
        .balign 4
        .globl sys_heap
        .globl sys_heapend
sys_heap: .space 4
sys_heapend: .space 4
