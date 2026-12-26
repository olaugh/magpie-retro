; fixed places. Zero page 0x00-0x1F: the compiler's registers; 0x90-0xAF: the interrupt's and the banks' state; 0xD0-0xFF: scratch of the drawing
        .macro ZP name, at
        .globl \name
        .set \name, \at
        .endm
        ZP ramb, 0x90           ; the RAM bank in the window: the interrupt puts it back
        ZP curg, 0x91           ; the bank of C's code (with bit 7), the first of two
        ZP fa, 0x92
        ZP fv, 0x93
        ZP frames, 0x95
        ZP padv, 0x97
        ZP taps, 0x98
        ZP busyv, 0x99
        ZP bt, 0x9A
        ZP doty, 0x9B
        ZP bufn, 0x9C           ; cells in the list for the next blank
        ZP dma, 0x9D            ; the sprites have changed
        ZP palf, 0x9E           ; the colors have changed
        ZP blast, 0x9F          ; hands off the picture unit
        ZP maskv, 0xA0
        ZP anyd, 0xA1           ; cells to look at
        ZP anydf, 0xA2          ; cells that looked the same
        ZP ap, 0xA3
        ZP vec, 0xA5
        .ifdef GAME
        ZP rowfrom, 0x67B0      ; where to begin with the cells that looked the same. In RAM bank 0: the engine has 0xA8
        .else
        ZP rowfrom, 0xA8
        .endif
        ZP hold, 0xA7           ; the sprites are being changed
        .set dx, 0xD0
        .set dy, 0xD1
        .set dh, 0xD2
        .set code, 0xD3
        .set iv0, 0xD4
        .set iv1, 0xD5
        .set p0, 0xD6
        .set p1, 0xD8
        .set q0, 0xDA
        .set q1, 0xDC
        .set sp0, 0xDE
        .set vec2, 0xE0
        .set cx0, 0xE2
        .set cx1, 0xE3
        .set cy0, 0xE4
        .set cy1, 0xE5
        .set m0, 0xE6
        .set m1, 0xE7
        .set mk, 0xE8
        .set r0, 0xE9
        .set r1, 0xEA
        .set n0, 0xEB
        .set t0, 0xEC
        .set t1, 0xED
        .set cnt, 0xEE
        .set want, 0xEF
        .set row, 0xF0
        .set col, 0xF1
        .set rowhi, 0xF2
        .set rowbank, 0xF3
        .set PALS, 0x7ED0       ; 32 colors, then the one shown while the picture is off
        .set OAM, 0x7F00
        .set DOTS, 4            ; the sprites of the dots: 4 to 6
        .set ROWD, 0x7FC0       ; bank 7: rows of cells with something changed
        .set ROWF, 0x7FE0       ; and with something that looked the same
