; TEST PROGRAM of the retro-scrabble project, December 2026. NOT Monty, and no
; part of Ritam's firmware. It exercises the keys, display and sleep of the
; Monty hardware as MAME's driver describes them, with Master Monty's memory map
; (ROM at 0, RAM at 7800), so that automation/monty can be tested without ROMs.
;
;   line 0  OUR TEST
;   line 1-2  what was typed, then a flashing cursor
;   line 3  DONE, or COUNT and two digits
; Letters and Blank are echoed; Erase takes one back; Enter shows DONE;
; Option counts from 00 to 99 (about 10 s), then DONE; Z+Option shows the digits.
; After about 10 s without a key it executes HALT. A key then causes RESET
; (done by the hardware) and the program goes on from its RAM.
; SDCC's sdasz80 syntax.

	.module mtytest
RAM	= 0x7800
magic	= RAM+0		; 2 bytes
cur	= RAM+2		; characters typed, 0-16
blink	= RAM+3
idle	= RAM+4		; 2 bytes
prev	= RAM+6		; key seen last time
digits	= RAM+7		; digit page shown
count	= RAM+8
cells	= RAM+0x20	; the 32 characters shown
COOKIE	= 0x5454

	.area CODE (ABS)
	.org 0
	di
	ld	sp, #0x7ff0
	jp	start

	.org 0x66
	retn

	.org 0x80
start:	ld	hl, (magic)
	ld	de, #COOKIE
	or	a, a
	sbc	hl, de
	jr	z, warm
	ld	hl, #RAM	; cold start
	ld	de, #RAM+1
	ld	bc, #0xff
	ld	(hl), #0
	ldir
	ld	hl, #COOKIE
	ld	(magic), hl
	xor	a, a		; bus mode 3 for both LCD chips
	out	(0x00), a
	ld	a, #6
	out	(0xbf), a
	out	(0x02), a
	out	(0xbf), a
	ld	e, #0
	ld	b, #32
1$:	ld	a, #0x20
	call	putc
	inc	e
	djnz	1$
	ld	hl, #title
	ld	e, #0
	call	puts
	jr	main
warm:	xor	a, a		; woken by a key: it counts as newly pressed
	ld	(prev), a
	ld	h, a
	ld	l, a
	ld	(idle), hl

main:	call	tick
	call	cursor
	call	scan
	ld	hl, #prev
	cp	a, (hl)
	jr	z, nokey
	ld	(hl), a
	or	a, a
	jr	z, nokey
	ld	hl, #0
	ld	(idle), hl
	call	event
	jr	main
nokey:	ld	hl, (idle)
	inc	hl
	ld	(idle), hl
	ld	de, #600
	or	a, a
	sbc	hl, de
	jr	c, main
	ld	c, #0x20	; sleep with the cursor hidden
	call	curchr
	halt
	jr	main

; one step of the flashing cursor: 32 ticks on, 32 off
cursor:	ld	hl, #blink
	inc	(hl)
	ld	a, (hl)
	and	a, #0x1f
	ret	nz
	ld	c, #0x20
	bit	5, (hl)
	jr	z, curchr
	ld	c, #0x5b
curchr:	ld	a, (cur)	; draw C at the cursor
	cp	a, #16
	ret	nc
	ld	b, a
	ld	a, (digits)
	or	a, a
	ret	nz
	ld	a, b
	add	a, #8
	ld	e, a
	ld	a, c
	jp	putc

event:	ld	b, a		; A = key code
	ld	hl, #blanks	; clear line 3
	ld	e, #24
	call	puts
	ld	a, (digits)
	or	a, a
	jr	z, 1$
	xor	a, a
	ld	(digits), a
	ld	(cur), a
	ld	hl, #blanks
	ld	e, #8
	call	puts
	ld	hl, #blanks
	call	puts
1$:	ld	a, b
	cp	a, #1
	jr	z, enter
	cp	a, #2
	jr	z, erase
	cp	a, #3
	jr	z, option
	cp	a, #31
	jr	z, chord
	ld	e, a		; a character
	ld	d, #0
	ld	hl, #keys-1
	add	hl, de
	ld	a, (cur)
	cp	a, #16
	ret	nc
	add	a, #8
	ld	e, a
	ld	a, (hl)
	call	putc
	ld	hl, #cur
	inc	(hl)
