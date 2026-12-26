/* The rated players of the lexicon that is loaded: common/nerf.c is compiled once for each (Makefile) */
#include "desk.h"
u8 nerf; u16 nseed; extern u8 nerf_N, nerf_C; extern u16 nseed_N, nseed_C;
void nerf_start_N(void); void nerf_start_C(void); s16 nerf_place_N(const Play *); s16 nerf_place_C(const Play *); void nerf_finish_N(void); void nerf_finish_C(void);
void nerf_start(void) { if (lex) { nerf_C = nerf; nseed_C = nseed; nerf_start_C(); } else { nerf_N = nerf; nseed_N = nseed; nerf_start_N(); } }
s16 nerf_place(const Play *q) { return lex ? nerf_place_C(q) : nerf_place_N(q); }
void nerf_finish(void) { if (lex) nerf_finish_C(); else nerf_finish_N(); }
/* And the one table in the engine that is the lexicon's: what it is worth to leave so many tiles in the bag (common/engine.c, pegadj). The Makefile makes its name known
   outside engine68.o, and here the numbers of the lexicon that was read are put in it; so one engine does for both */
extern s8 pegadj[13]; void lex_numbers(u8 l) { static const s8 v[2][13] = {{0, 92, 58, 17, -11, -31, -44, -29, 102, 97, 68, 31, 4}, {0, 75, 46, 2, -27, -47, -62, -49, 108, 106, 82, 39, 7}}; u8 i; for (i = 0; i < 13; i++) pegadj[i] = v[l][i]; }
