; What the engine needs in bank 127 (llvm-mos assembler). Whoever links defines BANK_CONST (C's constants at $C000) and the bank numbers of the lexicon (LVBANK, WKBANK, from map.inc),
; and keeps in curg ($91) the bank of the C code that runs, $80 | bank: here it is what the windows go back to. The jump at $FFE0 is where the search finds nerf_place
        .set ramb, 0x90
        .set curg, 0x91
        .set limp, 0x6E
        .set stopped, 0x8D
        .set ntop_, 0x8E
        .set left, 0xAC
        .set cutkey, 0xAE
        .set sqc, 0x60          ; c, SB of eng.inc
        .set SB, 0x20
        .section .fix,"ax",@progbits
        .globl e_call, e_fits, rom_byte, leaf_at, wk_at, e_place_c, e_tick
; u8 e_call(u8 what)
e_call: tax
        cpx #2
        lda #0x80 + 123
        bcc 1f
        lda #0x80 + 124
1:      sta 0x5116
        jsr 2f
back:   tay                     ; the windows as C has them
        lda curg
        sta 0x5114
        clc
        adc #1
        sta 0x5115
        lda #0x80 + BANK_CONST
        sta 0x5116
        lda #0
        sta ramb
        sta 0x5113
        ldx #0
        tya
        rts
2:      lda ehi,x
        pha
        lda elo,x
        pha
        rts
; u8 e_fits(u8 d, u8 letter, u8 sq)
e_fits: ldy #0x80 + 124
        sty 0x5116
        ldy __rc2
        jsr 0xC012
        jmp back
; u8 rom_byte(u8 bank, u16 at): x low, rc2 high
rom_byte:
        stx __rc4
        ldx __rc2
rb:     ora #0x80
        sta 0x5114
        stx __rc5
        ldy #0
        lda (__rc4),y
        ldx curg
        stx 0x5114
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
        asl
        rol __rc4
        asl
        rol __rc4
        ldx __rc4
        rts
rd32:   sta __rc4
        sty __rc6
        txa
        lsr
        lsr
        lsr
        lsr
        lsr
        sta __rc7
        lda __rc2
        asl
        asl
        asl
        ora __rc7
        clc
        adc __rc6
        pha
        txa
        and #0x1F
        ora #0x80
        tax
        pla
        jmp rb
; the search has found a play and a rated player moves: nerf_place(play). The search's $00-$1F go aside, C's stack comes back; then all as before. The walk goes on in the bank of its square
e_place_c:
        txa                     ; the bank of the caller, $80 up
        pha
        lda ramb
        pha
        lda #0
        sta ramb
        sta 0x5113
        ldx #31
1:      lda 0,x
        sta 0x6730,x
        dex
        bpl 1b
        lda 0x6710              ; zsave: C's stack pointer
        sta __rc0
        lda 0x6711
        sta __rc1
        lda curg
        sta 0x5114
        clc
        adc #1
        sta 0x5115
        lda #0x80 + BANK_CONST
        sta 0x5116
        lda #0xC2               ; Q
        sta __rc2
        lda #0x07
        sta __rc3
        jsr nerf_place
        sta 0x6750
        stx 0x6751
        ldx #31
2:      lda 0x6730,x
        sta 0,x
        dex
        bpl 2b
        ldx sqc
        lda SB,x
        sta 0x5114
        ldy 0x6750
        ldx 0x6751
        pla
        sta ramb
        sta 0x5113
        pla
        sta 0x5116
        tya
        rts
; in the interrupt, once a frame, A: the buttons held. left is not 0 only while a search runs. Changes A
e_tick: and cutkey
        tay
        lda left
        ora left+1
        beq 9f
        lda stopped
        bne 4f
        tya
        bne 3f
        lda left
        bne 1f
        dec left+1
1:      dec left
        lda left
        ora left+1
        bne 9f
        inc left                ; stays alive until the search has ended
        lda ntop_
        beq 9f                  ; no play yet: until there is one
        lda #1
        .byte 0x2C
3:      lda #2
        sta stopped
4:      lda #0                  ; no square is worth reaching. Every frame, for the search may just have set it. Not lim: loops end there
        sta limp
9:      rts
        .section .rodata.fix,"a",@progbits
elo:    .byte 0xFF, 2, 0xFF, 2, 5, 8, 0xB, 0xE
ehi:    .byte 0xBF, 0xC0, 0xBF, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0
        .section .placejmp,"ax",@progbits       ; at $FFE0
        jmp e_place_c
