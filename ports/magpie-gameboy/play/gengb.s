; Move generation for the Game Boy's CPU: walks the word graph from one anchor. common/engine.c has the same thing in C.
; The line (page SQ, add the square's number):
SQ = 0xC2                ; +00 the tile there  +10 +20 +30 +40 letters that fit, 32 bits  +50 1 if all do
                         ; +60 +70 points across, eighths, high byte FF if none  +80 word bonus 0 1 2  +90 letter bonus 0 32 64  +A0 tile laid  +B0 points of the tile there  +C0 0 if nothing crosses and there is no word bonus
CN = 0xC1                ; tiles left by letter; +20 number of the letter's first bit; +40 1 2 4 ..
PT = 0xC3                ; eighths by letter + letter bonus; +60 1 for the letters a blank may be
FN = 0xC4                ; value of what is left by tiles used, low; +80 high
BANKREG = 0x2000
; A node: F E A letter / o, near: child is 2 o bytes on, 0 none; far: bank, low, high
; In the loops HL is past a node's first byte, B is that byte, C is 1 if every letter fits the square, DE -> tiles left of its letter
        .module gengb
        .globl _gen_left, _gen_right, _record_gb, b_record_gb, __current_bank
        .globl _g_c, _g_left, _g_a, _g_from, _g_to, _g_used, _g_nleft, _g_wm, _g_ms, _g_cs, _g_thresh, _g_eq, _g_first, _g_few
        .area _HRAM
_g_ms:: .ds 2
_g_cs:: .ds 2
_g_wm:: .ds 1
_g_used:: .ds 1
_g_c::  .ds 1
bank:   .ds 1            ; these eight are a play's state
_g_left:: .ds 1
_g_a::  .ds 1
_g_from:: .ds 1
_g_to:: .ds 1
_g_nleft:: .ds 1
_g_few:: .ds 1          ; 1 if a blank is kept to the letters marked at PT+60
_g_thresh:: .ds 2
_g_eq:: .ds 2
        .area _HOME
; void gen_left(u32 a): the argument is in DEBC
_gen_right::
        call enter
        call right
        jr leave
_gen_left::
        call enter
        call left
leave:  ldh a, (__current_bank)
        ld (BANKREG), a
        ret
enter:  ld a, e
        ldh (bank), a
        ld (BANKREG), a
        ld h, b
        ld l, c
        ret

; ---- a loop over a list, in two kinds: with and without a blank on the rack
        .macro LOOP hit, ?go, ?next, ?far, ?blank, ?bnext, ?bfar, ?few, ?fnext, ?ffar, ?all
        ldh a, (_g_nleft)
        or a
        ret z
        ldh a, (_g_c)
        add #0x50
        ld e, a
        ld d, #SQ
        ld a, (de)
        ld c, a
        ld d, #CN
        ld a, (0xC100)
        or a
        jr z, go
        ldh a, (_g_few)
        or a
        jr z, blank
        jp few
go:     ld a, (hl+)
        ld b, a
        and #31
        ld e, a
        ld a, (de)
        or a
        call nz, hit
next:   ld a, b
        add a, a
        jr c, far
        inc hl
        add a, a
        jr nc, go
        ret
far:    inc hl
        inc hl
        inc hl
        add a, a
        jr nc, go
        ret
blank:  ld a, (hl+)
        ld b, a
        and #31
        ld e, a
        call nz, hit
bnext:  ld a, b
        add a, a
        jr c, bfar
        inc hl
        add a, a
        jr nc, blank
        ret
bfar:   inc hl
        inc hl
        inc hl
        add a, a
        jr nc, blank
        ret
few:    ld d, #PT               ; a blank kept to a few letters: only those are looked at
        ld a, (hl+)
        ld b, a
        and #31
        or #0x60
        ld e, a
        ld a, (de)
        or a
        jr z, fnext
        ld d, #CN
        res 6, e
        res 5, e
        call hit
fnext:  ld a, b
        add a, a
        jr c, ffar
        inc hl
        add a, a
        jr nc, few
        ret
ffar:   inc hl
        inc hl
        inc hl
        add a, a
        jr nc, few
        ret
        .endm

; does letter E fit the square? returns from the caller's caller's point of view: NZ yes. Keeps all but A
        .macro FITS ?yes
        ld a, c
        or a
        jr nz, yes
        push hl
        ld a, e
        rra
        rra
        rra
        and #3
        inc a
        swap a
        ld h, a
        ldh a, (_g_c)
        add h
        ld l, a
        ld h, #SQ
        ld l, (hl)
        ld a, e
        and #7
        add #0x40
        push de
        ld e, a
        ld a, (de)
        pop de
        and l
        pop hl
        ret z
yes:
        .endm

; what a tile changes. The points across and the word multiplier go last, and only if the square touches them; A tells
        .macro SAVE ?plain, ?end
        ldh a, (_g_ms)
        ld c, a
        ldh a, (_g_ms+1)
        ld b, a
        push bc
        ldh a, (_g_used)
        ld c, a
        ldh a, (bank)
        ld b, a
        push bc
        .endm
        .macro RESTORE
        pop bc
        ld a, c
        ldh (_g_used), a
        ld a, b
        ldh (bank), a
        ld (BANKREG), a
        pop bc
        ld a, c
        ldh (_g_ms), a
        ld a, b
        ldh (_g_ms+1), a
        .endm
        .macro SAVEX
        ldh a, (_g_cs)
        ld c, a
        ldh a, (_g_cs+1)
        ld b, a
        push bc
        ldh a, (_g_wm)
        ld c, a
        push bc
        .endm
        .macro RESTOREX
        pop bc
        ld a, c
        ldh (_g_wm), a
        pop bc
        ld a, c
        ldh (_g_cs), a
        ld a, b
        ldh (_g_cs+1), a
        .endm

; what a hit does, on the right and on the left: the letter from the rack, then a blank as the letter
        .macro HIT go, ?noreal, ?noblank, ?busy
        FITS
        push bc                 ; the node's byte
        push de                 ; the letter
        push hl                 ; the node
        ldh a, (_g_c)
        ld c, a
        push bc                 ; the square
        add #0xC0
        ld l, a
        ld h, #SQ
        ld a, (hl)
        or a
        jp nz, busy
        LAY go
        jp noblank
busy:   SAVEX
        LAYX go
        RESTOREX
noblank:
        pop bc
        ld a, c
        ldh (_g_c), a
        pop hl
        pop de
        pop bc
        ret
        .endm
        .macro GO go, node, byte        ; HL and B again, from under the stack
        ldhl sp, #node
        ld a, (hl+)
        ld h, (hl)
        ld l, a
        push hl
        ldhl sp, #byte
        ld b, (hl)
        pop hl
        call go
        .endm
        .macro LAY go, ?noreal, ?noblank
        ld a, (de)
        or a
        jp z, noreal
        SAVE
        call taken
        GO go, 6, 13
        RESTORE
        ldhl sp, #4
        ld e, (hl)
        ld d, #CN
        ld a, (de)
        inc a
        ld (de), a
        ld hl, #_g_nleft
        inc (hl)
        ldhl sp, #0
        ld a, (hl)
        ldh (_g_c), a
noreal: ld a, (0xC100)
        or a
        jp z, noblank
        SAVE
        call blanked
        GO go, 6, 13
        RESTORE
        ld hl, #0xC100
        inc (hl)
        ld hl, #_g_nleft
        inc (hl)
noblank:
        .endm
        .macro LAYX go, ?noreal, ?noblank
        ld a, (de)
        or a
        jp z, noreal
        SAVE
        call taken
        GO go, 10, 17
        RESTORE
        ldhl sp, #8
        ld e, (hl)
        ld d, #CN
        ld a, (de)
        inc a
        ld (de), a
        ld hl, #_g_nleft
        inc (hl)
        ldhl sp, #4
        ld a, (hl)
        ldh (_g_c), a
        ldhl sp, #2             ; the points across and the multiplier as they were, for the blank
        ld a, (hl+)
        ldh (_g_cs), a
        ld a, (hl)
        ldh (_g_cs+1), a
        ldhl sp, #0
        ld a, (hl)
        ldh (_g_wm), a
noreal: ld a, (0xC100)
        or a
        jp z, noblank
        SAVE
        call blanked
        GO go, 10, 17
        RESTORE
        ld hl, #0xC100
        inc (hl)
        ld hl, #_g_nleft
        inc (hl)
noblank:
        .endm

; lays the letter whose count DE points at: count, bit, points
taken:  ld a, (de)
        dec a
        ld (de), a
        ld b, a                 ; B: how many like it are still on the rack
        ldh a, (_g_c)
        add #0xA0
        ld l, a
        ld h, #SQ
        ld (hl), e
        sub #0x10               ; the letter bonus
        ld l, a
        ld a, (hl)
        add e
        ld l, a
        ld h, #PT
        ld c, (hl)              ; C: its points
        ld a, e
        add #0x20
        ld l, a
        ld h, #CN
        ld a, (hl)
        jr used
blanked:
        ld hl, #0xC100
        dec (hl)
        ld b, (hl)
        ldh a, (_g_c)
        add #0xA0
        ld l, a
        ld h, #SQ
        ld a, e
        or #0x80
        ld (hl), a
        ld c, #0
        ld hl, #0xC120
        ld a, (hl)
used:   add b
        add #0x40
        ld l, a
        ld h, #CN
        ldh a, (_g_used)
        or (hl)
        ldh (_g_used), a
        ld hl, #_g_nleft
        dec (hl)
; C points on the square: the main word, the word across, the word bonus
        ld hl, #_g_ms
        ld a, (hl)
        add c
        ld (hl+), a
        jr nc, 1$
        inc (hl)
1$:     ldh a, (_g_c)
        add #0xC0
        ld l, a
        ld h, #SQ
        ld a, (hl)
        or a
        ret z
        ldh a, (_g_c)
        add #0x70
        ld l, a
        ld h, #SQ
        ld a, (hl)
        ld d, a                 ; D: high byte across, or FF
        inc a
        jr z, 2$
        ld a, l
        sub #0x10
        ld l, a
        ld a, (hl)
        add c
        ld e, a
        jr nc, 2$
        inc d
2$:     ldh a, (_g_c)
        add #0x80
        ld l, a
        ld a, (hl)
        or a
        jr nz, 5$
        bit 7, d
        ret nz
3$:     ldh a, (_g_cs)
        add e
        ldh (_g_cs), a
        ldh a, (_g_cs+1)
        adc d
        ldh (_g_cs+1), a
        ret
5$:     dec a
        jr nz, 6$
        ldh a, (_g_wm)
        add a, a
        ldh (_g_wm), a
        bit 7, d
        ret nz
        sla e
        rl d
        jr 3$
6$:     ldh a, (_g_wm)
        ld b, a
        add a, a
        add b
        ldh (_g_wm), a
        bit 7, d
        ret nz
        ld h, d
        ld l, e
        add hl, hl
        add hl, de
        ld d, h
        ld e, l
        jr 3$

; the play from square E to square D is a word: its equity, and if it beats the last one kept, to C with it. Keeps BC HL
finish: push hl
        push bc
        push de
        ld hl, #_g_ms
        ld a, (hl+)
        ld d, (hl)
        ld e, a
        ldh a, (_g_wm)
        ld hl, #0
1$:     add hl, de
        dec a
        jr nz, 1$
        ldh a, (_g_cs)
        ld e, a
        ldh a, (_g_cs+1)
        ld d, a
        add hl, de
        ldh a, (_g_used)
        ld c, a
        ld b, #FN
        ld a, (bc)
        ld e, a
        set 7, c
        ld a, (bc)
        ld d, a
        add hl, de
        ldh a, (_g_thresh)      ; thresh - eq: a play counts if it is negative
        sub l
        ldh a, (_g_thresh+1)
        ld b, a
        sbc h
        ld c, a
        ld a, b
        xor h
        jr z, 2$
        bit 7, a
        jr z, 2$
        ld a, b                 ; signs differ: it beats it if thresh is the negative one
        cpl
        ld c, a
        bit 7, b
        jr z, 3$
        ld c, #0x80
        jr 2$
3$:     ld c, #0
2$:     pop de
        bit 7, c
        jr z, 9$
        ld a, l
        ldh (_g_eq), a
        ld a, h
        ldh (_g_eq+1), a
        ld a, e
        ldh (_g_from), a
        ld a, d
        ldh (_g_to), a
        ld a, #1
        ld (BANKREG), a
        call _record_gb
        ldh a, (bank)
        ld (BANKREG), a
9$:     pop bc
        pop hl
        ret

; HL past a node's first byte B: HL = its list of children, its bank in place; Z if it has none
child:  bit 7, b
        jr nz, 1$
        ld a, (hl)
        or a
        ret z
        dec hl
        ld e, a
        ld d, #0
        add hl, de
        add hl, de
        or #1
        ret
1$:     ld a, (hl+)
        ldh (bank), a
        ld c, a
        ld a, (hl+)
        ld h, (hl)
        ld l, a
        ld a, c
        ld (BANKREG), a
        or a
        ret

; ---- right of the anchor
goright:                        ; a tile laid on g_c, its node HL B
        bit 5, b
        jr z, 1$
        ldh a, (_g_c)
        ld d, a
        inc a
        ld e, a
        push hl
        ld h, #SQ
        ld l, a
        ld a, (hl)
        pop hl
        or a
        jr nz, 1$
        ldh a, (_g_first)
        ld e, a
        call finish
1$:     call child
        ret z
        ldh a, (_g_c)
        inc a
        ldh (_g_c), a
right:  ldh a, (_g_c)
        cp #15
        ret z
        ld e, a
        ld d, #SQ
        ld a, (de)
        or a
        jp nz, through
        LOOP hitr
through:
        and #31
        ld c, a
1$:     ld a, (hl+)
        ld b, a
        and #31
        cp c
        jr z, 3$
        ld a, b
        add a, a
        jr nc, 2$
        inc hl
        inc hl
2$:     inc hl
        add a, a
        jr nc, 1$
        ret
3$:     ld a, e
        add #0xB0
        ld e, a
        ld a, (de)
        ld e, a
        ldh a, (_g_ms)
        add e
        ldh (_g_ms), a
        jp nc, goright
        ldh a, (_g_ms+1)
        inc a
        ldh (_g_ms+1), a
        jp goright
hitr:   HIT goright

; ---- at the anchor and left of it: spelled right to left, then the separator, always first in its list
goleft: bit 5, b
        jr z, 1$
        push hl
        ldh a, (_g_a)
        ld d, a
        inc a
        ld l, a
        ld h, #SQ
        ld a, (hl)
        pop hl
        or a
        jr nz, 1$
        ldh a, (_g_c)
        ld e, a
        call finish
1$:     call child
        ret z
        ldh a, (_g_left)
        ld e, a
        ldh a, (_g_c)
        cp e
        jr z, 2$
        ld c, a
        ldh a, (bank)
        ld b, a
        push bc
        push hl
        ld a, c
        dec a
        ldh (_g_c), a
        call left
        pop hl
        pop bc
        ld a, c
        ldh (_g_c), a
        ld a, b
        ldh (bank), a
        ld (BANKREG), a
2$:     ld a, (hl+)
        ld b, a
        and #31
        ret nz
        call child
        ret z
        ldh a, (_g_c)
        ldh (_g_first), a
        ldh a, (_g_a)
        inc a
        ldh (_g_c), a
        jp right
left:   LOOP hitl
hitl:   HIT goleft
        .area _HRAM
_g_first:: .ds 1
