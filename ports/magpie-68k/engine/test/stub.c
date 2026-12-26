/* what game.c asks of files this test does not need */
#include "game.h"
#include "sim.h"
u8 ownat; volatile u8 endrev; s16 endgame(Play *p, u8 n) { (void)p; (void)n; return 0; }
