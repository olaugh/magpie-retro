; long __mulsint2slong(int a, int b): HL x DE to HLDE, which SDCC's z80.lib here lacks
	.module mulz
	.globl ___mulsint2slong
	.area _CODE
___mulsint2slong::
	ld a, h
	xor a, d
	push af
	bit 7, h
	jr z, 1$
	xor a, a
	sub a, l
	ld l, a
	sbc a, a
	sub a, h
	ld h, a
1$:	bit 7, d
	jr z, 2$
	xor a, a
	sub a, e
	ld e, a
	sbc a, a
	sub a, d
	ld d, a
2$:	ld b, h
	ld c, l
	ld hl, #0
	ld a, #16
3$:	add hl, hl
	rl e
	rl d
	jr nc, 4$
	add hl, bc
	jr nc, 4$
	inc de
4$:	dec a
	jr nz, 3$
	ex de, hl
	pop af
	rla
	ret nc
	xor a, a
	sub a, e
	ld e, a
	ld a, #0
	sbc a, d
	ld d, a
	ld a, #0
	sbc a, l
	ld l, a
	ld a, #0
	sbc a, h
	ld h, a
	ret
