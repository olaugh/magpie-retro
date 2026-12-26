/* common/review.c with what the review of this version wants beside it (magpie-psx/engine/review_p.c) */
#include "app.h"
#include "sim.h"
#define v_keep()        /* the consoles' battery: here ui.c says when to save */
#include "../common/review.c"
/* judge_save() keeps and grades the person's turns only. In the review MAGPIE's get their grade from the simulation too, as long as they are looked at */
void judge_other(void) { u8 i = sim.turn; if (sim.n && mover(i) != you && G.j[i].how != J_SOLVED) judge(i); }
