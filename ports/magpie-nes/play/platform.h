/* the whole game: the engine's limits, and what app.c asks of the console */
#include "../engine/src/platform.h"
#ifndef PLAY_PLATFORM_H
#define PLAY_PLATFORM_H
unsigned char keep_known(unsigned char turn);
#define KNOWN(i) keep_known(i)
#undef BAGTIME
#define BAGTIME 60              /* seconds for one tile in the bag, at most: ../engine/ENGINE.md, 43 on average with no limit */
#endif
