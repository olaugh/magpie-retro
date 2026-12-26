| Neo Geo: vectors, header, the jobs the system ROM asks for, the frame interrupt
    .text
    .globl  _start, romsize, vbl
_start:
    .long   0x0010F300, 0x00C00402          | the stack, and the system ROM's entries for reset and faults
    .long   0x00C00408, 0x00C0040E, 0x00C00414
    .rept   4
    .long   0x00C0041A
    .endr
    .long   0x00C00420, 0x00C00426, 0x00C00426
    .long   -1, -1, -1, 0x00C0042C
    .fill   8, 4, -1
    .long   0x00C00432, vbl, timer, 0
    .fill   4, 4, 0
    .fill   16, 4, -1
    .fill   16, 4, -1
    .org    0x100
    .ascii  "NEO-GEO\0"
    .word   0x2412                          | NGH number, BCD: not one of a released game that we know of; the cards and cabinets tell games apart by it
    .long   romsize
    .long   bram                            | MVS: the block the system ROM keeps in its backup RAM
    .word   BRAMSIZE
    .byte   2, 0                            | 2: no logo
    .long   dips, dips, dips
    jmp     user
    jmp     player_start
    jmp     demo_end
    jmp     coin_sound
    .org    0x182
    .long   code
    .long   0, 0, dips
code:                                       | the 61 words the system ROM looks for (public in the development wiki and in ngdevkit's ngdevkit-crt0.S)
    .word   0x7600, 0x4a6d, 0x0a14, 0x6600, 0x003c, 0x206d, 0x0a04, 0x3e2d, 0x0a08, 0x13c0, 0x0030, 0x0001, 0x3210, 0x0c01, 0x00ff, 0x671a
    .word   0x3028, 0x0002, 0xb02d, 0x0ace, 0x6610, 0x3028, 0x0004, 0xb02d, 0x0acf, 0x6606, 0xb22d, 0x0ad0, 0x6708, 0x5088, 0x51cf, 0xffd4
    .word   0x3607, 0x4e75, 0x206d, 0x0a04, 0x3e2d, 0x0a08, 0x3210, 0xe049, 0x0c01, 0x00ff, 0x671a, 0x3010, 0xb02d, 0x0ace, 0x6612, 0x3028
    .word   0x0002, 0xe048, 0xb02d, 0x0acf, 0x6606, 0xb22d, 0x0ad0, 0x6708, 0x5888, 0x51cf, 0xffd8, 0x3607, 0x4e75
dips:                                       | the settings an arcade's owner sees: a name of 16 letters, two times, two counts, ten lists; none used
    .ascii  "MAGPIE          "
    .word   0xFFFF, 0xFFFF
    .byte   0xFF, 0xFF
    .fill   10, 1, 0
    .even
| 0: first start: nothing to do, the block of the backup RAM starts as zeros. 1: logo. 2: demo, and on a home console all there is. 3: title, a coin is in
user:
    move.b  %d0, 0x300001
    move.b  0x10FDAE, %d0
    cmpi.b  #2, %d0
    bcs     first
    move    #0x2700, %sr
    lea     0x10F2FC, %sp                   | nullbios called us from an empty stack, and SYSTEM_RETURN goes back to that call: its address stays
    move.w  #7, 0x3C000C
    lea     _bss, %a0                       | bram is not in it: the system ROM has just filled that
    lea     _bss_end, %a1
1:  clr.l   (%a0)+
    cmpa.l  %a1, %a0
    bcs.s   1b
    lea     _data_load, %a0
    lea     _data, %a1
    lea     _data_end, %a2
2:  cmpa.l  %a2, %a1
    bcc.s   3f
    move.w  (%a0)+, (%a1)+
    bra.s   2b
3:  move.b  %d0, 0x3A001B                   | the cartridge's fix tiles
    move.b  %d0, 0x3A001F                   | palette bank 0
    move.b  %d0, 0x300001
    move    #0x2000, %sr
    jsr     main
    bra.s   3b
first:
    clr.w   bram+BRAMSIZE+2                 | save.c's two flags behind the block; request 0 comes when the power comes on
    jmp     0xC00444
player_start:                               | MVS: START was pressed and a credit is there. The game is free: nobody starts by this, so no credit is taken (wiki, PLAYER_START_subroutine)
    clr.b   0x10FDB4
demo_end:
coin_sound:
    rts
timer:
    move.w  #2, 0x3C000C
    rte
| once a frame: the watchdog, the pad, and the system ROM's own work
vbl:
    btst    #7, 0x10FD80                    | the system ROM is not done yet: its own
    bne.s   1f
    jmp     0xC00438
1:  movem.l %d0-%d7/%a0-%a6, -(%sp)
    move.w  #4, 0x3C000C
    move.b  %d0, 0x300001
    addq.l  #1, frames
    jsr     0xC0044A                        | SYSTEM_IO: pads, and on the arcade board coins and the START that calls player_start
    jsr     vframe
    movem.l (%sp)+, %d0-%d7/%a0-%a6
    rte
