; The leaves of a rack for the Game Boy's CPU: leaves_c of common/engine.c. An address in the table is a bank and $4000-$7FFF; m is the set of tiles left.
; The pool shift's 27 weights become code at $C100: the sum of weight x leave, by signed binary digits from the top, all in additions
; Shared with C, at fixed places:
SIZE = 0xC5              ; tiles in a set, by set
FLO = 0xC5               ; +80 what the pool shift adds for a tile fewer than 7, by set, low; high in the next page
FHI = 0xC6
MISC = 0xC6              ; +80 the rack's tiles, +88 a set's tiles, +90 the best of each size, +A0 the full set, +B0 the weights
LVAL = 0xC7              ; the leaves by tiles used, words
CODE = 0xC1              ; the search's pages, free until it starts: first the places by set, low, +80 high, next page bank; sums at SUM; then the code
SUM = 0xC3
STEP = 0x3A              ; tables on even places, 16 bytes a tile: what it adds to a place, by tiles before it
TRI = 0x3C               ; and by its number in the leave, without the start of the size
BANKREG = 0x2000
        .module leavesgb
        .globl _leaves_gb, _nrack, _lvs_bank, __current_bank
        .area _HRAM
v_:     .ds 54           ; the 27 leaves with one tile more
pool_:  .ds 1
nr_:    .ds 1
lp_:    .ds 1
bnk_:   .ds 1
m_:     .ds 1
n_:     .ds 1
dup_:   .ds 1
k_:     .ds 1
t_:     .ds 1
p0_:    .ds 1
p1_:    .ds 1
p2_:    .ds 1
i_:     .ds 1
st_:    .ds 2
        .area _HOME
; void leaves_gb(u8 pool)
_leaves_gb::
        ldh (pool_), a
        ld a, (_nrack)
        ldh (nr_), a
        ldh (n_), a
        ld h, #MISC
        ld l, #0xA0
        ld a, (hl)
        add a, a
        ld l, a
        ld h, #LVAL
        xor a
        ld (hl+), a
        ld (hl-), a
        ld a, l
        ldh (lp_), a
        ld hl, #0xC100          ; the empty set
        xor a
        ld (hl), a
        ld l, #0x80
        ld (hl), #0x40
        inc h
        ld l, a
        ld a, (_lvs_bank)
        ld (hl), a
        ld h, #SIZE
        ld (hl), #0
        ld a, #0x80
        ldh (i_), a
        ld b, #1                ; the sets with this tile last: B + those before
tile:   ldh a, (i_)
        ld l, a
        inc a
        ldh (i_), a
        ld h, #MISC
        ld a, (hl)
        swap a
        ld c, a
        and #0xF0
        ldh (st_), a
        ld a, c
        and #0x0F
        add #STEP
        ldh (st_+1), a
        ld c, #0
set1:   ld h, #SIZE
        ld l, c
        ld a, (hl)
        ld e, a
        inc a
        ld d, a
        ld a, l
        or b
        ld l, a
        ld (hl), d
        ld a, e
        cp #5
        jr nc, skip1
        add a, a
        add e
        ld e, a
        ldh a, (st_)
        add e
        ld e, a
        ldh a, (st_+1)
        ld d, a
        ld h, #CODE
        ld l, c
        ld a, (de)
        inc de
        add (hl)
        ldh (p0_), a
        set 7, l
        ld a, (de)
        inc de
        adc (hl)
        ldh (p1_), a
        inc h
        res 7, l
        ld a, (de)
        add (hl)
        ld e, a
        ldh a, (p1_)
        bit 7, a
        jr z, 1$
        res 7, a
        set 6, a
        inc e
1$:     ld d, a
        ld a, l
        or b
        ld l, a
        ld (hl), e
        dec h
        ldh a, (p0_)
        ld (hl), a
        set 7, l
        ld (hl), d
        ld l, a
        ld h, d
        ld a, e
        ld (BANKREG), a
        ld a, (hl+)
        ld d, (hl)
        ld e, a
        ldh a, (lp_)
        ld l, a
        ld h, #LVAL
        dec l
        ld (hl), d
        dec l
        ld (hl), e
        ld a, l
        ldh (lp_), a
        jr step1
