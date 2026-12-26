OUTPUT_FORMAT(elf32-powerpc)
ENTRY(entry)
SECTIONS { . = 0x81200000; .text : { *(.init) *(.text*) *(.rodata*) *(.data*) *(.sdata*) *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(32); } /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) *(.gnu*) *(.PPC*) } }
