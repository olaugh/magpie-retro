/* what the measuring programs do not need of the game: the weaker players and the endgame search */
#include "sim.h"
u8 nerf; u16 nseed; void nerf_start(void) {} s16 nerf_place(const Play *q) { return 0; } void nerf_finish(void) {}
#ifndef SEARCHING
s16 endgame(Play *p, u8 n) { return 0; } volatile u8 endrev; u8 ownat;
#endif
