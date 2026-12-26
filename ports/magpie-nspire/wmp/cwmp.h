/* Reads the compact word map mkcwmp.cpp makes. C89, 32-bit only but for the high half of a product (umull). */
#ifndef CWMP_H
#define CWMP_H
#ifndef CW_COUNT
#define CW_COUNT(what, n)
#endif
typedef struct { const u8 *base; const u32 *R; const u32 (*dir)[5]; } Cwmp;
static Cwmp cw;
#define CW_LINE(h, n) ((u32)(((unsigned long long)(h) * (n)) >> 32))
static int cw_open(const void *file) { const u8 *p = (const u8 *)file; if (p[0] != 'C' || p[1] != 'W' || p[2] != 'M' || p[3] != '1') return 0; cw.base = p; cw.R = (const u32 *)(p + 4); cw.dir = (const u32 (*)[5])(p + 112); return 1; }
/* the words of length l whose letters may be those of key h: up to max pointers to words, a byte a letter. They can be other words, by accident (1 in
   some thousand): the caller checks the letters of what it wants to use */
static __attribute__((noinline)) int cw_words(u32 l, u32 h, const u8 **w, int max) { const u32 *d = cw.dir[l]; const u32 *p = (const u32 *)(cw.base + d[0]) + 8 * CW_LINE(h, d[1]); u32 f = h & 0xFFFF, x, head; int n = 0, i; if (!f) f = 1; f |= f << 16;
  for (;;) { head = p[0]; CW_COUNT(0, 1);
    /* two slots at a time: a half that is zero after the xor */
    for (i = 1; i < 8; i++) { x = p[i] ^ f; if ((x - 0x10001u) & ~x & 0x80008000u) { u32 at = (head & 0x7FFFFFFF) + 2 * (i - 1); if (!(x & 0xFFFF) && n < max) w[n++] = cw.base + d[2] + at * l; if (!(x >> 16) && n < max) w[n++] = cw.base + d[2] + (at + 1) * l; } }
    if (!(head >> 31)) return n; p += 8; } }
/* the letters (bit 1 = A) that may make a word of length l with the l - 1 of key h */
static __attribute__((noinline)) u32 cw_blank(u32 l, u32 h) { const u32 *d = cw.dir[l]; const u32 *p = (const u32 *)(cw.base + d[3]) + 8 * CW_LINE(h, d[4]); u32 lo = h << 26, hi = h >> 6 & 15, head, m = 0, x; int i;
  for (;;) { head = p[0]; CW_COUNT(1, 1); for (i = 1; i < 8; i++) { x = p[i] ^ lo; if (!(x >> 26) && (head >> (4 * i - 4) & 15) == hi) m |= x; } if (!(head >> 31)) return m << 1; p += 8; } }
#endif