showc:	ld	a, #0x1f	; show the new cursor at the next tick
	ld	(blink), a
	ld	c, #0x20
	jp	curchr
enter:	ld	hl, #done
	ld	e, #24
	jp	puts
erase:	ld	a, (cur)
	or	a, a
	ret	z
	ld	c, #0x20
	call	curchr
	ld	hl, #cur
	dec	(hl)
	jr	showc
chord:	ld	c, #0x20
	call	curchr
	ld	a, #1
	ld	(digits), a
	ld	hl, #digs
	ld	e, #8
	jp	puts

option:	ld	c, #0x20	; count to 99 without looking at the keys
	call	curchr
	ld	hl, #counts
	ld	e, #24
	call	puts
	xor	a, a
1$:	ld	(count), a
	ld	b, #-1		; tens
2$:	inc	b
	sub	a, #10
	jr	nc, 2$
	add	a, #0x3a	; ones
	ld	e, #31
	call	putc
	ld	a, b
	add	a, #0x30
	dec	e
	call	putc
	ld	b, #6
3$:	call	tick
	djnz	3$
	ld	a, (count)
	inc	a
	cp	a, #100
	jr	c, 1$
	jr	enter

; A = 0 no key; 1-30 port*5+bit+1; 31 Z+Option
scan:	ld	bc, #0x0001	; C selects the port
	ld	e, #1
1$:	in	a, (c)
	cpl
	and	a, #0x1f
	jr	nz, 2$
	ld	a, e
	add	a, #5
	ld	e, a
	sla	c
	bit	6, c
	jr	z, 1$
	xor	a, a
	ret
2$:	bit	0, c
	jr	z, 3$
	cp	a, #0x14
	jr	nz, 3$
	ld	a, #31
	ret
3$:	rrca
	jr	c, 4$
	inc	e
	jr	3$
4$:	ld	a, e
	ret

; about 1/60 s: 2290 turns of 26 cycles at 3.58 MHz
tick:	push	bc
	ld	bc, #2290
1$:	dec	bc
	ld	a, b
	or	a, c
	jr	nz, 1$
	pop	bc
	ret

; the zero-ended text at HL from cell E on; E moves on
puts:	ld	a, (hl)
	or	a, a
	ret	z
	call	putc
	inc	hl
	inc	e
	jr	puts

; character A to cell E, in RAM and on the LCD
putc:	push	af
	push	bc
	push	de
	push	hl
	ld	hl, #cells
	ld	d, #0
	add	hl, de
	ld	(hl), a
	sub	a, #0x20
	ld	l, a
	ld	h, #0
	ld	b, h
	ld	c, l
	add	hl, hl
	add	hl, hl
	add	hl, bc
	ld	bc, #font
	add	hl, bc		; five columns
	ld	a, e
	rrca
	rrca
	rrca
	and	a, #3
	ld	d, a		; line
	and	a, #2		; address bit 1 selects the chip
	ld	c, a
	out	(c), a
	ld	a, e
	and	a, #7
	ld	b, a
	add	a, a
	add	a, a
	add	a, b
	bit	0, d		; odd lines are the chip's upper half
	jr	z, 1$
	or	a, #0x40
1$:	or	a, #0x80
	ld	c, a
	ld	b, #5
2$:	ld	a, (hl)
	out	(c), a
	inc	hl
	inc	c
	djnz	2$
	pop	hl
	pop	de
	pop	bc
	pop	af
	ret

title:	.asciz "OUR TEST"
blanks:	.asciz "        "
done:	.asciz "DONE    "
counts:	.asciz "COUNT   "
digs:	.asciz "0123456789-     "
; ports 0 to 5, bit 0 first, as in the driver
keys:	.ascii "???-ZYXWVUTSRQPONMLKJIHGFEDCBA"
font:	.include "font.inc"
