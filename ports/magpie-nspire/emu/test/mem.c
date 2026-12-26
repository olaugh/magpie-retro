/* the caches and the RAM's time, against what the defaults (16 KB, 8 KB, 4 ways, 40 + 4 a word, 20 a write) must give */
#include "nspsys.h"
static int bad; static void num(unsigned x) { char b[12]; int i = 11; b[11] = 0; do b[--i] = '0' + x % 10; while (x /= 10); sys_puts(b + i); }
static void is(const char *what, unsigned got, unsigned lo, unsigned hi) { sys_puts(got < lo || got > hi ? "WRONG " : "      "); if (got < lo || got > hi) bad++; num(got); sys_puts(" cycles each, expected "); num(lo); sys_puts(" to "); num(hi); sys_puts(": "); sys_puts(what); sys_puts("\n"); }
static unsigned walk(volatile unsigned *p, unsigned step, unsigned n, unsigned rounds, int store) { unsigned t = (unsigned)sys_cycles(), r, i; for (r = 0; r < rounds; r++) for (i = 0; i < n; i++) if (store) p[i * step] = i; else p[i * step]; return ((unsigned)sys_cycles() - t + n * rounds / 2) / (n * rounds); }
int main(void) { volatile unsigned *p = (unsigned *)(((unsigned)sys_heap + 8191) & ~8191u); unsigned one, two, i; __asm__(".rept 0\n.endr");
  is("a word of every line, far more than the cache: 40 + 7 x 4", walk(p, 8, 8192, 1, 0), 68, 69);
  is("every word in turn, the same", walk(p + 0x40000, 1, 65536, 1, 0), 10, 14);
  walk(p, 8, 128, 1, 0); is("4 KB over and over", walk(p, 8, 128, 10, 0), 5, 14);
  walk(p, 8, 256, 1, 0); is("8 KB over and over", walk(p, 8, 256, 10, 0), 5, 15);
  is("9 KB over and over: one line too many in half of the sets", walk(p, 8, 288, 20, 0), 25, 50);
  walk(p, 512, 4, 1, 0); is("4 lines of one set", walk(p, 512, 4, 50, 0), 1, 16);
  is("5 lines of one set", walk(p, 512, 5, 50, 0), 67, 70);
  is("stores that miss: the write buffer's 20", walk(p + 0x80000, 8, 8192, 1, 1), 20, 21);
  walk(p, 8, 256, 1, 0); is("stores that hit", walk(p, 8, 256, 1, 1), 5, 15);
  is("reads that put dirty lines out: 68 + 20 + 28", walk(p + 0x20000, 8, 256, 1, 0), 112, 117);
  { extern unsigned code16k(void), code32k(void); unsigned t; code16k(); t = (unsigned)sys_cycles(); code16k(); is("12 KB of code the second time, 8 instructions a line", ((unsigned)sys_cycles() - t) / 384, 8, 8); t = (unsigned)sys_cycles(); code32k(); is("32 KB of code, a line: 40 + 7 x 3 + 8", ((unsigned)sys_cycles() - t) / 1024, 69, 69); }
  num(bad); sys_puts(" wrong\n"); return bad; }
__asm__(".text\n.balign 32\n.globl code16k\ncode16k: .rept 3071\nmov r0, r0\n.endr\nbx lr\n.balign 32\n.globl code32k\ncode32k: .rept 8191\nmov r0, r0\n.endr\nbx lr\n");
