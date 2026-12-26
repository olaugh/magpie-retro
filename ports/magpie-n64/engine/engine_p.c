#include "engine.h"
#include "platform.h"
#ifndef OLDGRAPH
const u8 points[27] = {0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};      /* platform.h has FASTARC, which leaves them to us */
#endif
/* The shared engine, unchanged, with a second search beside its own: generate() takes the word map if it is loaded. Rated players see the plays one by one, in the
   graph's way, so they keep the graph. */
#define generate generate_g
#include ENGINE_C
#undef generate
#include "wmp.h"
u8 wmp_force;
#include "wgen.h"
void generate(void) FAR { if (wmp_on && !nerf && wmp_force != 1) generate_w(); else generate_g(); }
