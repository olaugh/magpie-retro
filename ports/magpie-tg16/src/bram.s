; br_get(u16 at, void *to, u16 n), br_put(u16 at, const void *from, u16 n): the backup RAM stands at $C000 (the constants' window) while they run, open and at the slow speed; no interrupt then
        .section .hw,"ax",@progbits
        .globl br_get, br_put
br_get: jsr bopen
1:      lda (__rc6),y
        sta (__rc2),y
        jsr bnext
        bne 1b
        beq bshut
br_put: jsr bopen
1:      lda (__rc2),y
        sta (__rc6),y
        jsr bnext
        bne 1b
bshut:  Plda 0x1803             ; locked again
        csh
        lda #BANK_CONST
        tam #0x40
        cli
        rts
bopen:  sei
        csl
        sta __rc6
        txa
        ora #0xC0
        sta __rc7
        lda #0xF7
        tam #0x40
        lda #0x80
        Psta 0x1807
        cly
        rts
bnext:  iny
        bne 1f
        inc __rc3
        inc __rc7
1:      lda __rc4
        bne 2f
        dec __rc5
2:      dec __rc4
        lda __rc4
        ora __rc5
        rts
