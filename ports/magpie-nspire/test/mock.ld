ENTRY(_start)
SECTIONS { . = 0x10000; .text : { *(.start) *(.text*) *(.rodata*) *(.data*) } .bss : ALIGN(16384) { *(.bss*) } /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) } }
