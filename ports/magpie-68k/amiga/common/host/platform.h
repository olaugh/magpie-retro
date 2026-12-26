/* the word graph in the Genesis format, in memory at address 0x20000 */
typedef u32 addr; extern u8 *lexmem; extern u8 *lvsmem, *wkmem;
#define WK_AT(i) wkmem[i]
 extern s16 leave6(const u8 *t, u8 skip);
#define RD(a) ((u16)(lexmem[(a) - 0x20000] << 8 | lexmem[(a) - 0x1FFFF]))
#define CHILD(a, w) ((w) & 0x8000u ? (u32)((w) & 255) << 16 | RD((a) + 2) : (w) & 255 ? (a) + ((w) & 255) * 2 : 0)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT CHILD(0x20000, RD(0x20000))
#define LEAF(i) ((s16)(lvsmem[(i) * 2] << 8 | lvsmem[(i) * 2 + 1]))
#ifdef FULL6
#define LEAVE6(t, i) leave6(t, i)
#endif
#ifdef BOTH6
extern int full6;
#endif
