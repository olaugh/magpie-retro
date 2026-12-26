/* Reads the word graph of host/mkng.c. An address counts words of 16 bits from the file's start. Below ng_hot it lies in memory; the rest is on the cartridge and comes in pieces of 512 bytes, of which
   ng_frames are kept: the one that came first goes first. ng_loads counts them: a pointer into a piece is good while it has not changed, and long after (see fastng.h) if there are many frames */
#ifndef NG_H
#define NG_H
#define NG_PAGE 256             /* words */
extern const u16 *ng_base; extern u32 ng_hot, ng_root, ng_loads, ng_hotbytes; extern u16 *ng_frame, *ng_where, *ng_page; extern u16 ng_frames;       /* ng_where[piece]: its frame + 1; ng_page[frame]: its piece */
const u16 *ng_cold(u32 a); u32 ng_addr_cold(const u16 *p);
void ng_fetch(u16 *to, u32 a);  /* the target's: a piece from the cartridge */
static inline const u16 *ng_at(u32 a) { return __builtin_expect(a < ng_hot, 1) ? ng_base + a : ng_cold(a); }
#define NG_ROOT ng_root
#define NG_ADDR(p) (__builtin_expect((unsigned long)((p) - ng_base) < ng_hot, 1) ? (u32)((p) - ng_base) : ng_addr_cold(p))
/* the place of the piece that p points into, 0 if that is in memory. The frames lie on a multiple of their size */
static inline u32 ng_piece(const u16 *p) { return __builtin_expect((unsigned long)((const char *)p - (const char *)ng_base) < ng_hotbytes, 1) ? 0 : ng_addr_cold(p) & ~(u32)(NG_PAGE - 1); }
#endif
