| a loop of ordinary instructions: reads and writes of memory, 60 clocks a round where nothing holds the processor up
	.globl	spinner
	.text
spinner: move.l	4(%sp),%d0
	lea	cell,%a0
	subq.w	#1,%d0
1:	move.w	(%a0),%d1		| 8
	add.w	%d1,%d1			| 4
	move.w	%d1,2(%a0)		| 12
	lsr.w	#2,%d1			| 10
	add.w	#7,%d1			| 8
	eor.w	%d1,%d1			| 4
	nop				| 4
	dbra	%d0,1b			| 10
	rts
	.bss
	.even
cell:	.space 4
