/* Takes in the tables a port has read, or reads the words itself (magpie68.h) */
#include "magpie68.h"
extern u8 *d68, form68; extern u16 *k68; extern u32 wrap68, root68, pres68; extern void *pre68;
#define NEW(o) (((o) & 31) | ((o) & 0x60) << 1 | ((o) & 0x80) >> 2)      /* an arc's byte in memory from that in the file: words68.h */
#ifdef HOST       /* the tests of m68_load's arithmetic: addresses count from host4 */
#include <string.h>
extern u8 *host4;
#define AT(p) ((u32)((u8 *)(p) - host4))
u8 m68_020(void) { return 0; }
static void spread4(const u8 *e, u32 *to, u32 n) { u8 *d = (u8 *)to; while (n--) { d -= 4; *d = *--e; } }
static void join4(const u16 *k, u32 *to, u32 n, const u32 *tab, u32 lim, u32 more) { const u8 *p = (const u8 *)k; u8 *d = (u8 *)to, o; u32 a, c; for (; n--; p += 2, d += 4) { o = *d; a = tab[o]; c = p[0] << 8 | p[1]; if (!c) { d[0] = NEW(o) | 0x20; d[1] = d[2] = d[3] = 0; continue; } a += 4 * c; if (a >= lim) a += more; d[0] = NEW(o) & ~0x20; d[1] = a >> 16; d[2] = a >> 8; d[3] = a; } }
#else
#define AT(p) (u32)(p)
s16 *leaves; u8 *wknow, leaf5;
extern void spread4(const u8 *end, u32 *toend, u32 n), join4(const u16 *k, u32 *to, u32 n, const u32 *tab, u32 lim, u32 more), flip3(u8 *p, u32 n, const u8 *tab);
u32 m68_split(const void *head) { u32 n = *(const u32 *)head; return M68_SPLIT(n); }
#define DONE 0x80000000UL       /* in the file's first long, once its bytes are turned to what the search reads */
u8 m68_open(const Tables68 *t) { u32 r = t->roomsize ? t->roomsize : M68_ROOM; if (!t->room || r < M68_ROOM_MIN || (((u32)t->leaves | (u32)t->room) & 1)) return 0;
  if (t->leavesize == 402750UL) { leaf5 = 1; leaves = (s16 *)t->leaves; } else if (t->leavesize == 62948UL) { leaf5 = 0; leaves = (s16 *)t->leaves + 10; } else return 0;
  if (t->form != 4) { u32 *h = (u32 *)t->words, n; if (!h || (((u32)h | (u32)t->children) & 1)) return 0; n = *h & ~DONE; if (n < 2 || n > 0x60000UL) return 0;
    if (!(*h & DONE)) { u8 *b = t->room; u16 i; for (i = 0; i < 256; i++) b[i] = NEW(i); flip3((u8 *)(h + 1), n, b); *h |= DONE; }
    form68 = 3; d68 = (u8 *)(h + 1); k68 = t->children ? (u16 *)t->children : (u16 *)((u8 *)h + M68_SPLIT(n)); wrap68 = (n + 65535UL) & 0xFFFF0000UL; root68 = (u32)d68 + 1; }
  wknow = (u8 *)t->know; pre68 = t->room; r /= 20; pres68 = r > 65000UL ? 65000UL : r; return 1; }
#endif
/* Every way to lay the parts in the two blocks: the words whole or cut, then the leaves, the rated players' table, and the work space last. p gets the one that leaves most for the work space, if that is
   at least least; of equals the first, which has more in block a. Sizes in steps of 8, as exec has them */
#define UP(x) (((x) + 7) & ~7UL)
static u8 lay(Plan68 *p, u32 n, u32 a, u32 b, u8 form, u32 leaves, u32 know, u32 keep, u32 least) { u8 i, ok = 0; u32 z = UP(form == 4 ? M68_FAST(n) : M68_SMALL(n));
  for (i = 0; i < 32; i++) { u8 cut = i >> 4, w = i >> 3 & 1, l = i >> 2 & 1, k = i >> 1 & 1, r = i & 1; u32 x[2], z0 = z, z1 = 0; x[0] = a & ~7UL; x[1] = b & ~7UL;
    if (cut) { if (form == 4) { z0 = x[w]; if (z0 >= z || z0 < n + 2) continue; z1 = z - z0; } else { z0 = UP(2 * n); z1 = UP(M68_SPLIT(n)); } }
    if (x[w] < z0) continue; x[w] -= z0; if (x[w ^ 1] < z1) continue; x[w ^ 1] -= z1; if (x[l] < UP(leaves)) continue; x[l] -= UP(leaves); if (x[k] < UP(know)) continue; x[k] -= UP(know);
    z1 = keep > x[r ^ 1] ? UP(keep - x[r ^ 1]) : 0; if (x[r] < least + z1) continue; z1 = x[r] - z1; if (z1 > M68_ROOM_MAX) z1 = M68_ROOM_MAX; if (ok && z1 <= p->room) continue;
    ok = 1; p->form = form; p->leaves = leaves; p->room = z1; p->mem[0] = z0; p->mem[1] = cut ? z - z0 : 0; if (cut && form == 3) p->mem[1] = UP(M68_SPLIT(n)); p->wordsb = w; p->leavesb = l; p->knowb = k; p->roomb = r; p->know = know != 0; }
  return ok; }
