/* the engine's C on the NES */
#include "nes_engine.h"
#define LEAF(i) leaf_at(i)
#define WK_AT(i) wk_at(i)
#define TICKS v_ticks()
#define SLOW 1
/* generate() in two parts: the second has the time that the first left, and none if the first was stopped */
#define FIRSTFEW 4
#define HURRY e_limit && e_limit <= 480         /* it takes some 45% longer in all, and loses less when cut: ENGINE.md */
#define TIMED u16 lim0 = e_limit, t0 = v_ticks(), t1; u8 was = e_short;
#define STOPPED simcut || e_short != was || (lim0 && ((t1 = v_ticks() - t0) >= lim0 ? 1 : (e_limit = lim0 - t1, 0)))
#define TIMEDEND e_limit = lim0;
#define LOWTIME 20
#define ENDPLAY 24
#define ENDREVIEW 24
#define BAGPLAYS 4
#define BAGTIME 40
