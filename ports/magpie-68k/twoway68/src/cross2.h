/* the letters that make a word of the tiles p[a..j-1], themselves, and p[j+1..b]. The tiles on the longer side of the hole are walked once, from their outer end towards it, in the
   graph that reads that way; the other side again for every letter. A hole at either end needs no more than one list */
static u32 fits_c(const u8 *p, u8 a, u8 j, u8 b) { u32 n, m, set = 0; u8 o, acc, k, z; s8 s; if (!rootB || (u8)(b - j) <= (u8)(j - a)) { n = rootF; s = 1; } else { n = rootB; s = -1; k = a; a = b; b = k; }
  for (; a != j; a += s) { n = arc(n, p[a] & 31, &acc); if (!n) return 0; }
  for (;; n += 4) { o = ARC(n); N(n_crarcs++); acc = (o & A_ACC) != 0; if (j != b) { m = to(n, o); for (k = j; k != b; ) { k += s; if (!m) { acc = 0; break; } m = arc(m, p[k] & 31, &acc); } } if (acc) set |= bit[o & 31]; if (o & A_END) return set; } }
#ifdef ASM68
extern u32 fits2(const u8 *from, const u8 *hole, const u8 *last, u32 root);      /* fits_c: from is the outer end of the side walked once */
static u32 fits_a(const u8 *p, u8 a, u8 j, u8 b) { if (!rootB || (u8)(b - j) <= (u8)(j - a)) return fits2(p + a, p + j, p + b, rootF); return fits2(p + b, p + j, p + a, rootB); }
#ifdef CHECK68
u32 ck_fits, ck_fitsbad;
static u32 fits(const u8 *p, u8 a, u8 j, u8 b) { u32 x = fits_c(p, a, j, b), y = fits_a(p, a, j, b); ck_fits++; if (x != y) ck_fitsbad++; return x; }
#else
#define fits fits_a
#endif
#else
#define fits fits_c
#endif
static void cross(u8 d, u8 i) { /* the letters that fit square i of a play in direction d, by the word they make across it */
  u8 *p, *q; u8 j, a, b, k, s; if (let[d][i] || (i & 15) == 15 || i >= 240) return;
  j = SWAP(i); p = let[1 - d]; a = j; while (p[(u8)(a - 1)]) a--; b = j; while (p[(u8)(b + 1)]) b++;
  if (a == b) return;
  s = 0; for (q = p + a; ; q++) { k = *q; if (k && !(k & BLANK)) s += points[k]; if (q == p + b) break; } csc[d][i] = s; crs[d][i] = fits(p, a, j, b); }