skip1:  ldh a, (lp_)
        sub #2
        ldh (lp_), a
step1:  inc c
        ld a, c
        cp b
        jr nz, set1
        sla b
        ldh a, (n_)
        dec a
        ldh (n_), a
        jp nz, tile
        ldh a, (nr_)
        cp #7
        jp nz, best
; the leaves of six, from weights on the sums of those of 1 to 5 in them
        xor a
        ld hl, #0xC700
        ld (hl+), a
        ld (hl), a
        ld h, #SUM
        ld l, a
        ld b, #112
1$:     ld (hl+), a
        dec b
        jr nz, 1$
        inc a
        ldh (m_), a
2$:     ld l, a
        ld h, #SIZE
        ld a, (hl)
        cp #6
        jp nc, 3$
        ld d, a                 ; the size
        ld a, l
        ld e, a
        add a, a
        cpl
        dec a                   ; 254 - 2 m
        ld l, a
        ld h, #LVAL
        ld a, (hl+)
        ld b, (hl)
        ld c, a
        ld a, d
        add a, a
        ld l, a
        ld h, #SUM
        srl e
        jr c, 10$
        ld a, (hl)
        add c
        ld (hl+), a
        ld a, (hl)
        adc b
        ld (hl-), a
10$:    ld a, l
        add #16
        ld l, a
        srl e
        jr c, 11$
        ld a, (hl)
        add c
        ld (hl+), a
        ld a, (hl)
        adc b
        ld (hl-), a
11$:    ld a, l
        add #16
        ld l, a
        srl e
        jr c, 12$
        ld a, (hl)
        add c
        ld (hl+), a
        ld a, (hl)
        adc b
        ld (hl-), a
12$:    ld a, l
        add #16
        ld l, a
        srl e
        jr c, 13$
        ld a, (hl)
        add c
        ld (hl+), a
        ld a, (hl)
        adc b
        ld (hl-), a
13$:    ld a, l
        add #16
        ld l, a
        srl e
        jr c, 14$
        ld a, (hl)
        add c
        ld (hl+), a
        ld a, (hl)
        adc b
        ld (hl-), a
14$:    ld a, l
        add #16
        ld l, a
        srl e
        jr c, 15$
        ld a, (hl)
        add c
        ld (hl+), a
        ld a, (hl)
        adc b
        ld (hl-), a
15$:    ld a, l
        add #16
        ld l, a
        srl e
        jr c, 16$
        ld a, (hl)
        add c
        ld (hl+), a
        ld a, (hl)
        adc b
        ld (hl-), a
16$:    ld a, l
        add #16
        ld l, a
3$:     ldh a, (m_)
        inc a
        ldh (m_), a
        cp #127
        jp nz, 2$
        ld hl, #0xC302          ; sums of tile 0, size 1
        ld a, #2
        ldh (lp_), a
six:    ld a, #0xE8             ; -24
        ldh (p0_), a
        ld a, #0xFF
        ldh (p1_), a
        ldh (p2_), a
        ld a, #5
        call minus
        ld a, #90
        call minus
        ld a, #159
        call plus
        ld a, #207
        call minus
        ld a, #239
        call plus
        ld a, l
        add #6
        push af
        ldh a, (lp_)
        ld l, a
        add a, a
        ldh (lp_), a
        ld h, #LVAL
        ldh a, (p1_)
        ld (hl+), a
        ldh a, (p2_)
        ld (hl), a
        pop af
        ld l, a
        ld h, #SUM
        cp #0x72
        jr nz, six
        ldh a, (pool_)
        or a
        jp z, best
        call weights
        jp pool
