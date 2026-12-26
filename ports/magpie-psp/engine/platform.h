/* What the shared engine needs to know of the PSP version: the word graph of host/mkgdg.c, 32 bits a node, and the leaves turned to little endian when they are loaded. An address is a place in the
   graph, that of a list's mask or of a node; engine.c's own functions go from node to node, psp/fastpsp.h uses the masks. The same on the Mac, where the tests are built. -DOLDGRAPH: the Pentium's */
#ifndef P5_PLATFORM_H
#define P5_PLATFORM_H
typedef u32 addr;
#define TWOLISTS
extern u8 lexcsw;               /* 1: CSW24 is loaded, 0: NWL23 */
extern u8 *lexmem, *lvsmem, *wkmem;
#ifdef OLDGRAPH
#define RD(a) (*(const u16 *)(lexmem + ((a) - 0x20000)))
#define CHILD(a, w) ((w) & 0x8000u ? (u32)((w) & 255) << 16 | RD((a) + 2) : (w) & 255 ? (a) + ((w) & 255) * 2 : 0)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT CHILD(0x20000, RD(0x20000))
#else
#define GDG ((const u32 *)lexmem)
#define KID(n) (((n) >> 16) << 8 | ((n) & 255))         /* the child list's place, 0 none */
#define RD(a) ((u16)GDG[a])                             /* here an address is a node's: the first of a list is one behind its mask */
#define CHILD(a, w) (KID(GDG[a]) ? KID(GDG[a]) + 1 : 0)
#define NEXT(a, w) ((a) + 1)
#define ROOT (GDG[0] + 1)
#define FASTARC                                         /* arc, accepting, letters_at: here */
#define FASTGEN "fastpsp.h"
static inline addr arc(addr a, u8 l, u8 *acc) { const u32 *g; u32 n; if (!a) return 0; g = GDG + a; if (!(g[-1] >> l & 1)) { *acc = 0; return 0; } for (;;) { n = *g++; if ((n >> 8 & 31) == l) break; } *acc = n >> 13 & 1; n = KID(n); return n ? n + 1 : 0; }
static inline u32 accepting(addr a) { const u32 *g; u32 m = 0, n; if (!a) return 0; g = GDG + a; do { n = *g++; if (n & 0x2000) m |= (u32)1 << (n >> 8 & 31); } while (!(n & 0x4000)); return m & ALL_LETTERS; }
static inline u32 letters_at(addr a) { return a ? GDG[a - 1] & ALL_LETTERS : 0; }
#endif
#define LEAF(i) (((const s16 *)lvsmem)[i])
#define WK_AT(i) wkmem[i]
#endif
