/* runs every block with many sets of registers and prints a checksum of what each leaves: the same program for this machine and for qemu, whose outputs must be the same */
extern const unsigned nblocks; extern const unsigned blocks[]; extern int onqemu; void one(unsigned block, unsigned *state);
#ifndef RUNS
#define RUNS 24
#endif
static void ch(int c) { if (onqemu) *(volatile unsigned *)0x101F1000 = c; else { register int a __asm__("r0") = c; __asm__ volatile("svc #1" : "+r"(a) : : "r1", "memory"); } }
static void hex(unsigned x) { int i; for (i = 28; i >= 0; i -= 4) ch("0123456789abcdef"[x >> i & 15]); }
static unsigned rs = 1; static unsigned rn(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static unsigned buf[128] __attribute__((aligned(8)));
int main(void) { unsigned i, j, k, h, s[15]; static const unsigned odd[] = {0, 1, 2, 31, 32, 33, 0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFFFFFF, 0xFFFF, 0x8000, 0x7FFF, 0x80008000, 0xFFFF0000, 255, 256, 0x7FFF7FFF};
  for (i = 0; i < nblocks; i++) { h = 0; for (j = 0; j < RUNS; j++) { rs = (i * 64 + j) * 2654435761u + 1; for (k = 0; k < 13; k++) { unsigned x = rn(); s[k] = x % 5 == 0 ? odd[(x >> 8) % (sizeof odd / 4)] : x % 5 == 1 ? x >> 8 & 63 : rn(); } s[13] = (unsigned)(buf + 64); s[14] = rn() & 0xF8000000; for (k = 0; k < 128; k++) buf[k] = rn();
      one(blocks[i], s); s[13] -= (unsigned)buf; for (k = 0; k < 15; k++) h = (h ^ s[k]) * 16777619u, h ^= h >> 15; for (k = 0; k < 128; k++) if (k < 61 || k >= 64 || 1) h = (h ^ buf[k]) * 16777619u, h ^= h >> 15; } hex(h); ch('\n'); }
  return 0; }
