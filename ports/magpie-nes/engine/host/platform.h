/* host build: words and leaves in memory */
typedef u32 addr; extern s16 leaf_at(u32 i);
#ifdef TWIN
#define LEAF(i) leaf_at(i)
#else   /* the consoles' engine */
extern u8 *lexmem;
#define RD(a) ((u16)(lexmem[(a) - 0x20000] << 8 | lexmem[(a) - 0x1FFFF]))
#define CHILD(a, w) ((w) & 0x8000u ? (u32)((w) & 255) << 16 | RD((a) + 2) : (w) & 255 ? (a) + ((w) & 255) * 2 : 0)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT CHILD(0x20000, RD(0x20000))
#define LEAF(i) leaf_at(i)
#endif
extern u8 *wkmem;
#define WK_AT(i) wkmem[i]
#define LOWTIME 45
#define ENDPLAY 48
#define BAGPLAYS 8
#define BAGTIME 120
