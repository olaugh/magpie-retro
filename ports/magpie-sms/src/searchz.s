; The inner parts of the search for the Z80 (fast86.h; the method is magpie-dos/pc5150's, src/search86.h says it in C)
;   testsz    the entries pin to pend of a level: those that may go on with a letter of want, carried on from there
;   levelz    makes the next level from the entries pin to pend, at pout
;   onz       carries a word on from the first square (the first play)
;   fitsz     the letters that make a word of the tiles from fa to fb with themselves at fj
;   wordz     whether tiles make a word;  leafz  a leave's value
; An arc that does not fit: read it, look its byte up in a page (TM: the rack's tiles that are that letter, or blanks; 80h for the last of a list), AND the tiles still there,
; jump if not 0: 35 clocks. HL is TM and the arc's byte, DE the next arc in slot 1, B 80h | tiles left, C the same less what does not fit the square,
; IX the square in its line's page. $FFFE, the bank of the letters, can be read back: work RAM lies under the mapper's registers
	.module searchz
	.allow_undocumented
	.include "banks.inc"            ; LB, NB, LW, LV: the words' first bank (a multiple of 4), banks of a plane, the bank past the last region, the leaves' first
	.globl _testsz, _levelz, _onz, _fitsz, _wordz, _leafz, _word86
	.globl _letm, _blkm, _fullx, _full, _limn, _lim, _conn, _first, _opens, _thresh, _lpage, _joinq, _tj, _want, _lwant, _pin, _pend, _pout, _prelim, _fullup, _wsq, _wleft, _fitp
	.globl _fp, _fa, _fj, _fb, _fset, kl
TM = 0xC1
FN = 0xC5
ENDB = 0xC040
SLOT1 = 0xFFFE
RAMC = 0xFFFC
; a line's page: 16 squares a field
XM = 0x10       ; 80h | the rack's tiles that fit a crossed square
TL = 0x20       ; a tile's letter
ST = 0x30       ; the word being made: 0 where a tile was, else letter, 80h more for a blank
P8 = 0x40       ; eighths: a tile's points, or the most a crossed square adds
SW = 0x50       ; 80h crossed; 2, 3 the word's multiplier
XB = 0x60       ; points of what crosses
PB = 0x70       ; the page of ST's points here; 0 where the square does more than that
PQ = 0x80       ; the page, always
	.area _CODE
; ---- the list the arc before DE leads to; L the arc. Z: none, and the bank is wrong. Changes A, C, H
kid:	dec de
	ld a, (SLOT1)
	ld h, a
	add a, #NB
	ld (SLOT1), a
	ld a, (de)
	ld c, a
	ld a, h
	add a, #2*NB
	ld (SLOT1), a
	ld a, (de)
	ld d, a
	or a, c
	ret z
	ld a, h
	and a, #0xFC
	bit 7, l
	jr z, 1$
	add a, #4
	cp a, #LW
	jr nz, 1$
	ld a, #LB
1$:	ld h, a
	ld a, d
	rlca
	rlca
	and a, #3
	add a, h
	ld (SLOT1), a
	ld e, c
	ld a, d
	and a, #0x3F
	or a, #0x40
	ld d, a
	ret

; ---- goes on from square IX at list DE with the tiles B
tile:	dec a
	ret nz                          ; the wall
	set 5, l
	ld c, (hl)
1$:	ld a, (de)
	inc de
	ld l, a
	and a, #31
	cp a, c
	jr z, 2$
	bit 6, l
	jr z, 1$
	ret
2$:	bit 5, l
	jr z, 3$
	ld a, (_fullx)                  ; nothing laid yet: no word of ours
	cp a, b
	call nz, word
3$:	ld a, (_limn)
	cp a, ixl
	ret z
	ret c
	call kid
	ret z
	inc ixl
go:	ld a, ixh
	ld h, a
	ld a, ixl
	ld l, a
	ld a, (hl)
	or a, a
	jr z, open
	dec a
	jr nz, tile
	set 4, l
	ld a, (hl)
	and a, b
	ld c, a
	jr scan
open:	ld c, b
scan:	ld a, c
	and a, #0x7F
	ret z
	ld h, #TM
again:
	.rept 12
	ld a, (de)
	inc de
	ld l, a
	ld a, (hl)
	and a, c
	jr nz, hit
	.endm
	jp again
hit:	ld h, a
	add a, a
	ret z                           ; the end, and nothing here
	ld a, (_letm)
	and a, h
	jr z, blank
	push hl
	ld h, a
	neg
	and a, h
	ld h, a
	xor a, a
	call lay
	pop hl
blank:	ld a, (_blkm)
	and a, h
	jr z, next
	push hl
	ld h, a
	neg
	and a, h
	ld h, a
	ld a, 0 (ix)
	or a, a
	call nz, fitting
	ld a, #0x80
	call z, lay
	pop hl
next:	bit 7, h
	ret nz
	ld a, (_limn)                   ; a word found may have brought the last square worth reaching nearer
	cp a, ixl
	ret c
	ld h, #TM
	jp again

; ---- lays the rack's tile H by arc L on square IX, and goes on. A: 80h for a blank
lay:	push bc
	push de
	push ix
	ld c, a
	ld a, (SLOT1)
	push af
	ld a, h
	cpl
	and a, b
	ld b, a
	ld a, l
	and a, #31
	or a, c
	ld ST (ix), a
	bit 5, l
	call nz, word
	ld a, (_limn)
	cp a, ixl
	jr z, 1$
	jr c, 1$
	call kid
	jr z, 1$
	inc ixl
	call go
1$:	pop af
	ld (SLOT1), a
	pop ix
	pop de
	pop bc
	ret

; Z when the letter of arc L fits square IX; keeps HL, BC, DE
fitting: push hl
	push bc
	ld a, l
	and a, #7
	ld b, a
	inc b
	ld a, l
	rrca
	rrca
	rrca
	and a, #3
	ld c, a
	ld a, ixl
	add a, a
	add a, a
	add a, c
	ld hl, (_fitp)
	add a, l
	ld l, a
	jr nc, 1$
	inc h
1$:	ld a, (hl)
2$:	rrca
	djnz 2$
	ccf
	ld a, #0
	rla
	or a, a
	pop bc
	pop hl
	ret

; ---- the word that ends on square IX: if it is worth more than thresh C takes it. Keeps everything
word:	ld a, 1 (ix)
	cp a, #2
	ret z                           ; a tile follows
	ld a, (_conn)
	cp a, ixl
	jr z, 1$
	ret nc
1$:	push hl
	push de
	push bc
	ld a, b
	ld (_wleft), a
	ld a, (_opens)
	or a, a
	jp nz, toc
	ld a, ixl
	add a, a
	add a, #<ENDB
	ld l, a
	ld h, #>ENDB
	ld e, (hl)
	inc l
	ld d, (hl)
	ld hl, (_thresh)
	or a, a
	sbc hl, de
	ld a, h
	jp po, 2$
	xor a, #0x80
2$:	or a, a
	jp p, wno
	ld hl, (entry)
	ld a, h
	or a, l
	call nz, fill
	ld a, #1
	ld (wm), a
	ld a, ixh
	ld h, a
	ld a, (_first)
	or a, #ST
	ld l, a
	xor a, a
	ld b, a
	ld c, a
	ld (cs), a
	ld (cs+1), a
sl:	ld a, (hl)
	or a, a
	jr z, board
	ld e, a
	set 6, l
	ld d, (hl)
	inc d
	dec d
	jr z, more
	res 6, l
	ld a, (de)
	add a, c
	ld c, a
	jr nc, sn
	inc b
sn:	ld a, l
	sub a, #ST
	cp a, ixl
	jr z, sum
	inc l
	jr sl
board:	ld a, l
	xor a, #0x70
	ld l, a
	ld a, (hl)
	add a, c
	ld c, a
	jr nc, 1$
	inc b
1$:	ld a, l
	xor a, #0x70
	ld l, a
	jr sn
more:	ld a, l                         ; crossed, or a word premium
	add a, #0x10
	ld l, a
	ld d, (hl)
	ld a, (de)
	ld e, a
	ld d, #0
	add a, c
	ld c, a
	jr nc, 1$
	inc b
1$:	ld a, l
	sub a, #0x30
	ld l, a
	ld a, (hl)
	or a, a
	jp p, 4$
	push af
	push hl
	set 5, l                        ; XB: 60h is 50h ^ 30h
	res 4, l
	ld l, (hl)
	ld h, #0
	add hl, hl
	add hl, hl
	add hl, hl
	add hl, de
	ex de, hl
	ld hl, (cs)
	add hl, de
	and a, #3
	jr z, 3$
	dec a
	dec a
	jr z, 2$
	add hl, de
2$:	add hl, de
3$:	ld (cs), hl
	pop hl
	pop af
	and a, #3
	jr z, 6$
4$:	ld d, a
	ld a, (wm)
	ld e, a
	add a, a
	bit 0, d
	jr z, 5$
	add a, e
5$:	ld (wm), a
6$:	ld a, l
	sub a, #0x20
	ld l, a
	jr sn
sum:	ld hl, (cs)
	ld a, (wm)
1$:	add hl, bc
	dec a
	jr nz, 1$
	ex de, hl
	ld h, #FN
	ld a, (_wleft)
	ld l, a
	ld b, (hl)
	res 7, l
	ld c, (hl)
	ex de, hl
	add hl, bc
	ex de, hl
	ld hl, (_thresh)
	or a, a
	sbc hl, de
	ld a, h
	jp po, 2$
	xor a, #0x80
2$:	or a, a
	jp p, wno
toc:	ld a, (SLOT1)
	push af
	ld a, #1
	ld (SLOT1), a
	ld a, ixl
	ld (_wsq), a
	push ix
	call _word86
	pop ix
	pop af
	ld (SLOT1), a
wno:	pop bc
	pop de
	pop hl
	ret
; the letters of the beginning, from the last back
fill:	ld a, #12
	ld (RAMC), a
	ld a, (_tj)
	ld b, a
	ld de, #tmp
1$:	ld a, l
	or a, #6
	ld l, a
	ld a, (hl)
	and a, #31
	ld c, a
	inc l
	ld a, (hl)
	and a, #0x80
	or a, c
	ld (de), a
	inc de
	dec l
	ld a, (hl)
	dec l
	ld l, (hl)
	rlca
	rlca
	rlca
	and a, #7
	ld h, a
	add hl, hl
	add hl, hl
	add hl, hl
	set 7, h
	djnz 1$
	ld a, #8
	ld (RAMC), a
	ld a, (_tj)
	ld b, a
	ld a, ixh
	ld h, a
	ld a, (_first)
	or a, #ST
	ld l, a
2$:	dec de
	ld a, (de)
	ld (hl), a
	inc l
	djnz 2$
	ld hl, #0
	ld (entry), hl
	ret

; ---- entries of a level, 8 bytes: +0 the kinds of letters that go on, +2 their list, +4 its bank, +5 +6 the number of the entry before (11 bits) and the last letter,
; +7 the tiles used, 80h if the last is a blank
_testsz:: push ix
	ld a, (SLOT1)
	push af
	ld hl, (_pin)
tin:	ld a, #12
	ld (RAMC), a
	ld bc, (_want)
	ld de, #7
tl:
	.rept 8
	ld a, (hl)
	inc l
	and a, c
	jr nz, tf
	ld a, (hl)
	and a, b
	jr nz, tf
	add hl, de
	.endm
	push hl
	ld de, (_pend)
	or a, a
	sbc hl, de
	pop hl
	ld de, #7
	jr c, tl
	jr tdone
tf:	dec l
	push hl
	ld de, (_pend)
	or a, a
	sbc hl, de
	pop hl
	jr nc, tdone
	push hl
	ld a, (_tj)
	or a, a
	jr nz, 1$
	ld h, a
	ld l, a
1$:	ld (entry), hl
	pop hl
	push hl
	inc l
	inc l
	ld e, (hl)
	inc l
	ld d, (hl)
	inc l
	ld a, (hl)
	ld (SLOT1), a
	inc l
	inc l
	inc l
	ld a, (hl)
	cpl
	ld b, a
	ld a, (_full)
	and a, b
	or a, #0x80
	ld b, a
	ld a, #8
	ld (RAMC), a
	ld a, (_lpage)
	ld ixh, a
	ld a, (_joinq)
	ld ixl, a
	call go
	pop hl
	ld a, (_lim)
	inc a
	jr z, tdone
	ld de, #8
	add hl, de
	jp tin
tdone:	ld a, #8
	ld (RAMC), a
	pop af
	ld (SLOT1), a
	pop ix
	ret

_onz::	push ix
	ld a, (SLOT1)
	push af
	ld hl, #0
	ld (entry), hl
	ld a, #LB
	ld (SLOT1), a
	ld de, #0x4001
	ld a, (_fullx)
	ld b, a
	ld a, (_lpage)
	ld ixh, a
	ld ixl, #0
	call go
	jr tdone

_levelz:: ld a, (SLOT1)
	push af
	ld a, #12
	ld (RAMC), a
lv:	ld hl, (_pin)
	ld de, (_pend)
	or a, a
	sbc hl, de
	jr c, ldo
ldone:	ld a, #8
	ld (RAMC), a
	pop af
	ld (SLOT1), a
	ret
ldo:	add hl, de
	ld de, (_lwant)
	ld a, (hl)
	and a, e
	ld e, a
	inc l
	ld a, (hl)
	and a, d
	or a, e
	jr z, lnext
	inc l
	ld e, (hl)
	inc l
	ld d, (hl)
	inc l
	ld a, (hl)
	ld (SLOT1), a
	inc l
	inc l
	inc l
	ld a, (hl)
	and a, #0x7F
	ld (pmask), a
	cpl
	ld b, a
	ld a, (_full)
	and a, b
	or a, #0x80
	ld c, a
	ld a, l                         ; the entry's number
	ld l, h
	ld h, #0
	res 7, l
	add a, a
	adc hl, hl
	add a, a
	adc hl, hl
	add a, a
	adc hl, hl
	add a, a
	adc hl, hl
	add a, a
	adc hl, hl
	ld a, l
	ld (idx), a
	ld a, h
	rrca
	rrca
	rrca
	ld (idx+1), a
	ld h, #TM
la:
	.rept 8
	ld a, (de)
	inc de
	ld l, a
	ld a, (hl)
	and a, c
	jr nz, lhit
	.endm
	jp la
lnext:	ld hl, (_pin)
	ld de, #8
	add hl, de
	ld (_pin), hl
	jp lv
lhit:	ld h, a
	add a, a
	jr z, lnext
	push hl
	push de
	push bc
	ld a, (SLOT1)
	push af
	call kid
	jr z, lnone
	ld (kidp), de
	ld a, (SLOT1)
	ld (kidb), a
	ld bc, #0
	ld h, #>kl
1$:	ld a, (de)                      ; the letters of that list
	inc de
	ld l, a
	ld a, (hl)
	or a, c
	ld c, a
	inc h
	ld a, (hl)
	or a, b
	ld b, a
	dec h
	bit 6, l
	jr z, 1$
	ld (kidset), bc
	pop af
	ld (SLOT1), a
	pop bc
	pop de
	pop hl
	push hl
	push de
	push bc
	ld a, (_letm)
	and a, h
	jr z, 2$
	ld b, a
	neg
	and a, b
	call put
2$:	pop bc
	pop de
	pop hl
	ld a, (_blkm)
	and a, h
	jr z, 3$
	push hl
	push de
	push bc
	ld b, a
	neg
	and a, b
	or a, #0x80
	call put
	pop bc
	pop de
	pop hl
3$:	push hl
	push de
	ld hl, (_pout)
	ld de, (_prelim)
	or a, a
	sbc hl, de
	pop de
	pop hl
	jr nc, lfull
lmore:	bit 7, h
	jp nz, lnext
	ld h, #TM
	jp la
lnone:	pop af
	ld (SLOT1), a
	pop bc
	pop de
	pop hl
	jr lmore
lfull:	ld a, #1
	ld (_fullup), a
	jp ldone
; an entry for arc L, tile A
put:	ld b, a
	ld c, l
	ld hl, (_pout)
	ld de, (kidset)
	ld (hl), e
	inc l
	ld (hl), d
	inc l
	ld de, (kidp)
	ld (hl), e
	inc l
	ld (hl), d
	inc l
	ld a, (kidb)
	ld (hl), a
	inc l
	ld a, (idx)
	ld (hl), a
	inc l
	ld a, c
	and a, #31
	ld c, a
	ld a, (idx+1)
	or a, c
	ld (hl), a
	inc l
	ld a, (pmask)
	or a, b
	ld (hl), a
	inc hl
	ld (_pout), hl
	ret

; ---- looking words up. The arc with letter C of the list at DE: in L, DE past it. NZ: none
find:	ld a, (de)
	inc de
	ld l, a
	and a, #31
	cp a, c
	ret z
	bit 6, l
	jr z, find
	ret
; u8 wordz(void): fp the letters, fa how many; 0 or not
_wordz:: ld a, (SLOT1)
	push af
	ld a, #LB
	ld (SLOT1), a
	ld de, #0x4001
	ld (ix_), ix
	ld ix, (_fp)
	ld a, (_fa)
	ld b, a
1$:	ld a, 0 (ix)
	and a, #31
	ld c, a
	call find
	jr nz, 3$
	dec b
	jr z, 2$
	inc ix
	call kid
	jr nz, 1$
3$:	ld l, #0
2$:	pop af
	ld (SLOT1), a
	ld ix, (ix_)
	ld a, l
	and a, #0x20
	ret
; fitsz: fp a line of the board; the tiles fa to fj - 1 and fj + 1 to fb. fset: the letters
_fitsz:: ld a, (SLOT1)
	push af
	ld (ix_), ix
	ld hl, #0
	ld (_fset), hl
	ld (_fset+2), hl
	ld a, #LB
	ld (SLOT1), a
	ld de, #0x4001
	ld a, (_fa)
	ld b, a
1$:	ld a, (_fj)
	cp a, b
	jr z, 2$
	call fletter
	call find
	jr nz, fdone
	call kid
	jr z, fdone
	inc b
	jr 1$
2$:	ld a, (_fb)
	cp a, b
	jr nz, fafter
4$:	ld a, (de)                      ; nothing after
	inc de
	ld l, a
	bit 5, l
	call nz, setbit
	bit 6, l
	jr z, 4$
fdone:	pop af
	ld (SLOT1), a
	ld ix, (ix_)
	ret
fafter:	ld a, (de)
	inc de
	ld l, a
	push hl
	push de
	ld a, (SLOT1)
	push af
	ld a, (_fj)
	ld b, a
6$:	call kid
	jr z, 7$
	inc b
	call fletter
	call find
	jr nz, 7$
	ld a, (_fb)
	cp a, b
	jr nz, 6$
	bit 5, l
	jr z, 7$
	pop af
	pop de
	pop hl
	ld (SLOT1), a
	call setbit
	jr 8$
7$:	pop af
	ld (SLOT1), a
	pop de
	pop hl
8$:	bit 6, l
	jr z, fafter
	jr fdone
fletter: ld hl, (_fp)
	ld a, l
	add a, b
	ld l, a
	jr nc, 1$
	inc h
1$:	ld a, (hl)
	and a, #31
	ld c, a
	ret
setbit:	push hl
	push bc
	ld a, l
	and a, #7
	ld b, a
	inc b
	ld a, l
	rrca
	rrca
	rrca
	and a, #3
	ld hl, #_fset
	add a, l
	ld l, a
	jr nc, 3$
	inc h
3$:	xor a, a
	scf
1$:	rla
	djnz 1$
	or a, (hl)
	ld (hl), a
	pop bc
	pop hl
	ret
; s16 leafz(u16 i): number i of the leaves, in HL; the answer in DE. From -10 the weights
_leafz:: ld de, #10
	add hl, de
	add hl, hl
	ld a, (SLOT1)
	ld c, a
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
	ld e, (hl)
	inc l
	ld d, (hl)
	ld a, c
	ld (SLOT1), a
	ret
	.area _DATA
entry:	.ds 2
wm:	.ds 1
cs:	.ds 2
tmp:	.ds 8
pmask:	.ds 1
idx:	.ds 2
kidp:	.ds 2
kidb:	.ds 1
kidset:	.ds 2
ix_:	.ds 2
