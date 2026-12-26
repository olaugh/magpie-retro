/* What the shared engine needs to know of the Nintendo 64 version: the word graph of host/mkng.c, read through ng.h, and its own search (fastng.h). The same on the Mac, where the tests are built.
   -DOLDGRAPH: the file that all consoles have, whole in memory, and the shared search */
#ifndef N64_PLATFORM_H
#define N64_PLATFORM_H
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
#include "ng.h"
#define RD(a) (*ng_at(a))
#define CHILD(a, w) ((w) & 0x8000u ? (u32)((w) & 255) << 16 | ng_at(a)[1] : (w) & 255 ? (a) + ((w) & 255) : 0)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 2 : 1))
#define ROOT ng_root
#define FASTARC                                         /* arc, accepting, letters_at: here */
#define FASTGEN "fastng.h"
#ifdef PROFILE
extern u32 prof[]; 
#define SEEN(a) prof[a]++;
#else
#define SEEN(a)
#endif
static inline addr arc(addr a, u8 l, u8 *acc) { const u16 *g; u32 n; if (!a) return 0; g = ng_at(a); for (;;) { n = *g; if ((n >> 8 & 31) == l) break; if (n & 0x4000) { *acc = 0; return 0; } g += n & 0x8000 ? 2 : 1; a += n & 0x8000 ? 2 : 1; } *acc = n >> 13 & 1; return n & 0x8000 ? (n & 255) << 16 | g[1] : n & 255 ? a + (n & 255) : 0; }
static inline u32 accepting(addr a) { const u16 *g; u32 m = 0, n; if (!a) return 0; g = ng_at(a); do { n = *g; if (n & 0x2000) m |= (u32)1 << (n >> 8 & 31); g += n & 0x8000 ? 2 : 1; } while (!(n & 0x4000)); return m & ALL_LETTERS; }
static inline u32 letters_at(addr a) { const u16 *g; u32 m = 0, n; if (!a) return 0; g = ng_at(a); do { n = *g; m |= (u32)1 << (n >> 8 & 31); g += n & 0x8000 ? 2 : 1; } while (!(n & 0x4000)); return m & ALL_LETTERS; }
#endif
#define LEAF(i) (((const s16 *)lvsmem)[i])
#ifdef N64
u8 wk_at(u32 i);                /* the rated players' words may stay on the cartridge */
#define WK_AT(i) wk_at(i)
#else
#define WK_AT(i) wkmem[i]
#endif
#endif
