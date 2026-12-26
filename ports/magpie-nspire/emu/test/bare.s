@ entry for programs that run here and on a bare ARM926 in qemu (-M versatilepb): the CPU's mode tells which: user here, supervisor there
        .syntax unified
        .arm
        .section .text.start,"ax"
        .globl _start
_start: ldr     sp, =stackend
        mrs     r0, cpsr
        and     r0, r0, #31
        cmp     r0, #16
        movne   r0, #1
        moveq   r0, #0
        ldr     r1, =onqemu
        str     r0, [r1]
        bl      main
        ldr     r1, =onqemu
        ldr     r1, [r1]
        cmp     r1, #0
        svceq   #0
        mov     r0, #0x18
        ldr     r1, =0x20026
        svc     #0x123456
1:      b       1b
        .ltorg
        .text
@ void one(block, unsigned state[15]): r0-r12, sp, flags from state, and back into it
        .globl  one
        .type   one,%function
one:    push    {r4-r11, lr}
        ldr     r2, =saved
        stm     r2, {r0, r1, sp}
        ldr     lr, [r1, #56]
        msr     cpsr_f, lr
        mov     lr, r1
        ldr     sp, [lr, #52]
        ldr     r0, =after
        push    {r0}                    @ jumps through the word below the program's stack
        ldr     r0, =saved
        ldr     r0, [r0]
        str     r0, [sp, #-4]
        ldm     lr, {r0-r12}
        ldr     lr, [sp], #4
        ldr     pc, [sp, #-8]
after:  push    {r0}
        ldr     lr, =saved
        ldr     lr, [lr, #4]
        pop     {r0}
        stm     lr, {r0-r12}
        str     sp, [lr, #52]
        mrs     r0, cpsr
        and     r0, r0, #0xF8000000
        str     r0, [lr, #56]
        ldr     r2, =saved
        ldr     sp, [r2, #8]
        pop     {r4-r11, pc}
        .ltorg
        .bss
        .balign 8
saved:  .space  12
        .globl  onqemu
onqemu: .space  4
        .balign 8
        .space  65536
stackend:
