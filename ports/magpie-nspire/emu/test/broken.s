@ broken0.elf to broken5.elf: each does something that must be caught and named. WHICH is chosen by the build
        .syntax unified
        .arm
        .globl main
        .type main,%function
main:   mov     r4, #0x1000
        .if WHICH == 0
        ldr     r0, [r4]                @ outside the RAM
        .elseif WHICH == 1
        add     r4, sp, #0
        sub     r4, r4, #63
        ldr     r0, [r4]                @ not aligned
        .elseif WHICH == 2
        .inst   0xE7F000F0              @ no such instruction
        .elseif WHICH == 3
        bx      r4                      @ a wild jump
        .elseif WHICH == 4
        svc     #99
        .elseif WHICH == 5
        mov     r0, #0x20000000
        svc     #8                      @ a picture outside the RAM
        .else
        mov     r0, #7
        .endif
        bx      lr
