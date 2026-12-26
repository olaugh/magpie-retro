| A copy of tools/mach/st0.s (24 December 2026) with ms_crit.
| Start of a TOS program: keeps only the memory it needs, takes its own stack, runs in supervisor mode.
	.section .start,"ax"
	.globl _start,tcall,ptr_vbl,ms_vec,ms_crit
_start:	move.l	4(%sp),%a5		| the base page; for a program started by TOS (0 for an accessory)
	move.l	12(%a5),%d0		| text, data and bss
	add.l	20(%a5),%d0
	add.l	28(%a5),%d0
	add.l	#256,%d0
	lea	stackend,%sp
	move.l	%d0,-(%sp)
	move.l	%a5,-(%sp)
	clr.w	-(%sp)
	move.w	#0x4A,-(%sp)		| Mshrink
	trap	#1
	lea	12(%sp),%sp
	clr.l	-(%sp)
	move.w	#0x20,-(%sp)		| Super
	trap	#1
	addq.l	#6,%sp
	move.l	%d0,-(%sp)		| the old supervisor stack
	jsr	main
	move.l	%d0,%d7
	move.w	#0x20,-(%sp)
	trap	#1
	addq.l	#6,%sp
	move.w	%d7,-(%sp)
	move.w	#0x4C,-(%sp)		| Pterm
	trap	#1
	.text
| long tcall(const u16 *w, long n, long trap): n words as they lie on the stack of a call, the function's number first. trap: 1, 13 or 14
tcall:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	move.l	48(%sp),%a0
	move.l	52(%sp),%d0
	move.l	56(%sp),%d1
	move.l	%sp,%a5
	add.l	%d0,%d0
	add.l	%d0,%a0
	lsr.l	#1,%d0
	subq.w	#1,%d0
1:	move.w	-(%a0),-(%sp)
	dbra	%d0,1b
	cmp.w	#1,%d1
	bne.s	2f
	trap	#1
	bra.s	4f
2:	cmp.w	#13,%d1
	bne.s	3f
	trap	#13
	bra.s	4f
3:	trap	#14
4:	move.l	%a5,%sp
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts
| the vertical blank's call: may use what it likes in TOS, but not in every program
ptr_vbl: movem.l %d0-%d7/%a0-%a6,-(%sp)
	jsr	ms_vbl
	movem.l	(%sp)+,%d0-%d7/%a0-%a6
	rts
| the mouse's packets: a0 points to the head, dx, dy
ms_vec:	movem.l	%d0-%d2/%a0-%a2,-(%sp)
	move.l	%a0,-(%sp)
	jsr	ms_packet
	addq.l	#4,%sp
	movem.l	(%sp)+,%d0-%d2/%a0-%a2
	rts
| a disk's error goes back to the caller as it is, without a dialog of the system's
ms_crit: move.w	4(%sp),%d0
	ext.l	%d0
	rts
	.bss
	.even
	.space	8192
stackend: .space 16
