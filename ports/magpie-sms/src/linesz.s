; Lines and bounds for the Z80 (fast86.h). A line's page: searchz.s has the first fields
;   mklinez   brings a page up to date with the board and the rack: lpage, letp, cscp, bonp the board from the line's first square, fitp its letters. 0: nothing on it or across it
;   endsz     the bounds of the words that start on square A: endb, lim
	.module linesz
	.allow_undocumented
	.globl _mklinez, _endsz
	.globl _lpage, _letp, _cscp, _bonp, _fitp, _fitl, _fitn, _blkm, _rmk, _points, _lim, _nrack, _desc8, _keepval
ENDB = 0xC040
XM = 0x10
TL = 0x20
ST = 0x30
P8 = 0x40
SW = 0x50
XB = 0x60
PB = 0x70
PQ = 0x80
FL = 0x90       ; 1 letter premium, 2 a triple one, 4 double word, 8 triple word, 16 a tile, 32 a tile is next, 64 crossed, 128 no further
XL = 0xA0       ; the most the crossing word makes, eighths: low bytes, then high
XH = 0xB0
; fields past 7Fh are reached with IX 80h on
F2 = 0x80
	.area _CODE
_mklinez:: push ix
	ld a, (_lpage)
	ld ixh, a
	ld ixl, #0
	xor a, a
	ld (has), a
	ld hl, (_bonp)
	push hl
	ld hl, (_cscp)
	push hl
	ld hl, (_letp)
	exx
	pop de
	pop bc
	exx
	push hl
	exx
	pop hl                          ; HL' let, DE' csc, BC' bon
ml:	ld a, (bc)
	inc bc
	ex af, af'
	ld a, (hl)
	inc hl
	or a, a
	jr nz, mtile
	ld a, (de)
	inc de
	inc a
	jp nz, mcross
	cp a, 0 (ix)
	jp nz, mfree
mn:	inc ixl
	ld a, ixl
	cp a, #15
	jp nz, ml
	ld 0 (ix), #3
	ld de, #F2
	add ix, de
	ld FL-F2 (ix), #128
	exx
	pop ix
	ld a, (has)
	ret
mtile:	inc de
	exx
	ld c, a
	and a, #31
	ld TL (ix), a
	ld e, a
	ld 0 (ix), #2
	xor a, a
	ld ST (ix), a
	ld SW (ix), a
	ld PB (ix), a
	inc a
	ld (has), a
	bit 7, c
	ld a, #0
	jr nz, 1$
	ld d, a
	ld hl, #_points
	add hl, de
	ld a, (hl)
	add a, a
	add a, a
	add a, a
1$:	ld P8 (ix), a
	push ix
	pop hl
	set 7, l
	set 4, l
	ld (hl), #16
	dec l
	set 5, (hl)
	exx
	jp mn
; a tile or a crossing gone, or never looked at
mfree:	exx
	ld c, #0
	jr free1
; no tile here: that the square before knows
notile:	push ix
	pop hl
	set 7, l
	set 4, l
	dec l
	res 5, (hl)
	ret
free1:	call notile
	ld 0 (ix), c
	ex af, af'
	ld e, a
	ld d, #0
	ld hl, #swof
	add hl, de
	ld a, (hl)
	ld SW (ix), a
	or a, a
	ld b, a
	ld hl, #pgof
	add hl, de
	ld a, (hl)
	push ix
	pop hl
	set 7, l
	ld (hl), a
	inc b
	dec b
	jr z, 1$
	xor a, a
1$:	ld PB (ix), a
	set 4, l
	push hl
	ld hl, #flof
	add hl, de
	ld a, (hl)
	pop hl
	ld (hl), a
	exx
	jp mn
mcross:	dec a
	exx
	ld XB (ix), a
	ld a, #1
	ld (has), a
	call notile
	ld a, #1
	ld 0 (ix), a
	xor a, a
	ld PB (ix), a
	ld a, ixl
	add a, a
	add a, a
	ld hl, (_fitp)
	add a, l
	ld l, a
	jr nc, 1$
	inc h
