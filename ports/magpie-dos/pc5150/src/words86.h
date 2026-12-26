/* The word graph of the 5150: a DAWG in two planes, a letter and a child for every arc. PACKED: host/mkpack.cpp, what the 5150 has: an arc is region << 15 | number, 0 is none.
   Else host/mkdawg.cpp's, for measuring on the host only: region << 16 | number */
#define A_HI 1
#define A_ACC 2
#define A_END 4
#define OL(o) ((u8)((o) >> 3))  /* the arc's letter */
#define DROOT 1UL
#ifdef PACKED
extern u16 delta, npop, popo[256], dirb[6]; extern u8 popr[256];        /* arcs a region; the commonest children, their regions * 2; where a region's counts start, in bytes */
#define REG(a) ((u8)((a) >> 15))
#define OFS(a) ((u16)(a) & 0x7FFF)
#ifdef HOST
extern u8 *LP, *midp, *topp; extern u16 *dirp;
#define ARC(a) (LP[(u32)REG(a) * 2 * delta + OFS(a)])
#define CODE(a) (LP[(u32)REG(a) * 2 * delta + OFS(a) + delta])
#define RANK(a) dirp[(dirb[REG(a)] >> 1) + (OFS(a) >> 5)]
#define MID(q) midp[q]
#define TOP(q) topp[q]
#else
extern u16 LS[6], dirseg, midseg, topseg;
#define ARC(a) (*(u8 __far *)MK_FP(LS[REG(a)], OFS(a)))
#define CODE(a) (*(u8 __far *)MK_FP(LS[REG(a)], OFS(a) + delta))
#define RANK(a) (*(u16 __far *)MK_FP(dirseg, dirb[REG(a)] + (OFS(a) >> 5 << 1)))
#define MID(q) (*(u8 __far *)MK_FP(midseg, q))
#define TOP(q) (*(u8 __far *)MK_FP(topseg, q))
#endif
#ifdef COUNTS
extern u32 followed[196608], fars[2];
#endif
static u32 to(u32 a, u8 o) { u8 z = CODE(a); u16 q; u32 j;
#ifdef COUNTS
  followed[a]++; fars[o & A_HI]++;
#endif
  if (o & A_HI) { q = RANK(a); for (j = a & ~31UL; j != a; j++) q += ARC(j) & 1; return (u32)((TOP(q >> 2) >> ((q & 3) << 1)) & 3) << 16 | (u16)(MID(q) << 8 | z); }
  if (!z) return 0; if (z <= npop) return (u32)(popr[z - 1] >> 1) << 15 | popo[z - 1]; return a + (u8)(z - npop); }
#else
extern u8 *LP[3]; extern u16 *PP[3]; extern u8 regions;
#define ARC(a) (LP[(a) >> 16][(u16)(a)])
static u32 to(u32 a, u8 o) { u8 r = (u8)(a >> 16); u16 p = PP[r][(u16)a]; if (!p) return 0; if (o & A_HI) if (++r == regions) r = 0; return (u32)r << 16 | p; }
#endif
static u32 arc86(u32 a, u8 l, u8 *acc) { u8 o; *acc = 0; if (a) for (;;) { o = ARC(a); if (OL(o) == l) { *acc = (o & A_ACC) != 0; return to(a, o); } if (o & A_END) return 0; a++; } return 0; }
u8 word_ok(const u8 *w, u8 n) FAR { u32 a = DROOT; u8 acc = 0; if (n < 2) return 0; while (n--) { if (!a) return 0; a = arc86(a, *w++ & 31, &acc); } return acc; }
/* the letters that make a word of the tiles p[a..j-1], themselves, and p[j+1..b] */
#ifdef ASM86
u32 __cdecl __far fits86(const u8 *p, u16 a, u16 j, u16 b);
#define fits(p, a, j, b) fits86(p, a, j, b)
#else
static u32 fits(const u8 *p, u8 a, u8 j, u8 b) { u32 n = DROOT, m, set = 0; u8 o, acc, k; for (; a != j; a++) { n = arc86(n, p[a] & 31, &acc); if (!n) return 0; }
  for (;; n++) { o = ARC(n); acc = (o & A_ACC) != 0; if (j != b) { m = to(n, o); for (k = j; k != b; ) { k++; if (!m) { acc = 0; break; } m = arc86(m, p[k] & 31, &acc); } } if (acc) set |= bit[OL(o)]; if (o & A_END) return set; } }
#endif
/* 16 kinds of letters, the common ones by themselves: what a beginning may go on with, in 16 bits */
static const u16 letkind[27] = {0, 2, 0x8000u, 0x8000u, 0x400, 1, 0x4000, 0x800, 0x1000, 4, 0x800, 0x2000, 0x80, 0x2000, 0x10, 8, 0x4000, 0x800, 0x20, 0x100, 0x40, 0x200, 0x2000, 0x4000, 0x1000, 0x8000u, 0x1000};
#define LETKIND(l) letkind[l]
