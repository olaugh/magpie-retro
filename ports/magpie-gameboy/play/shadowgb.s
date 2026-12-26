; The bounds for the Game Boy's CPU: shadow_c, sright, grow and bound of common/engine.c in one.
; Page C1: +60 dsum, +70 keepval, +80 the line's squares, 8 bytes each: kind, word multiplier, points (word), points across (word)
        .module shadowgb
        .globl _shadow_run, _sh_at, _sh_left, _sh_keep, _sh_best
PG = 0xC1
        .area _HRAM
_sh_at::   .ds 1         ; the anchor's square, then the leftmost one taken
_sh_left:: .ds 1
_sh_keep:: .ds 1         ; -> keepval of the tiles left
_sh_best:: .ds 2         ; the best bound, its top bit turned over so that it compares as unsigned
sp_:    .ds 2            ; fixed points
sb_:    .ds 2            ; points across
sw_:    .ds 1            ; word multiplier
s1_:    .ds 1            ; -> dsum by free tiles, those on DL or better, those on TL
s2_:    .ds 1
s3_:    .ds 1
sr_:    .ds 1            ; the square after the anchor
        .area _HOME
; takes the square at HL, whose kind is A
        .macro GROW ?w1, ?w2, ?free, ?end
        ld b, a
        ldh a, (_sh_keep)
        sub #2
        ldh (_sh_keep), a
        inc l
        ld a, (hl+)
        dec a
        jr z, w1
        ld e, a
        ldh a, (sw_)
        ld d, a
        add a, a
        dec e
        jr z, w2
        add d
w2:     ldh (sw_), a
w1:     ld a, b
        cp #5
        jr nz, free
        ldh a, (sp_)
        add (hl)
        ldh (sp_), a
        inc l
        ldh a, (sp_+1)
        adc (hl)
        ldh (sp_+1), a
        inc l
        ldh a, (sb_)
        add (hl)
        ldh (sb_), a
        inc l
        ldh a, (sb_+1)
        adc (hl)
        ldh (sb_+1), a
        jr end
free:   ldh a, (s1_)
        inc a
        ldh (s1_), a
        ld a, b
        cp #3
        jr c, end
        ldh a, (s2_)
        inc a
        ldh (s2_), a
        ld a, b
        cp #4
        jr c, end
        ldh a, (s3_)
        inc a
        ldh (s3_), a
end:
        .endm
        .macro TILE             ; the points of the tile at HL
        inc l
        inc l
        ldh a, (sp_)
        add (hl)
        ldh (sp_), a
        inc l
        ldh a, (sp_+1)
        adc (hl)
        ldh (sp_+1), a
        .endm
_shadow_run::
        ld a, #0x03             ; -32000, turned over
        ldh (_sh_best+1), a
        xor a
        ldh (_sh_best), a
        ldh (sp_), a
        ldh (sp_+1), a
        ldh (sb_), a
        ldh (sb_+1), a
        inc a
        ldh (sw_), a
        ld a, #0x60
        ldh (s1_), a
        ldh (s2_), a
        ldh (s3_), a
        ldh a, (_sh_at)
        ld l, a
        add #8
        ldh (sr_), a
        ld h, #PG
        ld a, (hl)
        or a
        ret z
        GROW
        ldh a, (_sh_at)         ; tiles before the anchor are fixed
before: cp #0x80
        jr z, first
        sub #8
        ld l, a
        ld a, (hl)
        dec a
        jr nz, first
        ld a, l
        ldh (_sh_at), a
        ldh (_sh_left), a
        TILE
        ldh a, (_sh_at)
        jr before
first:
outer:  ldh a, (sp_)
        ld l, a
        ldh a, (sp_+1)
        ld h, a
        push hl
        ldh a, (sb_)
        ld l, a
        ldh a, (sb_+1)
        ld h, a
        push hl
        ldh a, (sw_)
        ld l, a
        ldh a, (s1_)
        ld h, a
        push hl
        ldh a, (s2_)
        ld l, a
        ldh a, (s3_)
        ld h, a
        push hl
        ldh a, (_sh_keep)
        ld h, a
        push hl
        ldh a, (sr_)
        ld c, a
walk:   ld h, #PG               ; C: the square
        ld l, c
        ld a, (hl)
        dec a
        jr nz, bound
        TILE
        ld a, c
        add #8
        ld c, a
        jr walk
bound:  ldh a, (s1_)
        ld l, a
        ld b, (hl)
        ldh a, (s2_)
        ld l, a
        ld a, (hl)
        add b
        ld b, a
        ldh a, (s3_)
        ld l, a
        ld a, (hl)
        add b
        ld e, a
        ldh a, (sp_)
        add e
        ld e, a
        ldh a, (sp_+1)
        adc #0
        ld d, a
        ld h, d
        ld l, e
        ldh a, (sw_)
        dec a
        jr z, once
times:  add hl, de
        dec a
        jr nz, times
once:   ldh a, (sb_)
        add l
        ld l, a
        ldh a, (sb_+1)
        adc h
        ld h, a
        add hl, hl
        add hl, hl
        add hl, hl
        ldh a, (_sh_keep)
        ld e, a
        ld d, #PG
        ld a, (de)
        add l
        ld l, a
        inc e
        ld a, (de)
        adc h
        xor #0x80
        ld h, a
        ldh a, (_sh_best)
        sub l
        ldh a, (_sh_best+1)
        sbc h
        jr nc, less
        ld a, l
        ldh (_sh_best), a
        ld a, h
        ldh (_sh_best+1), a
less:   ldh a, (_sh_keep)
        cp #0x70
        jr z, done
        ld h, #PG
        ld l, c
        ld a, (hl)
        or a
        jr z, done
        GROW
        ld a, c
        add #8
        ld c, a
        jp walk
done:   pop hl
        ld a, h
        ldh (_sh_keep), a
        pop hl
        ld a, l
        ldh (s2_), a
        ld a, h
        ldh (s3_), a
        pop hl
        ld a, l
        ldh (sw_), a
        ld a, h
        ldh (s1_), a
        pop hl
        ld a, l
        ldh (sb_), a
        ld a, h
        ldh (sb_+1), a
        pop hl
        ld a, l
        ldh (sp_), a
        ld a, h
        ldh (sp_+1), a
        ldh a, (_sh_keep)
        cp #0x70
        ret z
        ldh a, (_sh_left)
        ld b, a
        ldh a, (_sh_at)
        cp b
        ret z
        sub #8
        ldh (_sh_at), a
        ld l, a
        ld h, #PG
        ld a, (hl)
        or a
        ret z
        GROW
        jp outer
