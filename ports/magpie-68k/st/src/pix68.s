| The inner loops for the 68000. FillJob and GlyJob: pix.h. An ink's rows are 8 bytes apart, and after the fourth comes the first
	.text
	.globl	k_mask,k_maskl,k_mask2,k_mask4,k_run1,k_run2,k_set,k_clr,k_p1,k_i2,k_p2,k_i4
	.macro	begin			| d1 line, d7 rows - 1, a3 the pattern, d5 its row, d0 the mask
	move.l	4(%sp),%a0
	movem.l	%d2-%d7/%a2-%a4,-(%sp)
	movem.l	(%a0),%a1-%a3
	move.l	%a2,%d1
	movem.w	12(%a0),%d5/%d7
	move.l	20(%a0),%d0
	subq.w	#1,%d7
	.endm
	.macro	finish
	movem.l	(%sp)+,%d2-%d7/%a2-%a4
	rts
	.endm
	.macro	nextrow
	addq.w	#8,%d5
	and.w	#31,%d5
	.endm
k_mask:	begin
	move.w	%d0,%d2
	not.w	%d0
1:	move.w	(%a3,%d5.w),%d3
	and.w	%d2,%d3
	and.w	%d0,(%a1)
	or.w	%d3,(%a1)
	add.l	%d1,%a1
	nextrow
	dbra	%d7,1b
	finish
k_maskl: begin
	move.l	%d0,%d2
	not.l	%d0
1:	move.w	(%a3,%d5.w),%d3
	move.w	%d3,%d4
	swap	%d3
	move.w	%d4,%d3
	and.l	%d2,%d3
	and.l	%d0,(%a1)
	or.l	%d3,(%a1)
	add.l	%d1,%a1
	nextrow
	dbra	%d7,1b
	finish
k_mask2: begin
	move.l	%d0,%d2
	not.l	%d0
1:	move.l	(%a3,%d5.w),%d3
	and.l	%d2,%d3
	and.l	%d0,(%a1)
	or.l	%d3,(%a1)
	add.l	%d1,%a1
	nextrow
	dbra	%d7,1b
	finish
k_mask4: begin
	move.l	%d0,%d2
	not.l	%d0
1:	movem.l	(%a3,%d5.w),%d3/%d4
	and.l	%d2,%d3
	and.l	%d2,%d4
	and.l	%d0,(%a1)
	or.l	%d3,(%a1)+
	and.l	%d0,(%a1)
	or.l	%d4,(%a1)
	subq.l	#4,%a1
	add.l	%d1,%a1
	nextrow
	dbra	%d7,1b
	finish
| both k_run loops: at most 640 pixels a row
| whole words of one plane: longs, by a jump into a row of moves, and a word if n is odd
k_run1:	begin
	moveq	#0,%d2
	move.w	16(%a0),%d2		| n
	sub.l	%d2,%d1
	sub.l	%d2,%d1			| from the end of a row to the next
	lea	r1end(%pc),%a2
	move.w	%d2,%d3
	and.w	#0xFFFE,%d3		| 2 bytes of code for each long
	sub.w	%d3,%a2
	btst	#0,%d2
	sne	%d6
1:	move.w	(%a3,%d5.w),%d0
	move.w	%d0,%d4
	swap	%d0
	move.w	%d4,%d0
	nextrow
	jmp	(%a2)
	.rept	20
	move.l	%d0,(%a1)+
	.endr
r1end:	tst.b	%d6
	beq.s	2f
	move.w	%d0,(%a1)+
2:	add.l	%d1,%a1
	dbra	%d7,1b
	finish
| n longs, two kinds in turn: with 4 planes n is even; with 2 both kinds are the same (theme.c sees to that)
k_run2:	begin
	moveq	#0,%d2
	move.w	16(%a0),%d2
	move.l	%d2,%d3
	lsl.l	#2,%d3
	sub.l	%d3,%d1
	lea	r2end(%pc),%a2
	add.w	%d2,%d2
	sub.w	%d2,%a2
1:	movem.l	(%a3,%d5.w),%d0/%d4
	nextrow
	jmp	(%a2)
	.rept	40
	move.l	%d0,(%a1)+
	move.l	%d4,(%a1)+
	.endr
r2end:	add.l	%d1,%a1
	dbra	%d7,1b
	finish

