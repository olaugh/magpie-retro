/* Fills and letters on words of 1 to 4 planes. The loops are in pix68.s; a host without a 68000 uses those in pixc.c. */
#include "draw.h"
#include "pix.h"
#ifndef DRAWN_TO
extern Surf scr; const Surf *dst = &scr;
#else
const Surf *dst;
#endif
#ifdef POINTER
#include "ptr.h"
#define GUARD(x, y, w, h) { ptr_lock++; if (ptr_drawn) ptr_guard(x, y, w, h); }
#define UNGUARD() ptr_lock--
#else
#define GUARD(x, y, w, h)
#define UNGUARD()
#endif
void pix_fill(u16 x, u16 y, u16 w, u16 h, const Ink *k) { const Surf *s = dst; u8 p, np = s->planes; u16 a = x >> 4, b = x & 15, e = b + w, n; u16 lm, rm; u32 off; FillJob j;
  if (!w || !h) return; GUARD(x, y, w, h) off = MULU(y, s->line) + MULU(a, s->step); lm = 0xFFFF >> b; rm = ~(0xFFFF >> (e & 15)); j.line = s->line; j.row = (y & 3) << 3; j.h = h; j.pat = k->p[0]; n = e >> 4;
  if (s->inter && np > 1) { if (!n) { lm &= rm; rm = 0; } j.d = s->pl[0] + off;
    if (lm != 0xFFFF || !n) { j.m = (u32)lm << 16 | lm; if (np == 2) k_mask2(&j); else k_mask4(&j); j.d += s->step; if (n) n--; }
    if (n) { j.n = np == 4 ? 2 * n : n; k_run2(&j); j.d += MULU(n, s->step); } if (rm) { j.m = (u32)rm << 16 | rm; if (np == 2) k_mask2(&j); else k_mask4(&j); } }
  else if (e <= 32) { void (*f)(const FillJob *) = k_mask; if (e <= 16) j.m = n ? lm : lm & rm; else { j.m = (u32)lm << 16 | (e == 32 ? 0xFFFF : rm); f = k_maskl; } for (p = 0; p < np; p++, j.pat++) { j.d = s->pl[p] + off; f(&j); } }
  else { u8 first = lm != 0xFFFF; u32 o; if (first) n--; o = first ? 2 : 0; for (p = 0; p < np; p++, j.pat++) { u8 *d = s->pl[p] + off; if (first) { j.d = d; j.m = lm; k_mask(&j); } if (n) { j.d = d + o; j.n = n; k_run1(&j); } if (rm) { j.d = d + o + 2 * n; j.m = rm; k_mask(&j); } } }
  UNGUARD(); }
/* a letter, or anything of set bits: columns of at most 16 pixels. How a row's bits are moved to their place: see pix68.s.
   under: the ink that is known to be there already, or 0; the planes in which both are the same need not be touched (separate planes only) */
void pix_glyph(u16 x, u16 y, const u8 *b, u8 stride, u8 w, u8 h, const Ink *k, const Ink *under) { const Surf *s = dst; u8 sh = x & 15, v, p, np = s->planes; u32 off; GlyJob j; if (!h) return; GUARD(x, y, w, h) if (under && !(under->solid && k->solid)) under = 0;
  off = MULU(y, s->line) + MULU(x >> 4, s->step); j.s = b; j.stride = stride; j.line = s->line; j.row = (y & 3) << 3; j.h = h;
  for (;;) { u8 narrow = sh + (w > 16 ? 16 : w) <= 16;
    if (stride == 1) { if (narrow) { v = V_BN; j.sh = (8 - sh) & 15; } else { v = V_BW; j.sh = sh - 8; } } else if (narrow) { v = V_WN; j.sh = sh; } else if (sh <= 8) { v = V_WR; j.sh = sh; } else { v = V_WL; j.sh = 16 - sh; }
    j.pat = k->p[0]; if (np == 1) { j.d = s->pl[0] + off; if (k->solid) (k->p[0][0] ? k_set : k_clr)[v](&j); else k_p1[v](&j); }
    else if (s->inter) { j.d = s->pl[0] + off; (np == 4 ? k_i4 : k->solid ? k_i2 : k_p2)[v](&j); }
    else for (p = 0; p < np; p++, j.pat++) { u16 c = k->p[0][p]; if (under && under->p[0][p] == c) continue; j.d = s->pl[p] + off; if (k->solid) (c ? k_set : k_clr)[v](&j); else k_p1[v](&j); }
    if (w <= 16) break; w -= 16; j.s += 2; off += s->step; }
  UNGUARD(); }
u8 pix_get(u16 x, u16 y) { const Surf *s = dst; u8 p, v = 0; for (p = 0; p < s->planes; p++) { const u8 *q = s->pl[p] + MULU(y, s->line) + MULU(x >> 4, s->step); if (q[x >> 3 & 1] >> (7 - (x & 7)) & 1) v |= 1 << p; } return v; }