1$:	push hl
	ld de, (_rmk)                   ; does anything fit?
	ld a, (hl)
	and a, e
	ld c, a
	inc l
	ld a, (hl)
	and a, d
	or a, c
	ld c, a
	inc l
	ld de, (_rmk+2)
	ld a, (hl)
	and a, e
	or a, c
	ld c, a
	inc l
	ld a, (hl)
	and a, d
	or a, c
	pop hl
	jr nz, 2$
	ld XM (ix), #0x80
	push ix
	pop hl
	set 7, l
	set 4, l
	ld (hl), #128
	ld a, #0
	ld P8 (ix), a
	ex af, af'
	ld e, a
	ld d, #0
	ld hl, #swof
	add hl, de
	ld a, (hl)
	or a, #0x80
	ld SW (ix), a
	call page
	exx
	jp mn
2$:	ld a, (_blkm)
	or a, #0x80
	ld c, a                         ; the mask
	ld d, #0                        ; the best points
	ld a, (_fitn)
	or a, a
	jr z, 5$
	ld b, a
	push iy
	ld iy, #_fitl
	ld e, l
3$:	ld a, e
	or a, 0 (iy)
	ld l, a
	ld a, (hl)
	and a, 1 (iy)
	jr z, 4$
	ld a, 2 (iy)
	or a, c
	ld c, a
	ld a, 3 (iy)
	cp a, d
	jr c, 4$
	ld d, a
4$:	inc iy
	inc iy
	inc iy
	inc iy
	djnz 3$
	pop iy
5$:	ld XM (ix), c
	ex af, af'
	ld e, a                         ; the premium
	ld a, d
	dec e
	jr nz, 6$
	add a, d
6$:	dec e
	jr nz, 7$
	add a, d
	add a, d
7$:	inc e
	inc e
	add a, a
	add a, a
	add a, a
	ld P8 (ix), a
	ld c, a
	ld b, #0
	ld d, b
	push de
	ld l, XB (ix)
	ld h, b
	add hl, hl
	add hl, hl
	add hl, hl
	add hl, bc
	ld c, l
	ld b, h
	ld a, e
	cp a, #3
	jr c, 8$
	add hl, bc
	cp a, #4
	jr c, 8$
	add hl, bc
8$:	ld c, l
	ld b, h
	pop de
	push ix
	pop hl
	set 7, l
	set 5, l
	ld (hl), c                      ; XL
	ld a, l
	add a, #0x10
	ld l, a
	ld (hl), b                      ; XH
	ld hl, #swof
	add hl, de
	ld a, (hl)
	or a, #0x80
	ld SW (ix), a
	ld hl, #flof
	add hl, de
	ld a, (hl)
	and a, #12
	or a, #64
	push ix
	pop hl
	set 7, l
	set 4, l
	ld (hl), a
	call page
	exx
	jp mn
page:	ld hl, #pgof
	add hl, de
	ld a, (hl)
	push ix
	pop hl
	set 7, l
	ld (hl), a
	ret
swof:	.db 0, 0, 0, 2, 3
flof:	.db 0, 1, 3, 4, 8
pgof:	.db 0xC2, 0xC3, 0xC4, 0xC2, 0xC2

