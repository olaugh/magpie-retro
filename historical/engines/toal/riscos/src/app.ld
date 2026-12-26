/* An application image at &8000: read-only, read-write, zero-initialised. */
ENTRY(_start)
SECTIONS
{
  . = 0x8000;
  .ro : { *(.init) *(.text .text.*) __code_end = .; *(.rodata .rodata.*) *(.glue_7*) . = ALIGN(4); }
  __ro_size = SIZEOF(.ro);
  .data : { *(.data .data.*) . = ALIGN(4); }
  __rw_size = SIZEOF(.data);
  .bss : { __zi_start = .; *(.bss .bss.*) *(COMMON) . = ALIGN(8); __zi_end = .; }
  __zi_size = __zi_end - __zi_start;
  /DISCARD/ : { *(.comment) *(.ARM.attributes) *(.note*) }
}
