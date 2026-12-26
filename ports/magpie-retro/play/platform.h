/* the word graph on the 68000: big endian words, a far node read as a long is its pointer */
typedef u32 addr;
extern const s16 leaves[]; extern const u8 wknow[];
#define WK_AT(i) wknow[i]
#define RD(a) (*(const u16 *)(a))
#define CHILD(a, w) ((w) & 0x8000u ? *(const u32 *)(a) & 0xFFFFFF : (w) & 255 ? (a) + ((w) & 255) + ((w) & 255) : 0)
#define NEXT(a, w) ((a) + ((s16)(w) < 0 ? 4 : 2))
#define ROOT CHILD(0x20000, RD(0x20000))
#define LEAF(i) leaves[i]
extern void leaves68(u32 pool);     /* leaves_c */
#define LEAVES(p) leaves68(p)
u8 keep_known(u8 turn);             /* keep.c: a saved analysis is not done again */
#define KNOWN(i) keep_known(i)
#define EXCHANGED "\1\2"        /* two signs, exch, as wide as a coordinate (words.c) */
