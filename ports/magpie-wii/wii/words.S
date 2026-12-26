/* The words of both dictionaries, in the program itself: made by tools/mkwords.py from words/, turned to this processor's order */
	.section .rodata.words,"a"
	.macro w name, file
	.balign 32
	.globl \name, \name\()_end
\name:	.incbin "\file"
\name\()_end:
	.endm
	w NWL23_GR, "build/words/NWL23.GR"
	w NWL23_LV, "build/words/NWL23.LV"
	w NWL23_WK, "build/words/NWL23.WK"
	w CSW24_GR, "build/words/CSW24.GR"
	w CSW24_LV, "build/words/CSW24.LV"
	w CSW24_WK, "build/words/CSW24.WK"
	.balign 32
