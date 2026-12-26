OUTPUT_FORMAT("elf32-m68k")
OUTPUT_ARCH(m68k)
ENTRY(_start)
MEMORY { rom (rx) : ORIGIN = 0, LENGTH = 4M  ram (rwx) : ORIGIN = 0xFF0000, LENGTH = 0xFC00 }
SECTIONS {
  .text 0 : { *boot.o(.text) *(.text*) *(.rodata*) . = ALIGN(2); } > rom
  _data_load = .;
  .data : AT(_data_load) { _data_start = .; *(.data*) . = ALIGN(2); _data_end = .; } > ram
  .lex 0x20000 : { *(.lex) } > rom
  .bss (NOLOAD) : { *(.bss*) *(COMMON) . = ALIGN(2); _end = .; } > ram
  /DISCARD/ : { *(.comment) *(.debug*) *(.eh_frame) }
}
