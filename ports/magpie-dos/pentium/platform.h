/* What the shared engine needs to know of the Pentium version: the word graph and the leaves in memory, their halfwords turned to little endian when
   they are loaded, so that a node is one aligned read. The same on the Mac, where the referee and the tests are built. */
#ifndef P5_PLATFORM_H
#define P5_PLATFORM_H
typedef u32 addr;
#define TWOLISTS
extern u8 lexcsw;               /* 1: CSW24 is loaded, 0: NWL23 */
extern u8 *lexmem, *lvsmem, *wkmem;
#define RD(a) (*(const u16 *)(lexmem + ((a) - 0x20000)))
#define CHILD(a, w) ((w) & 0x8000u ? (u32)((w) & 255) << 16 | RD((a) + 2) : (w) & 255 ? (a) + ((w) & 255) * 2 : 0)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT CHILD(0x20000, RD(0x20000))
#define LEAF(i) (((const s16 *)lvsmem)[i])
#define WK_AT(i) wkmem[i]
#endif
