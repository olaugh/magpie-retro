/* The word graph of the NES, in C: three byte planes, nw[0] letters, nw[P] and nw[2 P] the child's low and high byte, P bytes a plane (tools/mkdawgn.cpp, mknw.py).
   A node is region << 16 | address; no list crosses a page of 256 bytes. Letter byte: 0-4 the letter, $20 a word ends here, $40 the child is in the next region, $80 the list's last */
#define A_ACC 0x20
#define A_HI 0x40
#define A_END 0x80
#define DROOT 1UL
extern const u8 *nw; extern u32 nwplane; extern u8 nwregions;
#define ARC(a) nw[a]
static u32 to(u32 a, u8 o) { u16 p = nw[a + nwplane] | nw[a + 2 * nwplane] << 8; u8 r = (u8)(a >> 16); if (!p) return 0; if (o & A_HI) if (++r == nwregions) r = 0; return (u32)r << 16 | p; }
static u32 arcn(u32 a, u8 l, u8 *acc) { u8 o; *acc = 0; if (a) for (;;) { o = ARC(a); if ((o & 31) == l) { *acc = (o & A_ACC) != 0; return to(a, o); } if (o & A_END) return 0; a++; } return 0; }
u8 word_ok(const u8 *w, u8 n) FAR { u32 a = DROOT; u8 acc = 0; if (n < 2) return 0; while (n--) { if (!a) return 0; a = arcn(a, *w++ & 31, &acc); } return acc; }
/* the letters that make a word of the tiles p[a..j-1], themselves, and p[j+1..b] */
static u32 fits(const u8 *p, u8 a, u8 j, u8 b) { u32 n = DROOT, m, set = 0; u8 o, acc, k; for (; a != j; a++) { n = arcn(n, p[a] & 31, &acc); if (!n) return 0; }
  for (;; n++) { o = ARC(n); acc = (o & A_ACC) != 0; if (j != b) { m = to(n, o); for (k = j; k != b; ) { k++; if (!m) { acc = 0; break; } m = arcn(m, p[k] & 31, &acc); } } if (acc) set |= bit[o & 31]; if (o & A_END) return set; } }
/* 16 kinds of letters, the common ones by themselves: what a beginning may go on with, in 16 bits */
static const u16 letkind[27] = {0, 2, 0x8000u, 0x8000u, 0x400, 1, 0x4000, 0x800, 0x1000, 4, 0x800, 0x2000, 0x80, 0x2000, 0x10, 8, 0x4000, 0x800, 0x20, 0x100, 0x40, 0x200, 0x2000, 0x4000, 0x1000, 0x8000u, 0x1000};
