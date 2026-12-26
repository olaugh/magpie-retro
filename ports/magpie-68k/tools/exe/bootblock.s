| the boot block of a disk that AmigaDOS starts from: finds dos.library in the ROM and returns its start. In: a6 exec
	.text
	lea	name(%pc),%a1
	jsr	-96(%a6)		| FindResident
	tst.l	%d0
	beq.s	1f
	move.l	%d0,%a0
	move.l	22(%a0),%a0		| rt_Init
	moveq	#0,%d0
	rts
1:	moveq	#-1,%d0
	rts
name:	.asciz	"dos.library"
	.even
