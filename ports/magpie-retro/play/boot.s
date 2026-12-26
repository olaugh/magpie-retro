| Genesis start-up, header, interrupts
    .text
    .globl _start, vsync
_start:
    .long 0x00FFFFF0, entry
    .rept 26
    .long fault
    .endr
    .long fault, fault, blank, fault
    .rept 32
    .long fault
    .endr
    .ascii "SEGA MEGA DRIVE "
    .ascii "(C)MAGPIE 2026  "
    .ascii "MAGPIE CROSSWORD GAME                           "
    .ascii "MAGPIE CROSSWORD GAME                           "
    .ascii "GM MAGPIE01-00"
    .word 0
    .ascii "J               "
    .long 0, 0x003FFFFF, 0x00FF0000, 0x00FFFFFF
    .ascii "RA"                             | battery RAM in the odd bytes
    .byte 0xF8, 0x20
    .long 0x00200001, 0x0020FFFF
    .ascii "                                                    "
    .ascii "JUE             "
entry:
    move.w  #0x2700, %sr
    move.b  #2, 0xA130F1            | the ROM, not the battery RAM: RESET may have come while that was in
    move.b  0xA10001, %d0
    andi.b  #15, %d0
    beq.s   1f
    move.l  #0x53454741, 0xA14000
1:  tst.w   0xC00004
    lea     0xFF0000, %a0
    move.w  #0x3FFF, %d0
2:  clr.l   (%a0)+
    dbra    %d0, 2b
    lea     _data_load, %a0
    lea     _data_start, %a1
    lea     _data_end, %a2
3:  cmpa.l  %a2, %a1
    bcc.s   4f
    move.w  (%a0)+, (%a1)+
    bra.s   3b
4:  move.w  #0x100, 0xA11100        | hold the Z80, silence the PSG
    move.w  #0x100, 0xA11200
    lea     0xC00011, %a0
    move.b  #0x9F, (%a0)
    move.b  #0xBF, (%a0)
    move.b  #0xDF, (%a0)
    move.b  #0xFF, (%a0)
    move.b  #0x40, 0xA10009
    move.b  #0x40, 0xA10003
    lea     0xFFFFF0, %sp
    jsr     main
5:  bra.s   5b
fault:
    move.l  #0xC0000000, 0xC00004
    move.w  #0x000E, 0xC00000
6:  bra.s   6b
| once a frame: count it, read the pad (SACB RLDU, 1 = pressed)
blank:
    movem.l %d0-%d1/%a0, -(%sp)
    addq.l  #1, frames
    lea     0xA10003, %a0
    move.b  #0x40, (%a0)
    nop
    nop
    move.b  (%a0), %d0
    move.b  #0, (%a0)
    nop
    nop
    nop
    move.b  (%a0), %d1
    move.b  #0x40, (%a0)
    andi.b  #0x3F, %d0
    andi.b  #0x30, %d1
    lsl.b   #2, %d1
    or.b    %d1, %d0
    not.b   %d0
    move.b  %d0, pad
    or.b    %d0, taps
    movem.l (%sp)+, %d0-%d1/%a0
    rte
    .section .lex, "a"
    .incbin "build/lex.bin"
    .balign 2
    .globl leaves
leaves:
    .incbin "build/lvs.bin"
    .globl wknow
wknow:
    .incbin "build/wk.bin"
