/* The Neo Geo port's change: game.c and review.c found this file, not shared/sim.h, and it had the searches of an endgame (endrev, budget) as bytes while -DCOUNT=u16 makes them words elsewhere.
   A 68000 then reads the high byte, 0: the review's endgames got no searches at all. So there is one header */
#include "../shared/sim.h"
