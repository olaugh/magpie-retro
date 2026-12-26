/* The toolchain's first step: says what machine it is on. Prints to the screen and to HELLO.OUT. */
#include <stdio.h>
#include <dpmi.h>
#include <go32.h>
int main(void) { __dpmi_free_mem_info m; __dpmi_version_ret v; FILE *f = fopen("HELLO.OUT", "w"); int i;
  __dpmi_get_version(&v); __dpmi_get_free_memory_information(&m);
  for (i = 0; i < 2; i++) { FILE *o = i ? f : stdout; if (o) fprintf(o, "MAGPIE hello, 32 bit: cpu %d86, dpmi %d.%d, %lu KB free, int %d bits\n", v.cpu, v.major, v.minor, m.largest_available_free_block_in_bytes >> 10, (int)sizeof(int) * 8); }
  if (f) fclose(f); return 0; }
