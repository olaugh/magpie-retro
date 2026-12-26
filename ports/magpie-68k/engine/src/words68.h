/* The word graph of the 68000 machines (tools/mkdawg68.cpp): a DAWG in two planes, d68 a byte an arc, k68 a word an arc. A node, the first arc of a list,
   is region << 16 | place; 0 is none. The letter byte: 0x80 the child is in the next region, 0x40 the last arc of the list, 0x20 a word ends, letter 1-26.
   The assembly walks the same with pointers into d68 */
#define A_HI 0x80
#define A_END 0x40
#define A_ACC 0x20
#define DROOT 1UL
#define ARC(a) d68[a]
#ifdef HOST
extern u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_span, n_prearcs, n_crarcs;
#define N(x) x
#else
#define N(x)
#endif
u8 *d68; u16 *k68; u32 wrap68;      /* wrap68: regions << 16 */
static u32 to(u32 a, u8 o) { u32 r = a & 0xFFFF0000UL; u16 p = k68[a]; if (!p) return 0; if (o & A_HI) { r += 0x10000UL; if (r == wrap68) r = 0; } return r | p; }
static u32 arc(u32 a, u8 l, u8 *acc) { u8 o; *acc = 0; if (a) for (;; a++) { o = ARC(a); N(n_crarcs++); if ((o & 31) == l) { *acc = (o & A_ACC) != 0; return to(a, o); } if (o & A_END) break; } return 0; }
u8 word_ok(const u8 *w, u8 n) FAR { u32 a = DROOT; u8 acc = 0; if (n < 2) return 0; while (n--) { if (!a) return 0; a = arc(a, *w++ & 31, &acc); } return acc; }