; p += or -= A x the word at HL+
minus:  call times
        ldh a, (p0_)
        sub l
        ldh (p0_), a
        ldh a, (p1_)
        sbc h
        ldh (p1_), a
        ldh a, (p2_)
        sbc c
        ldh (p2_), a
        pop hl
        ret
plus:   call times
        ldh a, (p0_)
        add l
        ldh (p0_), a
        ldh a, (p1_)
        adc h
        ldh (p1_), a
        ldh a, (p2_)
        adc c
        ldh (p2_), a
        pop hl
        ret
times:  ld b, a                 ; leaves HL past the word on the stack, under what called this
        ld a, (hl+)
        ld e, a
        ld a, (hl+)
        ld d, a
        ld a, h
        ldh (k_), a
        ld a, l
        ldh (t_), a
        pop hl
        ld a, l
        ldh (st_), a
        ld a, h
        ldh (st_+1), a
        ldh a, (k_)
        ld h, a
        ldh a, (t_)
        ld l, a
        push hl
        ldh a, (st_+1)
        ld h, a
        ldh a, (st_)
        ld l, a
        push hl
        xor a
        ld h, a
        ld l, a
        ld c, a
        bit 7, d
        jr z, 1$
        dec a
1$:     ldh (k_), a             ; the sign
        ld a, #8
        ldh (t_), a
2$:     add hl, hl
        rl c
        sla b
        jr nc, 3$
        add hl, de
        ldh a, (k_)
        adc c
        ld c, a
3$:     ldh a, (t_)
        dec a
        ldh (t_), a
        jr nz, 2$
        ret
; the weights as code. Digits of w: with x3 = 3 x, + where x3 has a bit x has not, - the other way round, at twice their worth; made to start at bit 15
weights:
        ld c, #0
1$:     ld a, c
        add a, a
        add #0xB0
        ld l, a
        ld h, #MISC
        ld a, (hl+)
        ld d, (hl)
        ld e, a
        xor a
        bit 7, d
        jr z, 2$
        sub e
        ld e, a
        ld a, #0
        sbc d
        ld d, a
        ld a, #0x40             ; the other way round
2$:     ld b, a
        ld h, d
        ld l, e
        add hl, hl
        add hl, de
        ld a, e                 ; +: not x and x3
        cpl
        and l
        push af
        ld a, d
        cpl
        and h
        ldh (p0_), a
        ld a, l                 ; -: x and not x3
        cpl
        and e
        ld e, a
        ld a, h
        cpl
        and d
        ld d, a
        ld a, #0xC0             ; at C5C0 + t the - ones, C580 + t the + ones; high bytes 32 on
        xor b
        add c
        ld l, a
        ld h, #FLO
        call by16
        ldh a, (p0_)
        ld d, a
        pop af
        ld e, a
        ld a, #0x80
        xor b
        add c
        ld l, a
        call by16
        inc c
        ld a, c
        cp #27
        jr nz, 1$
        ld de, #0xC100          ; where the code goes
        xor a
        ldh (k_), a             ; whether there is any yet
        ld a, #11
        ldh (t_), a
3$:     ld l, #0xC0
        call digits
        jr z, 4$
        ld bc, #negate
        call emitcall
4$:     ld l, #0x80
        call digits
        ldh a, (k_)
        or a
        jr z, 5$
        ld bc, #double
        call emitcall
5$:     ldh a, (t_)
        dec a
        ldh (t_), a
        jr nz, 3$
        ld a, #0xC9
        ld (de), a
        ret
by16:   ld a, #4                ; DE x 16 to HL and HL + 32
        ldh (p1_), a
1$:     sla e
        rl d
        ldh a, (p1_)
        dec a
        ldh (p1_), a
        jr nz, 1$
        ld (hl), e
        ld a, l
        xor #0x20
        ld l, a
        ld (hl), d
        ret
digits: ld h, #FLO              ; takes the top digit of all from L on: an addition for each that is 1. NZ if any
        ld bc, #0x1B00
1$:     sla (hl)
        set 5, l
        rl (hl)
        res 5, l
        jr nc, 2$
        ld a, d                 ; no more than there is room for
        cp #0xC4
        jr c, 3$
        ld a, e
        cp #0xB0
        jr nc, 2$
