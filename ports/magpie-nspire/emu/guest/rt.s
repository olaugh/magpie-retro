@ what clang calls on an ARMv5TE without a library: division, memory. (There is no compiler-rt for this target here.)
        .syntax unified
        .arm
        .text
        .macro  func n
        .globl  \n
        .type   \n,%function
\n:
        .endm
@ r0 / r1 -> r0, the rest r1. By 0: 0, the rest r0
        func    __aeabi_uidivmod
        func    __aeabi_uidiv
        cmp     r1, #0
        moveq   r1, r0
        moveq   r0, #0
        bxeq    lr
        cmp     r0, r1
        movlo   r1, r0
        movlo   r0, #0
        bxlo    lr
        clz     r2, r1
        clz     r3, r0
        sub     r3, r2, r3              @ 0 to 31: the first shift
        rsb     r3, r3, #31
        add     r3, r3, r3, lsl #1      @ three instructions a step
        mov     r2, #0
        add     pc, pc, r3, lsl #2
        nop
        .irp    s,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0
        cmp     r0, r1, lsl #\s
        subhs   r0, r0, r1, lsl #\s
        adc     r2, r2, r2
        .endr
        mov     r1, r0
        mov     r0, r2
        bx      lr
        func    __aeabi_idivmod
        func    __aeabi_idiv
        push    {r4, lr}
        eor     r4, r0, r1
        mov     r12, r0
        cmp     r0, #0
        rsbmi   r0, r0, #0
        cmp     r1, #0
        rsbmi   r1, r1, #0
        bl      __aeabi_uidiv
        cmp     r4, #0
        rsbmi   r0, r0, #0
        cmp     r12, #0
        rsbmi   r1, r1, #0
        pop     {r4, pc}
@ r0:r1 / r2:r3 -> r0:r1, the rest r2:r3
        func    __aeabi_uldivmod
        push    {r4-r8, lr}
        mov     r4, #0
        mov     r5, #0
        mov     r8, #64
1:      adds    r0, r0, r0
        adcs    r1, r1, r1
        adcs    r4, r4, r4
        adc     r5, r5, r5
        subs    r6, r4, r2
        sbcs    r7, r5, r3
        movhs   r4, r6
        movhs   r5, r7
        orrhs   r0, r0, #1
        subs    r8, r8, #1
        bne     1b
        mov     r2, r4
        mov     r3, r5
        pop     {r4-r8, pc}
        func    __aeabi_ldivmod
        push    {r4, r5, r6, lr}
        eor     r4, r1, r3
        mov     r5, r1
        cmp     r1, #0
        bge     1f
        rsbs    r0, r0, #0
        rsc     r1, r1, #0
1:      cmp     r3, #0
        bge     2f
        rsbs    r2, r2, #0
        rsc     r3, r3, #0
2:      bl      __aeabi_uldivmod
        cmp     r4, #0
        bge     3f
        rsbs    r0, r0, #0
        rsc     r1, r1, #0
3:      cmp     r5, #0
        popge   {r4, r5, r6, pc}
        rsbs    r2, r2, #0
        rsc     r3, r3, #0
        pop     {r4, r5, r6, pc}
        func    __aeabi_lmul
        mul     r3, r0, r3
        mla     r1, r2, r1, r3
        umull   r12, r3, r0, r2
        mov     r0, r12
        add     r1, r1, r3
        bx      lr
        func    __aeabi_llsl
        subs    r3, r2, #32
        rsb     r12, r2, #32
        lslpl   r1, r0, r3
        lslmi   r1, r1, r2
        orrmi   r1, r1, r0, lsr r12
        lsl     r0, r0, r2
        bx      lr
        func    __aeabi_llsr
        subs    r3, r2, #32
        rsb     r12, r2, #32
        lsrpl   r0, r1, r3
        lsrmi   r0, r0, r2
        orrmi   r0, r0, r1, lsl r12
        lsr     r1, r1, r2
        bx      lr
        func    __aeabi_lasr
        subs    r3, r2, #32
        rsb     r12, r2, #32
        asrpl   r0, r1, r3
        lsrmi   r0, r0, r2
        orrmi   r0, r0, r1, lsl r12
        asr     r1, r1, r2
        bx      lr
        func    __aeabi_memclr8
        func    __aeabi_memclr4
        func    __aeabi_memclr
        mov     r2, r1
        mov     r1, #0
        b       fill
        func    __aeabi_memset8
        func    __aeabi_memset4
        func    __aeabi_memset
        mov     r3, r1
        mov     r1, r2
        mov     r2, r3
        b       fill
        func    memset
fill:   mov     r12, r0
        cmp     r2, #16
        blo     3f
1:      tst     r12, #3
        strbne  r1, [r12], #1
        subne   r2, r2, #1
        bne     1b
        and     r1, r1, #255
        orr     r1, r1, r1, lsl #8
        orr     r1, r1, r1, lsl #16
        mov     r3, r1
        subs    r2, r2, #16
        blo     25f
        push    {r4, r5}
        mov     r4, r1
        mov     r5, r1
2:      stm     r12!, {r1, r3, r4, r5}
        subs    r2, r2, #16
        bhs     2b
        pop     {r4, r5}
25:     add     r2, r2, #16
3:      subs    r2, r2, #1
        strbhs  r1, [r12], #1
        bhi     3b
        bx      lr
        func    __aeabi_memmove8
        func    __aeabi_memmove4
        func    __aeabi_memmove
        func    memmove
        cmp     r0, r1
        bls     memcpy
        add     r3, r1, r2
        cmp     r0, r3
        bhs     memcpy
1:      subs    r2, r2, #1
        ldrbhs  r3, [r1, r2]
        strbhs  r3, [r0, r2]
        bhi     1b
        bx      lr
        func    __aeabi_memcpy8
        func    __aeabi_memcpy4
        func    __aeabi_memcpy
        func    memcpy
        mov     r12, r0
        cmp     r2, #16
        blo     3f
        eor     r3, r0, r1
        tst     r3, #3
        bne     3f
1:      tst     r12, #3
        ldrbne  r3, [r1], #1
        strbne  r3, [r12], #1
        subne   r2, r2, #1
        bne     1b
        subs    r2, r2, #16
        blo     25f
        push    {r4, r5, r6}
2:      ldm     r1!, {r3, r4, r5, r6}
        subs    r2, r2, #16
        stm     r12!, {r3, r4, r5, r6}
        bhs     2b
        pop     {r4, r5, r6}
25:     add     r2, r2, #16
3:      subs    r2, r2, #1
        ldrbhs  r3, [r1], #1
        strbhs  r3, [r12], #1
        bhi     3b
        bx      lr
        func    memcmp
1:      subs    r2, r2, #1
        movlo   r0, #0
        bxlo    lr
        ldrb    r3, [r0], #1
        ldrb    r12, [r1], #1
        subs    r3, r3, r12
        beq     1b
        mov     r0, r3
        bx      lr
