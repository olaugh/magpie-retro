| Start of the program, from the CLI or from the Workbench: its own stack, and back the way it came. From tools/mach/amiga0.s; new: the arguments, the interrupt server.
	.section .start,"ax"
	.globl _start,lib,am_exec,am_dos,am_vbl,wbmsg,am_args
_start:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	move.l	%a0,am_args
	move.l	%d0,am_args+4
	move.l	%sp,oldsp
	move.l	4.w,%a6
	move.l	%a6,am_exec
	sub.l	%a1,%a1
	jsr	-294(%a6)		| FindTask(0)
	move.l	%d0,%a4
	clr.l	wbmsg
	tst.l	172(%a4)		| pr_CLI
	bne.s	1f
	lea	92(%a4),%a0		| from the Workbench: its message waits at pr_MsgPort
	jsr	-384(%a6)		| WaitPort
	lea	92(%a4),%a0
	jsr	-372(%a6)		| GetMsg
	move.l	%d0,wbmsg
1:	lea	dosname,%a1
	moveq	#0,%d0
	jsr	-552(%a6)		| OpenLibrary
	move.l	%d0,am_dos
	move.l	58(%a4),oldlow		| tc_SPLower, tc_SPUpper
	move.l	62(%a4),oldup
	move.l	%a4,task
	lea	stackend,%a1
	jsr	-132(%a6)		| Forbid: the two bounds and the pointer change together
	lea	stack,%a0
	move.l	%a0,58(%a4)
	lea	stackend,%a1
	move.l	%a1,62(%a4)
	move.l	%a1,%sp
	jsr	-138(%a6)		| Permit
	jsr	main
	move.l	%d0,%d7
	move.l	task,%a4
	move.l	4.w,%a6
	jsr	-132(%a6)
	move.l	oldsp,%sp
	move.l	oldlow,58(%a4)
	move.l	oldup,62(%a4)
	jsr	-138(%a6)
	move.l	am_dos,%a1
	jsr	-414(%a6)		| CloseLibrary
	move.l	wbmsg,%d2
	beq.s	2f
	jsr	-132(%a6)		| Forbid: the Workbench must not unload this before it has ended
	move.l	%d2,%a1
	jsr	-378(%a6)		| ReplyMsg
2:	move.l	%d7,%d0
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts
	.text
| long lib(void *base, long offset, long *r): r is d0 d1 d2 d3 a0 a1 a2 a3
lib:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	move.l	48(%sp),%a6
	move.l	52(%sp),%d7
	move.l	56(%sp),%a5
	lea	(%a6,%d7.l),%a4
	movem.l	(%a5),%d0-%d3/%a0-%a3
	jsr	(%a4)
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts
| the vertical blank server: a1 is the counter's address. d0 = 0 (Z set): the chain goes on
am_vbl:	addq.l	#1,(%a1)
	moveq	#0,%d0
	rts
dosname: .asciz	"dos.library"
	.even
	.comm	am_exec,4
	.comm	am_dos,4
	.comm	am_args,8
	.comm	oldsp,4
	.comm	oldlow,4
	.comm	oldup,4
	.comm	task,4
	.comm	wbmsg,4
	.bss
	.align	4
stack:	.space	8192
stackend: .space 16