3$:     push hl
        ld a, #27
        sub b
        add a, a
        ld hl, #v_
        add l
        ld c, a
        ld h, d
        ld l, e
        ld a, #0xF0             ; ldh a, (low)
        ld (hl+), a
        ld a, c
        ld (hl+), a
        ld a, #0x83             ; add a, e
        ld (hl+), a
        ld a, #0x5F             ; ld e, a
        ld (hl+), a
        ld a, #0xF0             ; ldh a, (high)
        ld (hl+), a
        ld a, c
        inc a
        ld (hl+), a
        ld a, #0x8A             ; adc a, d
        ld (hl+), a
        ld a, #0x57             ; ld d, a
        ld (hl+), a
        ld d, h
        ld e, l
        pop hl
        ld c, #1
2$:     inc l
        dec b
        jr nz, 1$
        ldh a, (k_)
        or c
        ldh (k_), a
        ld a, c
        or a
        ret
emitcall:
        ld a, #0xCD
        ld (de), a
        inc de
        ld a, c
        ld (de), a
        inc de
        ld a, b
        ld (de), a
        inc de
        ret
; run from the code: DE the digit's sum, C:HL that of the digits before
negate: xor a
        sub e
        ld e, a
        ld a, #0
        sbc d
        ld d, a
        ret
double: add hl, hl
        rl c
        bit 7, d
        jr z, 1$
        dec c
1$:     add hl, de
        jr nc, 2$
        inc c
2$:     ld de, #0
        ret
; the pool shift
pool:   ld hl, #0xC686          ; the tiles that are the same as the one before
        ld b, #6
        ld c, #0
1$:     ld a, (hl-)
        cp (hl)
        jr nz, 2$
        inc c
2$:     sla c
        dec b
        jr nz, 1$
        ld a, c
        ldh (dup_), a
        xor a
        ldh (m_), a
set:    ldh a, (m_)
        ld l, a
        ld h, #SIZE
        ld a, (hl)
        ldh (n_), a
        cp #5
        jp z, five
        jp nc, next
        ld a, l                 ; with the second of two the same but not the first: as the other way round
        add a, a
        cpl
        and l
        ld b, a
        ldh a, (dup_)
        and b
        jp nz, same
        ld b, l
        ldh a, (n_)             ; the place with a tile before them all
        ld e, a
        add a, a
        add e
        ld hl, #loff+3
        add l
        ld l, a
        jr nc, 3$
        inc h
3$:     ld a, (hl+)
        ld e, a
        ld a, (hl+)
        add #0x40
        ld d, a
        ld a, (_lvs_bank)
        add (hl)
        ld c, a
        ld h, d
        ld l, e
        ld a, #0x80
        ldh (i_), a
        ld a, #0x88
        ldh (p0_), a
        ld a, #3
        ldh (k_), a
        ld a, b
        or a
        jr z, 7$
4$:     srl b
        jr nc, 6$
        ldh a, (i_)
        ld e, a
        ld d, #MISC
        ld a, (de)
        ld d, a
        ldh a, (p0_)
        ld e, a
        inc a
        ldh (p0_), a
        ld a, d
        ld d, #MISC
        ld (de), a
        swap a
        ld d, a
        and #0xF0
        ld e, a
        ldh a, (k_)
        add e
        ld e, a
        ld a, d
        and #0x0F
        add #TRI
        ld d, a
        ldh a, (k_)
        add #3
        ldh (k_), a
        ld a, (de)
        inc e
        add l
        ld l, a
        ld a, (de)
        inc e
        adc h
        ld h, a
        ld a, (de)
        bit 7, h
        jr z, 5$
        res 7, h
        set 6, h
        inc a
5$:     add c
        ld c, a
6$:     ldh a, (i_)
        inc a
        ldh (i_), a
        ld a, b
        or a
        jr nz, 4$
7$:     ldh a, (p0_)
        ld e, a
        ld d, #MISC
        ld a, #26
        ld (de), a
        ld a, c
        ldh (bnk_), a
        ld (BANKREG), a
        push hl
        ld hl, #v_
        ld c, l
        pop hl
        ld de, #delta
        xor a
        ldh (t_), a
        ldh (k_), a
run:    push hl                 ; the new tiles up to the set's next
        ldh a, (k_)
        add #0x88
        ld l, a
        ld h, #MISC
        ldh a, (t_)
        ld b, a
        ld a, (hl)
        inc a
        ldh (t_), a
        sub b
        ld b, a
        pop hl
        jr z, 3$
        ldh a, (k_)
        cp #4
        jr z, last
1$:     ld a, (hl+)
        ldh (c), a
        inc c
        ld a, (hl)
        ldh (c), a
        inc c
        ld a, (de)
        inc de
        add l
        ld l, a
        ld a, (de)
        inc de
        adc h
        ld h, a
        add a, a
        jr nc, 2$
        res 7, h
        set 6, h
        ldh a, (bnk_)
        inc a
        ldh (bnk_), a
        ld (BANKREG), a
2$:     dec b
        jr nz, 1$
3$:     ldh a, (n_)
        ld b, a
        ldh a, (k_)
        cp b
        jr z, total
        inc a                   ; one more of the set is before the new tile
        ldh (k_), a
        cp #4
        jr nz, 4$
        ldh a, (t_)             ; the last row has three bytes an entry
        ld e, a
        add a, a
        add e
        ld de, #delta4
        add e
        ld e, a
        jr nc, 5$
        inc d
        jr 5$
4$:     ld a, e
        add #54
        ld e, a
        jr nc, 5$
        inc d
5$:     push de
        ldh a, (t_)
        dec a
        swap a
        ld b, a
        and #0xF0
        ld e, a
        ldh a, (k_)
        dec a
        ld d, a
        add a, a
        add d
        add e
        ld e, a
        ld a, b
        and #0x0F
        add #TRI
        ld d, a
        ld a, (de)
        inc e
        add l
        ld l, a
        ld a, (de)
        inc e
        adc h
        ld h, a
        ld a, (de)
        bit 7, h
        jr z, 6$
        res 7, h
        set 6, h
        inc a
6$:     ld b, a
        ldh a, (bnk_)
        add b
        ldh (bnk_), a
        ld (BANKREG), a
        pop de
        jp run
last:   ld a, (hl+)             ; the longest steps
        ldh (c), a
        inc c
        ld a, (hl)
        ldh (c), a
        inc c
        ld a, (de)
        inc de
        add l
        ld l, a
        ld a, (de)
        inc de
        adc h
        ld h, a
        ld a, (de)
        inc de
        bit 7, h
        jr z, 1$
        res 7, h
        set 6, h
        inc a
1$:     push bc
        ld b, a
        ldh a, (bnk_)
        add b
        ldh (bnk_), a
        ld (BANKREG), a
        pop bc
        dec b
        jr nz, last
total:  xor a
        ld h, a
        ld l, a
        ld c, a
        ld d, a
        ld e, a
        call 0xC100
        sra c
        rr h
        sra c
        rr h
        ld b, c
        ld c, h
put:    ldh a, (m_)             ; BC: what a tile fewer than 7 adds
        add #0x80
        ld l, a
        ld h, #FLO
        ld (hl), c
        sub #0x80
        ld l, a
        ld h, #FHI
        ld (hl), b
        ldh a, (n_)
        ld e, a
        ld a, #7
        sub e
        ld hl, #0
1$:     add hl, bc
        dec a
        jr nz, 1$
add:    ldh a, (m_)             ; HL to the leave
        add a, a
        cpl
        dec a
        ld e, a
        ld d, #LVAL
        ld a, (de)
        add l
        ld (de), a
        inc e
        ld a, (de)
        adc h
        ld (de), a
