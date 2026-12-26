/* The shared engine, unchanged, with a second search beside its own: generate() takes the word map if it is loaded. Rated players see the plays one by one, in the
   graph's way, so they keep the graph. */
#define generate generate_g
#include ENGINE_C
#undef generate
#include "wmp.h"
u8 wmp_force;
#include "wgen.h"
void generate(void) FAR { if (wmp_on && !nerf && wmp_force != 1) generate_w(); else generate_g(); }
