| What stands in front of a TOS program packed by pack.c: puts itself and the packed bytes behind the place that the program wants (text, data, bss), unpacks to where TOS has loaded it,
| adds the address to the pointers, clears the bss, writes the base page as TOS would have for the whole program, and starts it. Whatever knows the program's addresses finds them unchanged.
| The table at the end is filled in by pack.c
	.text
start:	lea	start(%pc),%a2		| the text's address
	movem.l	parm(%pc),%d1-%d3/%d5-%d7	| bytes to move, all of the program, text, data, bss, unpacked bytes
	move.l	%a2,%a3
	add.l	%d2,%a3			| behind it
	lea	tail(%pc),%a0
	move.l	%a3,%a1
1:	move.l	(%a0)+,(%a1)+		| from below to above, and it may lie over itself: never, the place is longer than the file (pack.c looks)
	subq.l	#4,%d1
	bgt.s	1b
	jmp	(%a3)
tail:	lea	packed(%pc),%a0
	move.l	%a2,%a1
	move.l	%a2,%a4
	add.l	%d7,%a4			| the end of what comes out
	move.b	#0x80,%d0		| bits, the highest first; a 1 behind them says that they are used up
	moveq	#0,%d4			| the distance before
next:	cmp.l	%a4,%a1
	bcc.s	fix
	add.b	%d0,%d0
	bne.s	1f
	move.b	(%a0)+,%d0
	addx.b	%d0,%d0
1:	bcs.s	2f
	move.b	(%a0)+,(%a1)+		| 0: a byte
	bra.s	next
2:	add.b	%d0,%d0
	bne.s	1f
	move.b	(%a0)+,%d0
	addx.b	%d0,%d0
1:	bcs.s	3f			| 11: from the same distance, length
	bsr.s	gamma			| 10: a new distance, length - 1
	subq.l	#1,%d1
	lsl.l	#8,%d1
	move.b	(%a0)+,%d1
	move.l	%d1,%d4
	addq.l	#1,%d4
	bsr.s	gamma
	addq.l	#1,%d1
	bra.s	4f
3:	bsr.s	gamma
4:	move.l	%a1,%a5
	sub.l	%d4,%a5
5:	move.b	(%a5)+,(%a1)+
	subq.l	#1,%d1
	bne.s	5b
	bra.s	next
| a number from 1: 1 and a bit more, until a 0
gamma:	moveq	#1,%d1
1:	add.b	%d0,%d0
	bne.s	2f
	move.b	(%a0)+,%d0
	addx.b	%d0,%d0
2:	bcc.s	4f
	add.b	%d0,%d0
	bne.s	3f
	move.b	(%a0)+,%d0
	addx.b	%d0,%d0
3:	addx.l	%d1,%d1
	bra.s	1b
4:	rts
fix:	move.l	%a2,%a0			| the pointers, as in a program file: the first one's offset, then steps, 1 for 254 on
	add.l	%d3,%a0
	add.l	%d5,%a0
	move.l	%a0,%a5			| the bss
	move.l	%a2,%d4
	move.l	(%a0)+,%d0
	beq.s	3f
	move.l	%a2,%a1
	add.l	%d0,%a1
	moveq	#0,%d0
1:	add.l	%d4,(%a1)
2:	move.b	(%a0)+,%d0
	beq.s	3f
	cmp.b	#1,%d0
	bne.s	4f
	lea	254(%a1),%a1
	bra.s	2b
4:	add.l	%d0,%a1
	bra.s	1b
3:	move.l	%a5,%a0
1:	clr.l	(%a0)+
	cmp.l	%a3,%a0
	bcs.s	1b
	move.l	4(%sp),%a0		| the base page: text, data, bss, their addresses and lengths
	move.l	%d3,12(%a0)
	move.l	%a2,%a1
	add.l	%d3,%a1
	move.l	%a1,16(%a0)
	move.l	%d5,20(%a0)
	move.l	%a5,24(%a0)
	move.l	%d6,28(%a0)
	jmp	(%a2)
	.balign	4
parm:	.space	24
packed:
