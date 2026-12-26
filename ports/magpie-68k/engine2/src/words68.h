/* The word graph of the 68000 machines (tools/mkdawg68.cpp): a DAWG, in memory in one of two forms, form68, which m68_load chooses (open68.c).
   3: 3 bytes an arc, in two planes as in the file: d68 a byte an arc, k68 a word an arc. A place, region << 16 | number, is found in the arc's own region or the next
   4: 4 bytes an arc: the byte, then the address of the child's list. The arc, read as a long, serves as that address, for the 68000 has 24 address lines and does not see the letter
   A node, the first arc of a list, is the address of its byte; 0 is none. The byte, in memory: 0x80 the last arc of the list (the sign: the move that reads it tests it), 0x40 a word ends,
   0x20 form 3: the child is in the next region, form 4: there is no child; letter 1-26. In the file: 0x80 next region, 0x40 last, 0x20 a word ends.
   On the host a node is a number: of the arc, in the file's own form (form68 0 or 3), or of a byte from host4 on */
#define A_END 0x80
#define A_ACC 0x40
#define A_X 0x20
u8 *d68, form68; u16 *k68; u32 wrap68, root68, pres68 = 5400; void *pre68;      /* wrap68: regions << 16; pre68: room for pres68 entries of the search, 20 bytes each */
#define STEP (form68 == 4 ? 4 : 1)
#ifdef HOST
extern u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_span, n_prearcs, n_crarcs;
#define N(x) x
u8 *host4;
static u8 ARC(u32 a) { u8 o; if (form68 == 4) return host4[a]; o = d68[a]; return (o & 31) | (o & 0x60) << 1 | (o & 0x80) >> 2; }
#define KID4(a) ((u32)host4[(a) + 1] << 16 | (u32)host4[(a) + 2] << 8 | host4[(a) + 3])
#define DROOT (form68 == 4 ? root68 : 1)
#define D68 0
#else
#define N(x)
#define ARC(a) (*(const u8 *)(a))
#define KID4(a) (*(const u32 *)(a) & 0xFFFFFFUL)
#define DROOT root68
#define D68 (u32)d68
#endif
static u32 to(u32 a, u8 o) { u32 r; u16 p; if (form68 == 4) return o & A_X ? 0 : KID4(a); a -= D68; p = k68[a]; if (!p) return 0; r = a & 0xFFFF0000UL; if (o & A_X) { r += 0x10000UL; if (r == wrap68) r = 0; } return D68 + (r | p); }
static u32 arc(u32 a, u8 l, u8 *acc) { u8 o; *acc = 0; if (a) for (;; a += STEP) { o = ARC(a); N(n_crarcs++); if ((o & 31) == l) { *acc = (o & A_ACC) != 0; return to(a, o); } if (o & A_END) break; } return 0; }
u8 word_ok(const u8 *w, u8 n) FAR { u32 a = DROOT; u8 acc = 0; if (n < 2) return 0; while (n--) { if (!a) return 0; a = arc(a, *w++ & 31, &acc); } return acc; }
