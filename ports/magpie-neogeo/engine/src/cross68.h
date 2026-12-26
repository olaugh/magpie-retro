/* the letters that make a word of the tiles p[a..j-1], themselves, and p[j+1..b] */
static u32 fits_c(const u8 *p, u8 a, u8 j, u8 b) { u32 n = DROOT, m, set = 0; u8 o, acc, k; for (; a != j; a++) { n = arc(n, p[a] & 31, &acc); if (!n) return 0; }
  for (;; n += STEP) { o = ARC(n); N(n_crarcs++); acc = (o & A_ACC) != 0; if (j != b) { m = to(n, o); for (k = j; k != b; ) { k++; if (!m) { acc = 0; break; } m = arc(m, p[k] & 31, &acc); } } if (acc) set |= bit[o & 31]; if (o & A_END) return set; } }
#ifdef ASM68
extern u32 fits3(const u8 *from, const u8 *hole, const u8 *last), fits4(const u8 *from, const u8 *hole, const u8 *last);      /* fits_c */
#define fits68(f, h, l) (form68 == 4 ? fits4(f, h, l) : fits3(f, h, l))
#ifdef CHECK68
u32 ck_fits, ck_fitsbad;
static u32 fits(const u8 *p, u8 a, u8 j, u8 b) { u32 x = fits_c(p, a, j, b), y = fits68(p + a, p + j, p + b); ck_fits++; if (x != y) ck_fitsbad++; return x; }
#else
#define fits(p, a, j, b) fits68((p) + (a), (p) + (j), (p) + (b))
#endif
#else
#define fits fits_c
#endif
static void cross(u8 d, u8 i) { /* the letters that fit square i of a play in direction d, by the word they make across it */
  u8 *p, *q; u8 j, a, b, k, s; if (let[d][i] || (i & 15) == 15 || i >= 240) return;
  j = SWAP(i); p = let[1 - d]; a = j; while (p[(u8)(a - 1)]) a--; b = j; while (p[(u8)(b + 1)]) b++;
  if (a == b) return;
  s = 0; for (q = p + a; ; q++) { k = *q; if (k && !(k & BLANK)) s += points[k]; if (q == p + b) break; } csc[d][i] = s; crs[d][i] = fits(p, a, j, b); }