; ---- For every end e of a word from square A: (the points on the board, the most the crossed squares add, the rack's highest tiles on the open ones and again on the letter premiums)
; times the word's multiplier, the most the crossing words make, and keepval of the tiles left. Then endb[e] is made the best from e on.
; IX the square 80h on in its page, IY endb's, BC the word's points, DE the crossing words', HL' next of desc8, DE' keepval of the tiles left, C' the tiles left
	.macro ADDBC ?n
	add a, c
	ld c, a
	jr nc, n
	inc b
n:
	.endm
_endsz:: push ix
	ld c, a
	ld (start), a
	ld a, (_lpage)
	ld ixh, a
	ld a, c
	or a, #0x80
	ld ixl, a
	ld a, c
	add a, a
	ld e, a
	ld d, #0
	ld iy, #ENDB
	add iy, de
	exx
	ld a, (_nrack)
	ld c, a
	add a, a
	ld hl, #_keepval
	add a, l
	ld l, a
	jr nc, 1$
	inc h
1$:	ex de, hl
	ld hl, #_desc8
	ld (n2), hl
	ld (n3), hl
	exx
	ld bc, #0
	ld d, b
	ld e, b
	ld a, #1
	ld (mult), a
	bit 4, FL-F2 (ix)
	jr z, eopen
; tiles come first: no word yet
2$:	ld a, P8-F2 (ix)
	ADDBC
	call none
	bit 4, FL-F2 (ix)
	jr nz, 2$
	jr ej
; open squares before the first that joins the word to the board
eopen:	ld a, FL-F2 (ix)
	ld h, a
	and a, #0xD0
	jr nz, 1$
	exx
	dec c
	jp m, eoutx
	dec de
	dec de
	ld a, (hl)
	inc hl
	exx
	ADDBC
	ld a, h
	or a, a
	call nz, prem
	call none
	jr eopen
1$:	jp m, eout
ej:	ld a, FL-F2 (ix)                ; joined
	or a, a
	jr nz, esome
	exx
	dec c
	jp m, eoutx
	dec de
	dec de
	ld a, (hl)
	inc hl
	exx
	ADDBC
eval:	ld h, b
	ld l, c
	ld a, (mult)
	dec a
	jr z, 2$
1$:	add hl, bc
	dec a
	jr nz, 1$
2$:	add hl, de
	exx
	ld a, (de)
	inc de
	exx
	add a, l
	ld l, a
	exx
	ld a, (de)
	dec de
	exx
	adc a, h
	ld h, a
	ld 0 (iy), l
	ld 1 (iy), h
	inc iy
	inc iy
	inc ixl
	jr ej
esome:	jp m, eout
	ld h, a
	bit 4, a
	jr nz, 2$
	exx
	dec c
	jp m, eoutx
	dec de
	dec de
	exx
	bit 6, h
	jr nz, 1$
	exx
	ld a, (hl)
	inc hl
	exx
	ADDBC
	call prem
	jr 3$
1$:	ld a, XL-F2 (ix)                ; crossed
	add a, e
	ld e, a
	ld a, XH-F2 (ix)
	adc a, d
	ld d, a
	ld a, h
	and a, #12
	call nz, prem                   ; 1 and 2 are never set here
2$:	ld a, P8-F2 (ix)
	bit 4, h
	jr nz, 4$
	bit 6, h
	jr z, 3$
4$:	ADDBC
3$:	bit 5, h                        ; a tile is next: no end
	jp z, eval
	call none
	jp ej
none:	ld 0 (iy), #<(-32000)
	ld 1 (iy), #>(-32000)
	inc iy
	inc iy
	inc ixl
	ret
; the premiums of an open square, flags in H: the next highest tile once more, or twice; the word's multiplier
prem:	bit 0, h
	jr z, 2$
	push hl
	ld hl, (n2)
	ld a, (hl)
	inc hl
	ld (n2), hl
	ADDBC
	pop hl
	bit 1, h
	jr z, 2$
	push hl
	ld hl, (n3)
	ld a, (hl)
	inc hl
	ld (n3), hl
	ADDBC
	pop hl
2$:	ld a, h
	and a, #12
	ret z
	ld a, (mult)
	ld l, a
	add a, a
	bit 3, h
	jr z, 3$
	add a, l
3$:	ld (mult), a
	ret
eoutx:	exx
eout:	ld a, #255
	ld (_lim), a
	push iy
	pop hl                          ; past the last
	ld a, ixl
	and a, #15
	ld b, a
	ld a, (start)
	ld c, a
	ld a, b
	sub a, c
	jr z, efin
	ld b, a                         ; squares written
	dec hl
	ld d, (hl)
	dec hl
	ld e, (hl)
	ld a, d
	cp a, #>(-32000)
	jr nz, 1$
	ld a, e
	cp a, #<(-32000)
	jr z, efin
1$:	ld a, c
	add a, b
	dec a
	ld (_lim), a
	jr 4$
2$:	dec hl                          ; DE the best from the next on
	ld a, (hl)
	ld c, a
	dec hl
	ld a, e                         ; de < (hl)?
	sub a, (hl)
	ld a, d
	sbc a, c
	jp po, 3$
	xor a, #0x80
3$:	jp p, 5$
	ld e, (hl)
	ld d, c
	jr 4$
5$:	ld (hl), e
	inc hl
	ld (hl), d
	dec hl
4$:	djnz 2$
efin:	pop ix
	ret
	.area _DATA
has:	.ds 1
start:	.ds 1
n2:	.ds 2
n3:	.ds 2
mult:	.ds 1
