/* Loads the word map and makes its filters. See wmp.h */
#include <string.h>
#include "wmp.h"
WLen wl[16]; u8 wmp_on; u32 R27[27]; u32 wmp_used;
#define UP(x) (((x) + 31) & ~(u32)31)
/* the file, 84 tables to align, and the filters: at least 12 bits for a set of letters, so 24 at most, for some two million of them */
u32 wmp_need(u32 size) { return size + 84 * 36 + size / 32; }
static u32 sums[14][256];
static void tables(void) { u32 x = 0x9E3779B9u; int i, j; R27[0] = 0; for (i = 1; i < 27; i++) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; R27[i] = x | 1; }
  for (i = 0; i < 14; i++) for (j = 0; j < 256; j++) sums[i][j] = (j & 15) * R27[2 * i < 27 ? 2 * i : 0] + (j >> 4) * (2 * i + 1 < 27 ? R27[2 * i + 1] : 0); }
static u32 sum_of(const Bits *k) { const u8 *b = (const u8 *)k; u32 h = 0; int i; for (i = 0; i < 14; i++) h += sums[i][b[i]]; return h; }
const char *wmp_load(u8 *mem, u32 room, int (*get)(void *to, u32 n), void (*progress)(u32 done)) { u8 h[6]; u32 at = 0, n, ne[2], i, z; int len, k; WLen *w; const char *shorter = "the word map ends early", *big = "no room for the word map"; wmp_on = 0; tables();
  if (!get(h, 6)) return shorter; if (h[0] != 3 || h[1] != 15) return "wrong kind of word map";
#define GET(p, z) { u32 left_ = (z); u8 *p_ = (u8 *)(p); while (left_) { u32 g_ = left_ > 0x40000 ? 0x40000 : left_; if (!get(p_, g_)) return shorter; p_ += g_; left_ -= g_; if (progress) progress((u32)(p_ - mem)); } }
#define ROOM(z) if ((z) > room || at > room - (z)) return big;
  for (len = 2; len < 16; len++) { w = &wl[len]; for (k = 0; k < 3; k++) { WTab *t = &w->t[k]; GET(&n, 4) if (n & (n - 1) || n > 0x1000000) return "word map is damaged"; t->mask = n - 1; if (!n) t->mask = 0; ROOM(n * 4 + 4) t->st = (u32 *)(mem + at); GET(mem + at, n * 4 + 4) at += n * 4 + 4; if (!n) { t->st = 0; }
      at = UP(at); GET(&n, 4) if (n > 0x1000000) return "word map is damaged"; ROOM(n * 32) t->e = (WEnt *)(mem + at); GET(mem + at, n * 32) at += n * 32; if (k < 2) ne[k] = n;
      if (!k) { GET(&n, 4) if (n > 0x1000000) return "word map is damaged"; ROOM(n * len) w->words = mem + at; GET(mem + at, n * len) at = UP(at + n * len); if (at & 3) at = UP(at); } }
    for (k = 0; k < 2; k++) { u32 *f; const WEnt *e = w->t[k].e; for (w->fs[k] = 28, z = 16; z * 32 < ne[k] * (k ? 8 : 12); z <<= 1) w->fs[k]--; at = UP(at); ROOM(z * 4) f = w->f[k] = (u32 *)(mem + at); at += z * 4; memset(f, 0, z * 4);
      for (i = 0; i < ne[k]; i++) { u32 s = sum_of(&e[i].k); f[s >> w->fs[k]] |= (u32)1 << (s & 31) | (u32)1 << (s >> 5 & 31); } } at = UP(at); }
  wmp_used = at; wmp_on = 1; return 0; }
