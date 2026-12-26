/* The rated players, once for each word list: every list has its own tables (common/build). The other versions for one machine and two lists have those of NWL23 for both. How well known a word is stands in a smaller table than theirs (wk.h) */
#include "engine.h"
#include "platform.h"
#include "wk.h"
static u8 wk_cell(const u8 *h, u8 j) { static u32 S; u32 k; if (!wkmem) return 0; S = *(const u32 *)wkmem; k = (u32)h[j] | (u32)h[j + 1] << 8 | (u32)(h[6] >> j & 7) << 16; k = WK_CELL(k, j >> 1, S); k = wkmem[4 + (k >> 1)] >> (k & 1 ? 4 : 0) & 15; return k | k << 4; }
#define WK_AT(i) wk_cell(h, j)
#ifdef DICT_CSW24
#define nerf_start nerf_start_c
#define nerf_place nerf_place_c
#define nerf_finish nerf_finish_c
#else
#define nerf_start nerf_start_n
#define nerf_place nerf_place_n
#define nerf_finish nerf_finish_n
#endif
#include NERF_C
#ifndef DICT_CSW24
#undef nerf_start
#undef nerf_place
#undef nerf_finish
void nerf_start_c(void); s16 nerf_place_c(const Play *q); void nerf_finish_c(void);
#ifdef PSX
u8 wk_get(void);
#define WK_NEEDED if (!wkmem) wk_get();         /* from the disc, when it is wanted for the first time */
#else
#define WK_NEEDED
#endif
void nerf_start(void) { WK_NEEDED if (lexcsw) nerf_start_c(); else nerf_start_n(); } s16 nerf_place(const Play *q) { return lexcsw ? nerf_place_c(q) : nerf_place_n(q); } void nerf_finish(void) { if (lexcsw) nerf_finish_c(); else nerf_finish_n(); }
#endif