next:   ldh a, (m_)
        inc a
        ldh (m_), a
        cp #127
        jp nz, set
        jp best
same:   ld b, a                 ; the tiles to put back by one: the first of them
        cpl
        inc a
        and b
        ld b, a
        srl a
        xor b
        ld b, a
        ldh a, (m_)
        xor b
        ld l, a
        ld h, #FHI
        ld b, (hl)
        set 7, l
        ld h, #FLO
        ld c, (hl)
        jr put
five:   ld hl, #0               ; from its leaves of four
        ld a, #64
1$:     ld b, a
        ldh a, (m_)
        ld c, a
        and b
        jr z, 2$
        xor c
        ld e, a
        ld d, #FHI
        ld a, (de)
        ld c, a
        set 7, e
        ld d, #FLO
        ld a, (de)
        add l
        ld l, a
        ld a, c
        adc h
        ld h, a
2$:     ld a, b
        srl a
        jr nz, 1$
        ld d, h                 ; x 13 / 32
        ld e, l
        add hl, hl
        add hl, hl
        ld b, h
        ld c, l
        add hl, hl
        add hl, bc
        add hl, de
        ld b, #5
3$:     sra h
        rr l
        dec b
        jr nz, 3$
        jp add
; the best of each size
best:   ldh a, (__current_bank)
        ld (BANKREG), a
        ld h, #MISC
        ld l, #0x90
        ld b, #8
1$:     xor a
        ld (hl+), a
        ld a, #0x83             ; -32000
        ld (hl+), a
        dec b
        jr nz, 1$
        ldh a, (nr_)
        ld c, #6
        cp #7
        jr nz, 2$
        inc c
2$:     ld l, #0xA0
        ld a, (hl)
        add a, a
        ldh (lp_), a
        ld b, #0
3$:     ld h, #SIZE
        ld l, b
        ld a, (hl)
        cp c
        jr nc, 4$
        add a, a
        add #0x90
        ld e, a
        ld d, #MISC
        ldh a, (lp_)
        ld l, a
        ld h, #LVAL
        inc l                   ; the best less this, by bytes from the low one, the signs turned over: carry if this is better
        ld a, (hl)
        xor #0x80
        ldh (p0_), a
        dec l
        inc e
        ld a, (de)
        xor #0x80
        ldh (p1_), a
        dec e
        ld a, (de)
        sub (hl)
        ldh a, (p0_)
        ld h, a
        ldh a, (p1_)
        sbc h
        jr nc, 4$
        ld h, #LVAL
        ld a, (hl+)
        ld (de), a
        inc e
        ld a, (hl)
        ld (de), a
4$:     ldh a, (lp_)
        or a
        ret z
        sub #2
        ldh (lp_), a
        inc b
        jr 3$
loff:
        .db 0, 0, 0, 0, 0, 0, 54, 0, 0, 42, 3, 0, 182, 31, 0, 208
        .db 53, 3
; from a leave to that with the next tile there instead, less 1: by its number in the leave, 0 to 3, then 4 with a bank
delta:
        .db 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0
        .db 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0
        .db 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0
        .db 1, 0, 3, 0, 5, 0, 7, 0, 9, 0, 11, 0, 13, 0, 15, 0, 17, 0
        .db 19, 0, 21, 0, 23, 0, 25, 0, 27, 0, 29, 0, 31, 0, 33, 0, 35, 0
        .db 37, 0, 39, 0, 41, 0, 43, 0, 45, 0, 47, 0, 49, 0, 51, 0, 53, 0
        .db 1, 0, 5, 0, 11, 0, 19, 0, 29, 0, 41, 0, 55, 0, 71, 0, 89, 0
        .db 109, 0, 131, 0, 155, 0, 181, 0, 209, 0, 239, 0, 15, 1, 49, 1, 85, 1
        .db 123, 1, 163, 1, 205, 1, 249, 1, 39, 2, 87, 2, 137, 2, 189, 2, 243, 2
        .db 1, 0, 7, 0, 19, 0, 39, 0, 69, 0, 111, 0, 167, 0, 239, 0, 73, 1
        .db 183, 1, 59, 2, 215, 2, 141, 3, 95, 4, 79, 5, 95, 6, 145, 7, 231, 8
        .db 99, 10, 7, 12, 213, 13, 207, 15, 247, 17, 79, 20, 217, 22, 151, 25, 139, 28
