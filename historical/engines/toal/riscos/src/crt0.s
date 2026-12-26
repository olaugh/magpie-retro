@ Start-up code and SWI veneers for a RISC OS / Arthur application.
@ The image is an AIF file (type &FF8), loaded and entered at &8000 in 26-bit user mode.
@ Only SWIs that are documented for both Arthur and RISC OS 2 are used. All are called in the X form.

	.set	XOS_WriteC,   0x20000
	.set	XOS_NewLine,  0x20003
	.set	XOS_Byte,     0x20006
	.set	XOS_GBPB,     0x2000C
	.set	XOS_Find,     0x2000D
	.set	XOS_ReadLine, 0x2000E
	.set	XOS_GetEnv,   0x20010
	.set	OS_Exit,      0x11
	.set	STACK,        8192

	.section .init, "ax"
	.global	_start
_start:
	mov	r0, r0			@ &00 no decompression
	mov	r0, r0			@ &04 no relocation
	bl	zeroinit		@ &08
	bl	entry			@ &0C
	swi	OS_Exit			@ &10
	.word	__ro_size		@ &14 read-only size, header included
	.word	__rw_size		@ &18
	.word	0			@ &1C no debug tables
	.word	__zi_size		@ &20
	.word	0			@ &24
	.word	_start			@ &28 image base
	.word	STACK			@ &2C workspace asked for
	.word	26			@ &30 address mode
	.word	0, 0, 0			@ &34-&3C
zeroinit:				@ &40
	ldr	r0, =__zi_start
	ldr	r1, =__zi_end
	mov	r2, #0
1:	cmp	r0, r1
	strcc	r2, [r0], #4
	bcc	1b
	mov	pc, lr
	.pool
	.org	0x80
entry:
	swi	XOS_GetEnv		@ r1 = end of the memory we may use
	ldr	r3, =__mem_limit
	sub	r2, r1, #STACK
	str	r2, [r3]		@ the heap may grow up to here
	mov	sp, r1
	add	sl, r2, #512		@ stack limit, as the procedure call standard wants it
	mov	fp, #0
	mov	r0, #0
	mov	r1, #0
	bl	main
	bl	exit
	.pool

	.text
@ void os_writec(int c)
	.global	os_writec
os_writec:
	stmfd	sp!, {lr}
	swi	XOS_WriteC
	ldmfd	sp!, {pc}

@ void os_newline(void)
	.global	os_newline
os_newline:
	stmfd	sp!, {lr}
	swi	XOS_NewLine
	ldmfd	sp!, {pc}

@ int os_find(int op, const char *name_or_handle)   returns handle, 0 not found, -1 error
	.global	os_find
os_find:
	stmfd	sp!, {lr}
	swi	XOS_Find
	mvnvs	r0, #0
	ldmfd	sp!, {pc}

@ int os_gbpb(int op, int handle, void *buf, int n)   returns bytes NOT transferred, -1 error
	.global	os_gbpb
os_gbpb:
	stmfd	sp!, {r4, lr}
	swi	XOS_GBPB
	mov	r0, r3
	mvnvs	r0, #0
	ldmfd	sp!, {r4, pc}

@ int os_readline(char *buf, int max)   returns length, -1 for Escape or an error
	.global	os_readline
os_readline:
	stmfd	sp!, {r4, lr}
	mov	r2, #32
	mov	r3, #255
	mov	r4, #0
	swi	XOS_ReadLine
	mov	r0, r1
	mvncs	r0, #0
	mvnvs	r0, #0
	ldmfd	sp!, {r4, pc}

@ void os_byte(int a, int x, int y)
	.global	os_byte
os_byte:
	stmfd	sp!, {lr}
	swi	XOS_Byte
	ldmfd	sp!, {pc}

@ void os_exit(void)
	.global	os_exit
os_exit:
	mov	r0, #0
	swi	OS_Exit

@ The compiler's stack limit check comes here. The stack does not grow in this small runtime.
	.global	__rt_stkovf_split_small, __rt_stkovf_split_big
__rt_stkovf_split_small:
__rt_stkovf_split_big:
	ldr	sp, =__mem_limit
	ldr	sp, [sp]
	add	sp, sp, #STACK
	sub	sl, sp, #STACK
	b	rt_stack_overflow
	.pool
