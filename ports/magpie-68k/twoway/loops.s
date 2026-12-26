| The inner loops by arc format, and their clocks on a bare 68000. loops.sh runs this in the emulator of magpie-68k/engine/tools/r68.cpp
| The registers are those of magpie-68k/engine/src/search68.s: a0 past the arc read, d0 the arc, d7 the letters to try, a3 the letters + 1, a4 the children
    .set CLK, 0xFF0008
    .set N, 1000
    .macro TIME name
    move.l  CLK, -(%sp)
    jsr     \name
    move.l  CLK, %d4
    sub.l   (%sp)+, %d4
    move.l  %d4, %d0
    jsr     print
    .endm
    .text
    .globl  _start
_start:
    lea     data, %a0               | N arcs that do not fit, the last ends the list
    move.w  #N-2, %d0
1:  move.b  #1, (%a0)+
    dbra    %d0, 1b
    move.b  #0x41, (%a0)
    lea     long, %a0
    move.w  #N-2, %d0
1:  move.l  #1, (%a0)+
    dbra    %d0, 1b
    move.l  #0x41, (%a0)
    lea     bits, %a0
    move.w  #N*21/8-1, %d0
1:  clr.b   (%a0)+
    dbra    %d0, 1b
    move.l  #-1, %d0
    move.b  %d0, (%a0)+
    move.b  %d0, (%a0)+
    move.b  %d0, (%a0)+
    move.b  %d0, (%a0)+
    TIME    scan3
    TIME    scan4
    TIME    scanac
    TIME    child3
    TIME    child3r
    TIME    child4
    TIME    aclocal
    TIME    acpop
    TIME    acesc
    move.l  #0, 0xFF0004
print:                              | d0 / 100 on a line, unsigned
    lea     buf+12, %a1
    move.b  #10, -(%a1)
1:  move.l  %d0, %d1
    clr.w   %d1
    swap    %d1
    divu    #10, %d1
    move.w  %d1, %d2
    swap    %d2
    move.w  %d0, %d1
    divu    #10, %d1
    move.w  %d1, %d2
    swap    %d1
    add.b   #'0', %d1
    move.b  %d1, -(%a1)
    move.l  %d2, %d0
    bne.s   1b
2:  move.b  (%a1)+, %d1
    move.b  %d1, 0xFF0000
    cmp.b   #10, %d1
    bne.s   2b
    rts
| ---- one plane of letters (H E A letter), one of children: 3 bytes an arc
scan3:
    lea     data, %a0
    moveq   #0, %d7
1:  move.b  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   2f
    add.b   %d0, %d0
    bpl.s   1b
2:  rts
| the child: H says it is in the next of three regions (as search68.s)
child3:
    lea     data+1, %a3
    lea     long, %a4
    lea     data+1, %a0
    move.l  #0x10000, %d6
    move.w  #N-1, %d3
    moveq   #1, %d0
1:  move.l  %a0, %d1
    sub.l   %a3, %d1
    move.l  %d1, %d2
    add.l   %d1, %d1
    move.w  2(%a4,%d1.l), %d2
    beq     9f
    tst.b   %d0
    bpl.s   8f
    add.l   %d6, %d2
8:  lea     -1(%a3,%d2.l), %a1
    dbra    %d3, 1b
9:  rts
| the child when a table by the arc's whole byte holds the region's first list: four regions, whatever their size (mkdawg4.cpp)
child3r:
    lea     data+1, %a3
    lea     long, %a4
    lea     table, %a5
    lea     data+1, %a0
    move.w  #N-1, %d3
    moveq   #1, %d0
1:  move.l  %a0, %d1
    sub.l   %a3, %d1
    add.l   %d1, %d1
    moveq   #0, %d2
    move.w  2(%a4,%d1.l), %d2
    beq     9f
    moveq   #0, %d1
    move.b  %d0, %d1
    add.w   %d1, %d1
    add.w   %d1, %d1
    movea.l (%a5,%d1.w), %a1
    adda.l  %d2, %a1
    dbra    %d3, 1b
9:  rts
| ---- 4 bytes: the child's place in bytes << 8 | E A letter
scan4:
    lea     long, %a0
    moveq   #0, %d7