| ---- letters. d0 the row's bits in their place: a word (narrow) or a long over two words (wide); d1 the shift, a0 the bits, a1 the picture ----
	.macro	fetch v
	.ifc	\v,BN
	moveq	#0,%d0
	move.b	(%a0)+,%d0
	beq.s	9f
	rol.w	%d1,%d0
	.endif
	.ifc	\v,BW
	moveq	#0,%d0
	move.b	(%a0)+,%d0
	beq.s	9f
	swap	%d0
	lsr.l	%d1,%d0
	.endif
	.ifc	\v,WN
	move.w	(%a0),%d0
	add.l	%a2,%a0			| leaves the flags alone
	beq.s	9f
	lsr.w	%d1,%d0
	.endif
	.ifc	\v,WR
	move.w	(%a0),%d0
	add.l	%a2,%a0
	beq.s	9f
	swap	%d0
	clr.w	%d0
	lsr.l	%d1,%d0
	.endif
	.ifc	\v,WL
	moveq	#0,%d0
	move.w	(%a0),%d0
	add.l	%a2,%a0
	beq.s	9f
	lsl.l	%d1,%d0
	.endif
	.endm
| one plane, or planes that adjoin: set, clear, or take a pattern
	.macro	op_set n
	or.\n	%d0,(%a1)
	.endm
	.macro	op_clr n
	not.\n	%d0
	and.\n	%d0,(%a1)
	.endm
	.macro	op_p1 n
	move.w	(%a3,%d6.w),%d5
	.ifc	\n,l
	move.w	%d5,%d4
	swap	%d5
	move.w	%d4,%d5
	.endif
	move.\n	(%a1),%d4
	eor.\n	%d5,%d4
	and.\n	%d0,%d4
	eor.\n	%d4,(%a1)
	.endm
	.macro	long2 o			| two planes at offset o: mask d0, color d5
	move.l	\o(%a1),%d4
	eor.l	%d5,%d4
	and.l	%d0,%d4
	eor.l	%d4,\o(%a1)
	.endm
	.macro	long4 o
	move.l	\o(%a1),%d4
	eor.l	%d5,%d4
	and.l	%d0,%d4
	eor.l	%d4,\o(%a1)
	move.l	4+\o(%a1),%d4
	eor.l	%d6,%d4
	and.l	%d0,%d4
	eor.l	%d4,4+\o(%a1)
	.endm
	.macro	twice			| d0.w in both halves
	move.w	%d0,%d4
	swap	%d0
	move.w	%d4,%d0
	.endm
	.macro	halves			| d0 = m0:m1 to d0 = m0:m0, d3 = m1:m1
	move.l	%d0,%d3
	swap	%d3
	move.w	%d3,%d4
	move.w	%d0,%d3
	move.w	%d4,%d0
	.endm
	.macro	op_i2 n
	.ifc	\n,w
	twice
	long2	0
	.else
	halves
	long2	0
	move.l	%d3,%d0
	long2	4
	.endif
	.endm
	.macro	op_p2 n
	move.l	(%a3,%d6.w),%d5
	op_i2	\n
	.endm
	.macro	op_i4 n
	.ifc	\n,w
	twice
	long4	0
	.else
	halves
	long4	0
	move.l	%d3,%d0
	long4	8
	.endif
	.endm
	.macro	step op			| the pattern's row, for those that have one
	.ifc	\op,p1
	addq.w	#8,%d6
	and.w	#31,%d6
	.endif
	.ifc	\op,p2
	addq.w	#8,%d6
	and.w	#31,%d6
	.endif
	.endm
	.macro	load op
	.ifc	\op,i2
	move.l	(%a3),%d5
	.endif
	.ifc	\op,i4
	movem.l	(%a3),%d5-%d6
	.endif
	.endm
	.macro	kernel op,v,n
	.even
\op\()_\v: move.l	4(%sp),%d0
	movem.l	%d2-%d7/%a2-%a4,-(%sp)
	move.l	%d0,%a4
	movem.l	(%a4),%a0-%a3
	move.l	%a3,%d2
	move.l	16(%a4),%a3
	movem.w	20(%a4),%d1/%d6/%d7	| the registers' order, not the text's: d1 the pattern's row, d6 the shift
	exg	%d1,%d6
	load	\op
	subq.w	#1,%d7
1:	fetch	\v
	op_\op	\n
9:	add.l	%d2,%a1
	step	\op
	dbra	%d7,1b
	movem.l	(%sp)+,%d2-%d7/%a2-%a4
	rts
	.endm
	.irp	op,set,clr,p1,i2,p2,i4
	kernel	\op,BN,w
	kernel	\op,BW,l
	kernel	\op,WN,w
	kernel	\op,WR,l
	kernel	\op,WL,l
	.endr
	.section .rodata
	.even
	.irp	op,set,clr,p1,i2,p2,i4
k_\op:	.long	\op\()_BN,\op\()_BW,\op\()_WN,\op\()_WR,\op\()_WL
	.endr
