/* sim.c with one thing more for the harness: what a play is worth with one tile in the bag, every tile tried, as onebag does it: w halves of a win, *pts points, over *n cases */
#include "../common/sim.c"
int bag_value(const Play *p, u8 turn, s16 lead, int *pts, int *n) { static u8 un[27]; int w = 0, i, x; s16 v; sim_start(turn, lead); *pts = 0; *n = n0; for (i = 0; i < 27; i++) un[i] = 0; for (i = 0; i < n0; i++) un[pool0[i]]++;
  for (x = 0; x < 27; x++) if (un[x]) { put(opp0, un); opp0[x]--; board_stash(0); pool[0] = x; nb = 1; put(r[0], me0); put(r[1], opp0); if (carry_out(0, p)) v = finish(1, p->score); else v = p->score + worth2(r[1]) * 2; *pts += v * un[x]; v += lead; w += v > 0 ? 2 * un[x] : v ? 0 : un[x]; }
  board_stash(0); sim.arms = 0; inbag = nb0; rack_set(me0); return w; }
