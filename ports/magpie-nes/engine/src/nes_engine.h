/* The assembly's side of the engine for C. The variables stand at fixed places of RAM bank 0 (eng.inc; cart.ld gives them their addresses) */
#ifndef NES_ENGINE_H
#define NES_ENGINE_H
#include "engine.h"
enum { E_SEARCH, E_EXCH, E_RACK, E_PLAY, E_WORD_OK, E_CLEAR, E_STASH, E_BACK };
u8 e_call(u8 what);             /* bank 127: runs it, puts the banks back */
u8 e_fits(u8 d, u8 letter, u8 sq);      /* may the letter stand on this crossed square? */
u16 v_ticks(void); u8 rom_byte(u8 bank, u16 at); s16 leaf_at(u32 i); u8 wk_at(u32 i);
extern s16 lval[128], bestleave[8], out_bonus, thresh; extern u8 rtile[7], full, sub[2], dsum[9], lbase[27]; extern u32 rmask;
extern Play e_play; extern u8 e_wordbuf[16], e_wordlen;
extern u16 e_limit;             /* frames that one search may take, 0 any: then it ends with the best play it has. If it has none it goes on to the first */
extern volatile u8 e_short;     /* counts the searches that the limit ended */
#endif