1:  move.l  (%a0)+, %d0
    btst    %d0, %d7
    bne.s   2f
    add.b   %d0, %d0
    bpl.s   1b
2:  rts
child4:
    lea     long, %a3
    move.w  #N-1, %d3
    move.l  #0x12341, %d0
1:  move.l  %d0, %d1
    lsr.l   #8, %d1
    beq     9f
    lea     (%a3,%d1.l), %a1
    dbra    %d3, 1b
9:  rts
| ---- arc-compressed, records of 21 bits, least bit first; d6 the bit where the record's upper byte (letter acc end flag) starts
scanac:
    lea     bits, %a3
    moveq   #13, %d6
    moveq   #21, %d5
    moveq   #0, %d7
1:  move.l  %d6, %d1
    lsr.l   #3, %d1
    move.b  1(%a3,%d1.l), %d0
    lsl.w   #8, %d0
    move.b  (%a3,%d1.l), %d0
    moveq   #7, %d1
    and.w   %d6, %d1
    lsr.w   %d1, %d0
    add.l   %d5, %d6
    move.b  %d0, %d1
    lsr.b   #3, %d1
    btst    %d1, %d7
    bne.s   2f
    btst    #1, %d0
    beq.s   1b
2:  rts
    .macro FIELD                    | d1 = the 13 bits that start at bit d6
    move.l  %d6, %d2
    lsr.l   #3, %d2
    lea     (%a3,%d2.l), %a1
    moveq   #0, %d1
    move.b  2(%a1), %d1
    swap    %d1
    move.b  1(%a1), %d1
    lsl.w   #8, %d1
    move.b  (%a1), %d1
    moveq   #7, %d2
    and.w   %d6, %d2
    lsr.l   %d2, %d1
    andi.w  #0x1FFF, %d1
    .endm
aclocal:                            | a child near by: the record's number +- half the field, times 21 bits
    lea     bits, %a3
    move.w  #N-1, %d3
    moveq   #0, %d6
1:  FIELD
    lsr.w   #1, %d1
    bcc.s   2f
    not.w   %d1
2:  muls    #21, %d1
    add.l   %d6, %d1
    move.l  %d1, %a0
    moveq   #21, %d1
    add.l   %d1, %d6
    dbra    %d3, 1b
    rts
acpop:                              | one of the popular: a table of bit places, made when the graph is loaded
    lea     bits, %a3
    lea     table, %a5
    move.w  #N-1, %d3
    moveq   #0, %d6
1:  FIELD
    add.w   %d1, %d1
    add.w   %d1, %d1
    movea.l (%a5,%d1.w), %a0
    moveq   #21, %d1
    add.l   %d1, %d6
    dbra    %d3, 1b
    rts
acesc:                              | an escape: its rank by the directory and the bits set before it (8 bytes a block, 4 on average), then the table of targets
    lea     bits, %a3
    lea     table, %a5
    move.w  #N-1, %d3
    moveq   #0, %d6
1:  FIELD
    move.l  %d6, %d1                | the record's number is wanted: kept beside its place in a real walk; here the same number of steps
    lsr.l   #6, %d1
    add.l   %d1, %d1
    add.l   %d1, %d1
    move.l  (%a5,%d1.w), %d2
    lea     (%a5,%d1.l), %a1
    moveq   #0, %d1
    .rept 4
    move.b  (%a1)+, %d1
    move.b  (%a5,%d1.w), %d1
    add.w   %d1, %d2
    .endr
    moveq   #7, %d0
    and.w   %d6, %d0
    move.b  (%a1), %d1
    and.b   (%a5,%d0.w), %d1
    move.b  (%a5,%d1.w), %d1
    add.w   %d1, %d2
    moveq   #0, %d1
    move.w  %d2, %d1
    add.l   %d1, %d1
    add.l   %d1, %d1
    movea.l (%a5,%d1.l), %a0
    moveq   #21, %d1
    add.l   %d1, %d6
    dbra    %d3, 1b
    rts
    .bss
    .align 2
buf:   .space 16
data:  .space 1200
long:  .space 5000
bits:  .space 4000
table: .space 20000
