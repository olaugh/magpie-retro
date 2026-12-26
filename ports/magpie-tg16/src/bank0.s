; Bank 0, always at $E000 (llvm-mos assembler): start, interrupts, the calls between banks. Whoever links gives G0 .. the first bank of each group of C (32 KB at $4000), BANK_CONST (constants at $C000),
; LVBANK and WKBANK. curg: the group that runs, what the windows go back to
; ports: this assembler and compiler take any address whose low byte is under $100 .. for zero page, which is RAM here. So a port is written as bytes
        .macro Plda a
        .byte 0xAD
        .word \a
        .endm
        .macro Psta a
        .byte 0x8D
        .word \a
        .endm
        .macro Pstx a
        .byte 0x8E
        .word \a
        .endm
        .macro Pstz a
        .byte 0x9C
        .word \a
        .endm
        .set curg, 0x91
        .set fa, 0x92
        .set fv, 0x93           ; 2
        .set frames, 0x95       ; 2
        .set held, 0x97
        .set limp, 0x6E
        .set stopped, 0x8D
        .set ntopz, 0x8E
        .set left, 0xAC
        .set cutkey, 0xAE
        .set sqc, 0x60          ; c, SB of eng.inc
        .set SB, 0x20
        .set ZS, 0x2F10         ; zsave
        .section .fix,"ax",@progbits
        .globl e_call, e_fits, rom_byte, leaf_at, wk_at, e_place_c, v_ticks, farcall, setg, t_now
; A: the first bank of a group. Changes A
setg:   sta mos8(curg)
setg1:  tam #0x04
        inc a
        tam #0x08
        inc a
        tam #0x10
        inc a
        tam #0x20
        rts
; u8 e_call(u8 what)
e_call: tax
        lda #4
        tam #0x20
        cpx #2
        lda #2                  ; E3BANK
        bcc 1f
        lda #3                  ; E2BANK
1:      tam #0x40
        jsr 2f
back:   tay                     ; the windows as C has them
        lda mos8(curg)
        jsr setg1
        lda #BANK_CONST
        tam #0x40
        ldx #0
        tya
        rts
2:      lda ehi,x
        pha
        lda elo,x
        pha
        rts
; u8 e_fits(u8 d, u8 letter, u8 sq)
e_fits: ldy #3
        say                     ; Y: d
        tam #0x40
        tya
        ldy __rc2
        jsr 0xC012
        jmp back
; u8 rom_byte(u8 bank, u16 at): x low, rc2 high (0x40 up)
rom_byte:
        stx __rc4
        ldx __rc2
rb:     tam #0x04
        stx __rc5
        ldy #0
        lda (__rc4),y
        tax
        lda mos8(curg)
        tam #0x04
        txa
        ldx #0
        rts
; u8 wk_at(u32 i); s16 leaf_at(u32 i)
wk_at:  ldy #WKBANK
        bne rd32
leaf_at: ldy #LVBANK
        jsr rd32
        ldx #0
        cmp #0x80
        bcc 1f
        dex
1:      stx __rc4
        asl a
        rol __rc4
        asl a
        rol __rc4
        ldx __rc4
        rts
rd32:   sta __rc4
        sty __rc6
        txa
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        sta __rc7
        lda __rc2
        asl a
        asl a
        asl a
        ora __rc7
        clc
        adc __rc6
        bpl 1f
        sec                     ; the last banks of CSW24's table: at 0x1A
        sbc #102
1:      pha
        txa
        and #0x1F
        ora #0x40
        tax
        pla
        jmp rb
; the search has found a play and a rated player moves: nerf_place(play). The search's $00-$1F go aside, C's stack comes back; then all as before. The walk goes on in the bank of its square
e_place_c:
        txa                     ; the bank of the caller
        pha
        ldx #31
1:      lda mos8(0),x
        sta 0x2F30,x
        dex
        bpl 1b
        lda ZS                  ; C's stack pointer
        sta __rc0
        lda ZS+1
        sta __rc1
        lda mos8(curg)
        jsr setg1
        lda #BANK_CONST
        tam #0x40
        lda #0xD0               ; Q
        sta __rc2
        lda #0x27
        sta __rc3
        jsr nerf_place
        sta 0x2F50
        stx 0x2F51
        ldx #31
2:      lda 0x2F30,x
        sta mos8(0),x
        dex
        bpl 2b
        ldx mos8(sqc)
        lda mos8(SB),x
        tam #0x04
        lda #4
        tam #0x20
        pla
        tam #0x40
        lda 0x2F50
        ldx 0x2F51
        rts
; in the interrupt, once a frame, A: the buttons held. left is not 0 only while a search runs. Changes A, Y
e_tick: and mos8(cutkey)
        tay
        lda mos8(left)
        ora mos8(left+1)
        beq 9f
        lda mos8(stopped)
        bne 4f
        tya
        bne 3f
        lda mos8(left)
        bne 1f
        dec mos8(left+1)
1:      dec mos8(left)
        lda mos8(left)
        ora mos8(left+1)
        bne 9f
        inc mos8(left)          ; stays alive until the search has ended
        lda mos8(ntopz)
        beq 9f                  ; no play yet: until there is one
        lda #1
        bra 5f
3:      lda #2
5:      sta mos8(stopped)
4:      stz mos8(limp)          ; no square is worth reaching. Every frame, for the search may just have set it. Not lim: loops end there
9:      rts
v_ticks: ldx mos8(frames+1)
        lda mos8(frames)
        cpx mos8(frames+1)
        bne v_ticks
        rts
; time in 1024 clocks of the processor (7.16 MHz): 143 microseconds. The timer runs with 128
t_now:  sei
        Plda 0x0C00       ; counts down from 127
        and #0x7F
        eor #0x7F
        sta __rc2
        Plda 0x1403       ; it has just come round and the interrupt is still to come: again
        and #4
        beq 1f
        cli
        nop
        bra t_now
1:      lda thi+1
        lsr a
        lda thi
        ror a
        tax
        lda #0
        ror a
        ora __rc2
        cli
        rts
farcall: sta mos8(fa)
        lda mos8(curg)
        pha
        lda faradr,y
        sta mos8(fv)
        lda faradr+1,y
        sta mos8(fv+1)
        lda fargrp,y
        jsr setg
        lda mos8(fa)
        jsr 2f
        sta mos8(fa)
        pla
        jsr setg
        lda mos8(fa)
        rts
2:      jmp (fv+0x2000)
tirq:   pha
        Psta 0x1403
        inc thi
        bne 1f
        inc thi+1
1:      pla
irq:    rti
        .section .rodata.fix,"a",@progbits
elo:    .byte 0xFF, 2, 0xFF, 2, 5, 8, 0xB, 0xE
ehi:    .byte 0xBF, 0xC0, 0xBF, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0
        .section .placejmp,"ax",@progbits       ; at $FFE0
        jmp e_place_c
        .section .bss.thi,"aw",@nobits
        .globl thi
thi:    .fill 2
