/* host build of engine86.c, and of the frozen engine for judge.c: words and leaves in memory */
typedef u32 addr; extern u8 *lvsmem, *lv8, *lexmem;
extern s16 leafv(u32 i);
#ifndef DAWG    /* the consoles' word graph */
#define RD(a) ((u16)(lexmem[(a) - 0x20000] << 8 | lexmem[(a) - 0x1FFFF]))
#define CHILD(a, w) ((w) & 0x8000u ? (u32)((w) & 255) << 16 | RD((a) + 2) : (w) & 255 ? (a) + ((w) & 255) * 2 : 0)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT CHILD(0x20000, RD(0x20000))
#endif
#ifdef TABLE8    /* the 5150's table, as load86.c has it */
#define LEAF(i) ((s16)((signed char)lv8[i] * 4))
#elif defined(LEAF8)     /* the consoles' table, seen as the 5150 keeps it: half points in a byte */
static s16 leaf8(u32 i) { int q = leafv(i); q = q < 0 ? -((2 - q) >> 2) : (q + 2) >> 2; return (s16)((q < -128 ? -128 : q > 127 ? 127 : q) * 4); }
#define LEAF(i) leaf8(i)
#else
#define LEAF(i) leafv(i)
#endif
#ifdef L6
extern s16 leave6(const u8 *t, u8 skip);
#define LEAVE6(t, i) leave6(t, i)
#endif
