OUTPUT_FORMAT("elf32-m68k")
OUTPUT_ARCH(m68k)
SECTIONS { .text 0x1000 : { *start.o(.text) *(.text*) *(.rodata*) . = ALIGN(4); *(.data*) . = ALIGN(4); } .bss (NOLOAD) : { *(.bss*) *(COMMON) . = ALIGN(4); _end = .; } /DISCARD/ : { *(.comment) *(.eh_frame) } }
