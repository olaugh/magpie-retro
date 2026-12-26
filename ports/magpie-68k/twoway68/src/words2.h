/* The word graphs of the two-way search (tools/mkdawg2.cpp): 4 bytes an arc, letter and flags in the first, the child's place in the other three. On the 68000 the
   place is an address and the arc, read as a long, serves as one; on the host it counts from g2. rootB 0: no backward graph */
#define A_END 0x80
#define A_ACC 0x40
#define A_NOKID 0x20
extern u8 *g2; extern u32 rootF, rootB;
#ifdef HOST
#define ARC(a) g2[a]
#define KID(a) ((u32)g2[(a) + 1] << 16 | (u32)g2[(a) + 2] << 8 | g2[(a) + 3])
extern u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_back, n_span, n_prearcs, n_crarcs;
#define N(x) x
#else
#define ARC(a) (*(const u8 *)(a))
#define KID(a) (*(const u32 *)(a) & 0xFFFFFFUL)
#define N(x)
#endif
static u32 to(u32 a, u8 o) { return o & A_NOKID ? 0 : KID(a); }
static u32 arc(u32 a, u8 l, u8 *acc) { u8 o; *acc = 0; if (a) for (;; a += 4) { o = ARC(a); N(n_crarcs++); if ((o & 31) == l) { *acc = (o & A_ACC) != 0; return to(a, o); } if (o & A_END) break; } return 0; }
u8 word_ok(const u8 *w, u8 n) FAR { u32 a = rootF; u8 acc = 0; if (n < 2) return 0; while (n--) { if (!a) return 0; a = arc(a, *w++ & 31, &acc); } return acc; }
