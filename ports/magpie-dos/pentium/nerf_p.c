/* The rated players, once for each word list: each has its own tables and its own hash (common/build). lexcsw says which list is loaded */
#include "engine.h"
#include "platform.h"
#ifdef DICT_CSW24
#define NERF_SECOND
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
void nerf_start(void) { if (lexcsw) nerf_start_c(); else nerf_start_n(); }
s16 nerf_place(const Play *q) { return lexcsw ? nerf_place_c(q) : nerf_place_n(q); }
void nerf_finish(void) { if (lexcsw) nerf_finish_c(); else nerf_finish_n(); }
#endif
