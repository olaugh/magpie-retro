; The leaves for the Z80 (leaves86.h): the two loops that take the time
;   sumsz   adds BC to the sums a set of tiles is part of; sumat walks the table of tools/mkinc.py
;   poolz   for a set of n tiles: the sum over every tile t of (its weight * the leave of the set and t), over 1024
	.module leavesz
	.allow_undocumented
	.include "banks.inc"
	.globl _sumsz, _sumat, _poolz
	.globl trz, _pn, _pbase, _pseg, _pwt
SLOT1 = 0xFFFE
ACC = 0xB400            ; the leaves added up, by the weight of the tile added: words
LIST = 0xB480           ; the tiles that have a weight, in order: 2 * tile, their place in ACC; 0FFh ends it
	.area _CODE
; void sumsz(s16 v): HL. The table's next entry: how many, then the places
_sumsz:: ld b, h
	ld c, l
	ld hl, (_sumat)
	ld a, (hl)
	inc hl
1$:	ld e, (hl)
	inc hl
	ld d, (hl)
	inc hl
	ex de, hl
	ex af, af'
	ld a, (hl)
	add a, c
	ld (hl), a
	inc l
	ld a, (hl)
	adc a, b
	ld (hl), a
	ex de, hl
	ex af, af'
	dec a
	jr nz, 1$
	ld (_sumat), hl
	ret
; s16 poolz(void): pn the tiles in the set; for each place 0 to pn that t may take, pseg twice the tile there (0FFh past the last) and pbase twice the number of the leave less t's part, with the
; weights before the table counted in. pwt: the weights, by place in ACC, 0 the end
_poolz:: push ix
	ld a, (SLOT1)
	push af
	ld ix, #0                       ; low: the row of tri, 64 bytes a row
	ld bc, #LIST
	ld de, (_pbase)
	ld a, (_pseg)
	ld ixh, a
	exx
	ld h, #>ACC
	exx
	ld a, (_pn)
	cp a, #3
	jr z, big
	ld a, #LV                       ; up to three tiles with t: all in the first bank
	ld (SLOT1), a
s1:	ld a, (bc)
	cp a, ixh
	jr nc, sseg
	inc c
	or a, ixl
	ld l, a
	ld h, #>trz
	ld a, (hl)
	inc l
	ld h, (hl)
	ld l, a
	add hl, de
	set 6, h
	ld a, (bc)
	inc c
	exx
	ld l, a
	exx
	ld a, (hl)
	inc l
	exx
	add a, (hl)
	ld (hl), a
	inc l
	exx
	ld a, (hl)
	exx
	adc a, (hl)
	ld (hl), a
	exx
	jp s1
sseg:	call nextseg
	jr nz, s1
	jr pmul
big:	ld a, (bc)
	cp a, ixh
	jr nc, bseg
	inc c
	or a, ixl
	ld l, a
	ld h, #>trz
	ld a, (hl)
	inc l
	ld h, (hl)
	ld l, a
	add hl, de
	ld a, h
	rlca
	rlca
	and a, #3
	add a, #LV
	ld (SLOT1), a
	ld a, h
	and a, #0x3F
	or a, #0x40
	ld h, a
	ld a, (bc)
	inc c
	exx
	ld l, a
	exx
	ld a, (hl)
	inc l
	exx
	add a, (hl)
	ld (hl), a
	inc l
	exx
	ld a, (hl)
	exx
	adc a, (hl)
	ld (hl), a
	exx
	jp big
bseg:	call nextseg
	jr nz, big
; the sums times their weights, 24 bits: in A HL
pmul:	pop af
	ld (SLOT1), a
	ld hl, #0
	xor a, a
	ld (sum2), a
	ld (sum), hl
	ld ix, #ACC
	ld iy, #_pwt
pm:	ld c, 0 (iy)
	ld b, 1 (iy)
	inc iy
	inc iy
	ld a, b
	or a, c
	jr z, pend_
	ld e, 0 (ix)
	ld d, 1 (ix)
	xor a, a
	ld 0 (ix), a
	ld 1 (ix), a
	inc ixl
	inc ixl
	bit 7, b                        ; the weight made positive
	jr z, 1$
	sub a, c
	ld c, a
	sbc a, a
	sub a, b
	ld b, a
	xor a, a
	sub a, e
	ld e, a
	sbc a, a
	sub a, d
	ld d, a
1$:	ld a, d                         ; DE to 24 bits, the third byte in A
	rla
	sbc a, a
	ld hl, (sum)
2$:	srl b
	rr c
	jr nc, 3$
	add hl, de
	ld ixh, a
	ld a, (sum2)
	adc a, ixh
	ld (sum2), a
	ld a, ixh
3$:	sla e
	rl d
	rla
	ld ixh, a                       ; anything left of the weight?
	ld a, b
	or a, c
	ld a, ixh
	jr nz, 2$
	ld (sum), hl
	ld ixh, #>ACC
	jr pm
pend_:	ld a, (sum2)                    ; over 1024
	ld hl, (sum)
	ld e, h
	ld d, a
	sra d
	rr e
	sra d
	rr e
	pop ix
	ret
; the next place t may take; Z when there is none
nextseg: ld a, ixl
	rlca
	rlca
	and a, #3
	ld l, a
	ld a, (_pn)
	cp a, l
	ret z
	inc l
	ld a, l
	rrca
	rrca
	ld ixl, a
	ld a, l
	ld h, #0
	ld de, #_pseg
	add hl, de
	ld e, (hl)
	ld ixh, e
	add a, a
	ld hl, #_pbase
	add a, l
	ld l, a
	jr nc, 1$
	inc h
1$:	ld e, (hl)
	inc hl
	ld d, (hl)
	or a, #1
	ret
	.area _DATA
_sumat:: .ds 2
sum:	.ds 2
sum2:	.ds 1
