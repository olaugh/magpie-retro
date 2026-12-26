/* the desktop engine (common/engine.c with the NES's leaves, engine/tools/small.py) by itself, for a second opinion: only small_* show */
#include <string.h>
#include "engine.h"
#include "../build/engine_small.c"
extern int fewmax;
void small_set(const Play *h, int nh, const u8 *rack, const u8 *o, int bag) { int i; board_clear(); for (i = 0; i < nh; i++) if (h[i].dir <= DOWN) board_play(&h[i]); memcpy(orack, o, 27); inbag = bag; rack_set(rack); }
/* the best play. few: letters a blank may be; with two blanks 12 at most, as on the NES. Without best only the board and the rack are set */
__attribute__((visibility("default"))) int small_best(const Play *h, int nh, const u8 *rack, const u8 *o, int bag, int few, Play *best) { small_set(h, nh, rack, o, bag); if (!best) return 0; blanks = few ? few : rack[0] > 1 ? 12 : 0; wanted = 1; generate(); blanks = 0; *best = top[0]; return ntop; }
__attribute__((visibility("default"))) int small_check(const Play *p, s16 *eq, s16 *score) { u8 sq[7], t[7]; int i, m = 0; static Play q; for (i = 0; i < p->len; i++) if (p->t[i]) { sq[m] = p->sq + (p->dir ? i * 16 : i); t[m++] = p->t[i]; } i = check_play(sq, t, m, &q); *eq = q.eq; *score = q.score; return i; }
void think_tick(void) {} u8 nerf; u16 nseed; void nerf_start(void) {} s16 nerf_place(const Play *q) { return 0; } void nerf_finish(void) {}
