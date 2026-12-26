! setjmp and longjmp as _setjmp and _longjmp (the signal mask is not kept). Ours.
	.text
	.global _setjmp, _longjmp
_setjmp:
	b __setjmp
	nop
_longjmp:
	b __longjmp
	nop
	.global _longjmperror
_longjmperror:
	retl
	nop