void m68_plan(Plan68 *p, u32 n, u32 a, u32 b, u8 whole, u32 know, u32 keep, u8 only24) { static const struct { u8 form, know; u16 least; } way[6] = {{4, 1, M68_ROOM}, {3, 1, M68_ROOM}, {3, 0, M68_ROOM}, {4, 0, M68_ROOM}, {3, 0, M68_ROOM_MIN}, {4, 0, M68_ROOM_MIN}}; u8 i, ok4 = only24 || !m68_020();
  p->form = 0; p->leaves = p->room = p->mem[0] = p->mem[1] = 0; p->know = p->wordsb = p->leavesb = p->knowb = p->roomb = 0;
  for (i = 0; i < 6; i++) { u32 k = way[i].know ? know : 0; if (way[i].form == 4 && !ok4) continue;
    if (whole && way[i].least == M68_ROOM && lay(p, n, a, b, way[i].form, 402750UL, k, keep, M68_ROOM_WHOLE)) return; if (lay(p, n, a, b, way[i].form, 62948UL, k, keep, way[i].least)) return; } }
/* The file has the arcs' bytes first and then the children. 4 bytes an arc: the bytes are read to where the graph will be and spread, from the last on, so that each is the first of its arc's four; then the
   children come piece by piece through the work space and are put beside them as addresses. Nothing else is needed. The graph may lie in two blocks: no list is cut, so within one the next arc is 4 further on */
u8 m68_load(Tables68 *t, u32 n, s32 (*rd)(void *to, u32 bytes)) { u32 odd = n & 1, a = M68_SPLIT(n), k = 2 * n, r = t->roomsize ? t->roomsize : M68_ROOM, m0 = t->memsize[0], m1 = t->mem[1] ? t->memsize[1] : 0; u8 *p = t->mem[0], *q = t->mem[1];
  t->form = 0; t->words = t->children = 0; if (n < 2 || n > 0x60000UL || !p || !t->room || r < M68_ROOM_MIN || (((unsigned long)p | (unsigned long)q | (unsigned long)t->room) & 1)) return 0;
  if ((t->only24 || !m68_020()) && m0 >= n + 2 && (m0 >= M68_FAST(n) || m0 + m1 >= M68_FAST(n))) { u32 s = m0 / 4, i, c, lim, *tab = t->room; u16 *buf = (u16 *)(tab + 320); u8 h;
    if ((u32)rd(p, n + odd) != n + odd) return 0;
    if (s >= n) s = n; else { while (!(p[s - 1] & 0x40)) s--; spread4(p + n, (u32 *)q + (n - s), n - s); }
    spread4(p + s, (u32 *)p + s, s); lim = AT(p) + 4 * s;
    r = (r - 1280) / 2; if (r > 8192) r = 8192;    /* arcs in a piece */
    for (i = 0; i < n; i += c) { u32 g = i & 0xFFFF0000UL, x = g + 0x10000UL; c = n - i; if (c > r) c = r; if (c > 0x10000UL - (i & 0xFFFF)) c = 0x10000UL - (i & 0xFFFF); if (i < s && c > s - i) c = s - i;
      if (x >= n) x = 0; if (!i || !(i & 0xFFFF)) { u16 j; for (j = 0; j < 256; j++) { h = NEW(j) & ~0x20; tab[j] = AT(p) + 4 * (j & 0x80 ? x : g);
#ifndef HOST
          if (s == n) tab[j] |= (u32)h << 24; else ((u8 *)(tab + 256))[j] = h;
#endif
        } }
      if ((u32)rd(buf, 2 * c) != 2 * c) return 0; join4(buf, i < s ? (u32 *)p + i : (u32 *)q + (i - s), c, tab, s == n ? 0xFFFFFFFFUL : lim, AT(q) - lim); }
    form68 = t->form = 4; root68 = AT(p) + 4; return 1; }
  { u8 *w, *kid; if (m0 >= a + k) { w = p; kid = p + a; } else if (m0 >= k && m1 >= a) { w = q; kid = p; } else if (m0 >= a && m1 >= k) { w = p; kid = q; } else return 0;
    *(u32 *)w = n; if ((u32)rd(w + 4, a - 4) != a - 4 || (u32)rd(kid, k) != k) return 0; t->words = w; t->children = kid; t->form = 3; return 1; } }
