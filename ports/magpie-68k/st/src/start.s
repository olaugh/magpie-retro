| AUTO\START.PRG: starts \MAGPIE.PRG, so that the disk needs the program only once
	.text
	move.l	4(%sp),%a5
	lea	stack(%pc),%sp
	lea	end(%pc),%a0		| what is kept: from the base page to the end of this. No relocation: an address in its place would keep all below it too
	sub.l	%a5,%a0
	move.l	%a0,-(%sp)
	move.l	%a5,-(%sp)
	clr.w	-(%sp)
	move.w	#0x4A,-(%sp)		| Mshrink
	trap	#1
	lea	12(%sp),%sp
	clr.l	-(%sp)			| the environment
	pea	none(%pc)
	pea	name(%pc)
	clr.w	-(%sp)			| load and go
	move.w	#0x4B,-(%sp)		| Pexec
	trap	#1
	lea	16(%sp),%sp
	clr.w	-(%sp)			| Pterm0
	trap	#1
none:	.word	0
name:	.asciz	"\\MAGPIE.PRG"
	.even
	.space	1024
stack:	.space	16
end:
