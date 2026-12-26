| The start: at $802000 in the cartridge. Stops Tom's and Jerry's processors, copies the program to DRAM (it runs from there: a fetch from the cartridge takes the 68000 twice as long), and enters it
    .section .boot, "ax"
    .globl  _start
_start:
    move.w  #0x2700, %sr
    move.l  #0x00070007, %d0
    move.l  %d0, 0xF0210C               | G_END, D_END: big endian, both halves as Atari's own start has them
    move.l  %d0, 0xF1A10C
    move.w  #0xFFFF, 0xF0004E           | no video interrupt yet
    moveq   #0, %d0
    move.l  %d0, 0xF02114
    move.l  %d0, 0xF1A114
    move.l  %d0, 0xF1A100
    move.l  #0x1FFFF0, %sp
    lea     _load, %a0
    lea     _text, %a1
    move.l  #_data_end, %d0
    sub.l   %a1, %d0
    lsr.l   #2, %d0
1:  move.l  (%a0)+, (%a1)+
    subq.l  #1, %d0
    bne.s   1b
    lea     _bss, %a1
    move.l  #_bss_end, %d0
    sub.l   %a1, %d0
    lsr.l   #2, %d0
2:  clr.l   (%a1)+
    subq.l  #1, %d0
    bne.s   2b
    lea     0x8, %a0                    | every exception stops, with its place in `trapped'
    move.w  #253, %d0
3:  move.l  #caught, (%a0)+
    dbra    %d0, 3b
    move.l  #frame, 0x100
    jmp     main

    .text
    .globl  frame, trapped
caught:                                 | the exception's frame, five words, is kept
    move.w  #0x2700, %sr
    move.l  (%sp)+, trapped
    move.l  (%sp)+, trapped+4
    move.w  (%sp)+, trapped+8
    move.l  (%sp)+, trapped+10
9:  bra.s   9b

| the picture's interrupt: the object list anew, for the object processor uses it up; the buttons; the count
frame:
    movem.l %d0-%d2/%a0-%a1, -(%sp)
    move.w  0xF000E0, %d0
    btst    #0, %d0
    beq.s   8f
    lea     objects, %a0
    movea.l list_at, %a1
    move.l  (%a0)+, (%a1)+
    move.l  (%a0)+, (%a1)+
    move.l  (%a0)+, (%a1)+
    move.l  (%a0)+, (%a1)+
    addq.l  #1, fields
    jsr     pad_read
8:  move.w  #0x0202, 0xF10020           | the signal processor's, by way of Jerry
    move.w  #0x1F13, 0xF000E0           | all acknowledged, the picture's and the graphics processor's allowed
    move.w  #0, 0xF000E2
    movem.l (%sp)+, %d0-%d2/%a0-%a1
    rte

    .bss
    .balign 4
trapped: .space 16
