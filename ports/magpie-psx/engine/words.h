/* The word graph of host/mkgraph.cpp: 4 bytes an arc: bits 0-4 the letter, 5 a word ends, 8-27 the child's list, 31 the list ends. A list is known by its place, in memory on the PlayStation, from the file's start on the Mac */
extern u8 *lexmem; extern u32 root_;
#define A_ACC 32u
#define A_LAST(w) ((s32)(w) < 0)
#define A_KID(w) ((w) & 0x0FFFFF00u)
#ifdef PSX
#define ARC(a) (*(const u32 *)(a))
#define KID(w) ((u32)lexmem + ((w) >> 6 & 0x3FFFFC))
#else
#define ARC(a) (*(const u32 *)(lexmem + (a)))
#define KID(w) ((w) >> 6 & 0x3FFFFC)
#endif
static u32 arc(u32 a, u8 l, u8 *acc) { u32 w; *acc = 0; if (a) for (;; a += 4) { w = ARC(a); if ((w & 31) == l) { *acc = (w & A_ACC) != 0; return A_KID(w) ? KID(w) : 0; } if (A_LAST(w)) break; } return 0; }
u8 word_ok(const u8 *w, u8 n) FAR { u32 a = root_; u8 acc = 0; if (n < 2) return 0; while (n--) { if (!a) return 0; a = arc(a, *w++ & 31, &acc); } return acc; }
/* the letters that make a word of the tiles p[a..j-1], themselves, and p[j+1..b] */
static u32 fits(const u8 *p, u8 a, u8 j, u8 b) { u32 n = root_, w, m, set = 0; u8 acc, k; for (; a != j; a++) { n = arc(n, p[a] & 31, &acc); if (!n) return 0; }
  for (;; n += 4) { w = ARC(n); acc = (w & A_ACC) != 0; if (j != b) { m = A_KID(w) ? KID(w) : 0; for (k = j; k != b; ) { k++; if (!m) { acc = 0; break; } m = arc(m, p[k] & 31, &acc); } } if (acc) set |= bit[w & 31]; if (A_LAST(w)) return set; } }
static void cross(u8 d, u8 i) { /* the letters that fit square i of a play in direction d, by the word they make across it */
  u8 *p, *q; u8 j, a, b, k, s; if (let[d][i] || (i & 15) == 15 || i >= 240) return;
  j = SWAP(i); p = let[1 - d]; a = j; while (p[(u8)(a - 1)]) a--; b = j; while (p[(u8)(b + 1)]) b++;
  if (a == b) return;
  s = 0; for (q = p + a; ; q++) { k = *q; if (k && !(k & BLANK)) s += points[k]; if (q == p + b) break; } csc[d][i] = s; crs[d][i] = fits(p, a, j, b); }
