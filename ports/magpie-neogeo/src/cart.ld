OUTPUT_FORMAT("elf32-m68k")
OUTPUT_ARCH(m68k)
MEMORY { rom (rx) : ORIGIN = 0, LENGTH = 1M  ram (rw) : ORIGIN = 0x100000, LENGTH = 0xF300 }
SECTIONS {
  .text 0 : { *start.o(.text) *(.text*) *(.rodata*) . = ALIGN(4); _code_end = .; *(.tables*) . = ALIGN(4); _data_load = .; } > rom
  .data : AT(_data_load) { _data = .; *(.data*) *(.sdata*) . = ALIGN(4); _data_end = .; } > ram
  .keep (NOLOAD) : { *(.bss.keep) . = ALIGN(4); } > ram
  .bss (NOLOAD) : { _bss = .; *(.bss*) *(COMMON) . = ALIGN(4); _bss_end = .; } > ram
  /DISCARD/ : { *(.comment) *(.eh_frame) *(.note*) }
}
