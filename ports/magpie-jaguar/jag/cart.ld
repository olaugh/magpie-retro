OUTPUT_FORMAT("elf32-m68k")
OUTPUT_ARCH(m68k)
ENTRY(_start)
MEMORY { cart (rx) : ORIGIN = 0x802000, LENGTH = 0x3E000  ram (rwx) : ORIGIN = 0x4000, LENGTH = 0x6C000 }
SECTIONS {
  .boot : { *(.boot) . = ALIGN(8); _load = .; } > cart
  .text : AT(_load) { _text = .; *(.text*) *(.rodata*) . = ALIGN(4); *(.data*) . = ALIGN(4); _data_end = .; } > ram
  .bss (NOLOAD) : { _bss = .; *(.bss*) *(COMMON) . = ALIGN(8); _bss_end = .; } > ram
  /DISCARD/ : { *(.comment) *(.eh_frame) *(.note*) }
}