delta4:
        .db 1, 0, 0, 9, 0, 0, 29, 0, 0, 69, 0, 0, 139, 0, 0, 251, 0, 0
        .db 163, 1, 0, 147, 2, 0, 221, 3, 0, 149, 5, 0, 209, 7, 0, 169, 10, 0
        .db 55, 14, 0, 151, 18, 0, 231, 23, 0, 71, 30, 0, 217, 37, 0, 193, 46, 0
        .db 37, 57, 0, 45, 5, 1, 3, 19, 1, 211, 34, 1, 203, 52, 1, 27, 9, 2
        .db 245, 31, 2, 141, 57, 2, 25, 22, 3
        .area _LEAVETAB (ABS)
        .org 0x3A00
        .db 0, 0, 0, 54, 0, 0, 244, 2, 0, 140, 28, 0, 26, 22, 3, 0
        .db 2, 0, 0, 56, 0, 0, 246, 2, 0, 142, 28, 0, 28, 22, 3, 0
        .db 4, 0, 0, 60, 0, 0, 252, 2, 0, 150, 28, 0, 38, 22, 3, 0
        .db 6, 0, 0, 66, 0, 0, 8, 3, 0, 170, 28, 0, 68, 22, 3, 0
        .db 8, 0, 0, 74, 0, 0, 28, 3, 0, 210, 28, 0, 138, 22, 3, 0
        .db 10, 0, 0, 84, 0, 0, 58, 3, 0, 24, 29, 0, 22, 23, 3, 0
        .db 12, 0, 0, 96, 0, 0, 100, 3, 0, 136, 29, 0, 18, 24, 3, 0
        .db 14, 0, 0, 110, 0, 0, 156, 3, 0, 48, 30, 0, 182, 25, 3, 0
        .db 16, 0, 0, 126, 0, 0, 228, 3, 0, 32, 31, 0, 74, 28, 3, 0
        .db 18, 0, 0, 144, 0, 0, 62, 4, 0, 106, 32, 0, 40, 32, 3, 0
        .db 20, 0, 0, 164, 0, 0, 172, 4, 0, 34, 34, 0, 190, 37, 3, 0
        .db 22, 0, 0, 186, 0, 0, 48, 5, 0, 94, 36, 0, 144, 45, 3, 0
        .db 24, 0, 0, 210, 0, 0, 204, 5, 0, 54, 39, 0, 58, 56, 3, 0
        .db 26, 0, 0, 236, 0, 0, 130, 6, 0, 196, 42, 0, 114, 6, 4, 0
        .db 28, 0, 0, 8, 1, 0, 84, 7, 0, 36, 47, 0, 10, 25, 4, 0
        .db 30, 0, 0, 38, 1, 0, 68, 8, 0, 116, 52, 0, 242, 48, 4, 0
        .db 32, 0, 0, 70, 1, 0, 84, 9, 0, 212, 58, 0, 58, 15, 5, 0
        .db 34, 0, 0, 104, 1, 0, 134, 10, 0, 102, 2, 1, 20, 53, 5, 0
        .db 36, 0, 0, 140, 1, 0, 220, 11, 0, 78, 11, 1, 214, 35, 6, 0
        .db 38, 0, 0, 178, 1, 0, 88, 13, 0, 178, 21, 1, 252, 28, 7, 0
        .db 40, 0, 0, 218, 1, 0, 252, 14, 0, 186, 33, 1, 42, 34, 8, 0
        .db 42, 0, 0, 4, 2, 0, 202, 16, 0, 144, 47, 1, 46, 53, 9, 0
        .db 44, 0, 0, 48, 2, 0, 196, 18, 0, 96, 63, 1, 2, 24, 11, 0
        .db 46, 0, 0, 94, 2, 0, 236, 20, 0, 88, 17, 2, 206, 12, 13, 0
        .db 48, 0, 0, 142, 2, 0, 68, 23, 0, 168, 37, 2, 234, 21, 15, 0
        .db 50, 0, 0, 192, 2, 0, 206, 25, 0, 130, 60, 2, 224, 53, 17, 0
        .db 52, 0, 0, 244, 2, 0, 140, 28, 0, 26, 22, 3, 110, 47, 20, 0
        .org 0x3C00
        .db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        .db 2, 0, 0, 2, 0, 0, 2, 0, 0, 2, 0, 0, 2, 0, 0, 0
        .db 4, 0, 0, 6, 0, 0, 8, 0, 0, 10, 0, 0, 12, 0, 0, 0
        .db 6, 0, 0, 12, 0, 0, 20, 0, 0, 30, 0, 0, 42, 0, 0, 0
        .db 8, 0, 0, 20, 0, 0, 40, 0, 0, 70, 0, 0, 112, 0, 0, 0
        .db 10, 0, 0, 30, 0, 0, 70, 0, 0, 140, 0, 0, 252, 0, 0, 0
        .db 12, 0, 0, 42, 0, 0, 112, 0, 0, 252, 0, 0, 248, 1, 0, 0
        .db 14, 0, 0, 56, 0, 0, 168, 0, 0, 164, 1, 0, 156, 3, 0, 0
        .db 16, 0, 0, 72, 0, 0, 240, 0, 0, 148, 2, 0, 48, 6, 0, 0
        .db 18, 0, 0, 90, 0, 0, 74, 1, 0, 222, 3, 0, 14, 10, 0, 0
        .db 20, 0, 0, 110, 0, 0, 184, 1, 0, 150, 5, 0, 164, 15, 0, 0
        .db 22, 0, 0, 132, 0, 0, 60, 2, 0, 210, 7, 0, 118, 23, 0, 0
        .db 24, 0, 0, 156, 0, 0, 216, 2, 0, 170, 10, 0, 32, 34, 0, 0
        .db 26, 0, 0, 182, 0, 0, 142, 3, 0, 56, 14, 0, 88, 48, 0, 0
        .db 28, 0, 0, 210, 0, 0, 96, 4, 0, 152, 18, 0, 240, 2, 1, 0
        .db 30, 0, 0, 240, 0, 0, 80, 5, 0, 232, 23, 0, 216, 26, 1, 0
        .db 32, 0, 0, 16, 1, 0, 96, 6, 0, 72, 30, 0, 32, 57, 1, 0
        .db 34, 0, 0, 50, 1, 0, 146, 7, 0, 218, 37, 0, 250, 30, 2, 0
        .db 36, 0, 0, 86, 1, 0, 232, 8, 0, 194, 46, 0, 188, 13, 3, 0
        .db 38, 0, 0, 124, 1, 0, 100, 10, 0, 38, 57, 0, 226, 6, 4, 0
        .db 40, 0, 0, 164, 1, 0, 8, 12, 0, 46, 5, 1, 16, 12, 5, 0
        .db 42, 0, 0, 206, 1, 0, 214, 13, 0, 4, 19, 1, 20, 31, 6, 0
        .db 44, 0, 0, 250, 1, 0, 208, 15, 0, 212, 34, 1, 232, 1, 8, 0
        .db 46, 0, 0, 40, 2, 0, 248, 17, 0, 204, 52, 1, 180, 54, 9, 0
        .db 48, 0, 0, 88, 2, 0, 80, 20, 0, 28, 9, 2, 208, 63, 11, 0
        .db 50, 0, 0, 138, 2, 0, 218, 22, 0, 246, 31, 2, 198, 31, 14, 0
        .db 52, 0, 0, 190, 2, 0, 152, 25, 0, 142, 57, 2, 84, 25, 17, 0
