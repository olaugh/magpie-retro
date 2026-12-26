! Start code, system-call gate and signal trampoline for static SunOS 4 a.out
! programs.  Ours, after the SunOS 4 conventions as NetBSD's COMPAT_SUNOS
! documents them: number in %g1, "ta 0", carry set and errno in %o0 on error.
	.text
	.global	start, cerror, _sun_tramp, _sun_sigreturn
start:
	mov	0, %fp
	ld	[%sp + 64], %l0		! argc
	add	%sp, 68, %l1		! argv
	sll	%l0, 2, %l2
	add	%l2, 4, %l2
	add	%l1, %l2, %l2		! envp
	sethi	%hi(_environ), %l3
	st	%l2, [%l3 + %lo(_environ)]
	andn	%sp, 7, %sp
	sub	%sp, 96, %sp
	mov	%l0, %o0
	mov	%l1, %o1
	call	_main
	mov	%l2, %o2
	call	_exit
	nop
cerror:
	sethi	%hi(_errno), %g1
	st	%o0, [%g1 + %lo(_errno)]
	mov	-1, %o0
	retl
	mov	-1, %o1

! The kernel enters here with sig, code, scp, addr at %sp+64 (SunOS leaves the
! trampoline to the library).  _sun_dispatch calls the handler.
_sun_tramp:
	save	%sp, -248, %sp
	mov	%g1, %l0
	mov	%g2, %l2
	mov	%g3, %l3
	mov	%g4, %l4
	mov	%g5, %l5
	mov	%g6, %l6
	mov	%g7, %l7
	rd	%y, %l1
	st	%fsr, [%sp + 96]
	std	%f0, [%sp + 104]
	std	%f2, [%sp + 112]
	std	%f4, [%sp + 120]
	std	%f6, [%sp + 128]
	std	%f8, [%sp + 136]
	std	%f10, [%sp + 144]
	std	%f12, [%sp + 152]
	std	%f14, [%sp + 160]
	ld	[%fp + 64], %o0
	ld	[%fp + 68], %o1
	call	_sun_dispatch
	ld	[%fp + 72], %o2
	ld	[%sp + 96], %fsr
	ldd	[%sp + 104], %f0
	ldd	[%sp + 112], %f2
	ldd	[%sp + 120], %f4
	ldd	[%sp + 128], %f6
	ldd	[%sp + 136], %f8
	ldd	[%sp + 144], %f10
	ldd	[%sp + 152], %f12
	ldd	[%sp + 160], %f14
	wr	%l1, 0, %y
	mov	%l0, %g1
	mov	%l2, %g2
	mov	%l3, %g3
	mov	%l4, %g4
	mov	%l5, %g5
	mov	%l6, %g6
	mov	%l7, %g7
	restore	%g0, 139, %g1		! sigreturn
	ld	[%sp + 72], %o0
	ta	0
	unimp	0
	.data
	.global	_environ, _errno
	.align	4
_environ: .word	0
_errno:	.word	0
