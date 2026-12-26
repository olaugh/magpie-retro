; Start, interrupts and the mapper. Slot 0 bank 0, always; slot 1 code, or words and leaves while they are read; slot 2 cartridge RAM, always
	.module crt0
	.globl _main, l__INITIALIZER, s__INITIALIZER, s__INITIALIZED
	.globl _frames, _paused, _mark, _markat
	.area _HEADER (ABS)
	.org 0
	di
	im 1
	ld sp, #0xDFF0
	jp init
	.org 0x38
	push af
	in a, (0xBF)
	ld a, (_frames)
	inc a
	ld (_frames), a
	jr nz, 1$
	ld a, (_frames+1)
	inc a
	ld (_frames+1), a
1$:	pop af
	ei
	reti
	.org 0x66                       ; Pause on the Master System
	push af
	ld a, #1
	ld (_paused), a
	pop af
	retn
	.area _HOME
	.area _CODE
	.area _INITIALIZER
	.area _GSINIT
	.area _GSFINAL
	.area _DATA
	.area _INITIALIZED
	.area _BSEG
	.area _BSS
	.area _HEAP
	.area _CODE
init:	ld hl, #0xFFFC
	ld (hl), #8
	inc l
	ld (hl), #0
	inc l
	ld (hl), #1
	inc l
	ld (hl), #2
	ld hl, #0xC000
	ld de, #0xC001
	ld bc, #0x1FEF
	ld (hl), #0
	ldir
	ld bc, #l__INITIALIZER
	ld a, b
	or a, c
	jr z, 1$
	ld de, #s__INITIALIZED
	ld hl, #s__INITIALIZER
	ldir
1$:	ld a, #0xE0                     ; mode 4, interrupt at the end of the picture
	out (0xBF), a
	ld a, #0x81
	out (0xBF), a
	ld a, #0x06
	out (0xBF), a
	ld a, #0x80
	out (0xBF), a
	in a, (0xBF)
	ei
	call _main
2$:	halt
	jr 2$
; void mark(void): the frame and the line now, at markat
_mark::	ld hl, (_markat)
	di
	ld a, (_frames)
	ld (hl), a
	inc hl
	ld a, (_frames+1)
	ld (hl), a
	inc hl
	in a, (0x7E)
	ld (hl), a
	ei
	inc hl
	ld (_markat), hl
	ret
	.area _DATA
_frames: .ds 2
_paused: .ds 1
_markat: .ds 2
