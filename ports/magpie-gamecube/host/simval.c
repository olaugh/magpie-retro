/* simval LEXICON PLIES ITERATIONS: for each CGP line (number, bag, CGP) every one of the 15 best static plays gets ITERATIONS samples; a line for each: number, the play, winning chance in percent, mean points, static equity. To hold against native MAGPIE's simulation (tools/simval.py) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "data.h"
#include "game.h"
#include "sim.h"
#include "heat.h"
void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 n) { return 0; } u16 v_ticks(void) { return 0; } void think_tick(void) { } u8 data_stop;
#include "cgp.h"
int main(int c, char **v) { char b[500]; int it = atoi(v[3]); data_dir = getenv("DATA"); if (!data_load(v[1], 0, 0)) return 1;
  while (fgets(b, sizeof b, stdin)) { int r0, r1, i, k, m; char w[40], *s = b; static Play pl[16]; static s16 eq[16]; for (k = 0; k < 2; k++) { while (*s != ' ') s++; s++; } if (!cgp_read(s, &r0, &r1)) { puts("bad"); continue; }
    wanted = 15; generate(); m = ntop; for (i = 0; i < m; i++) { pl[i] = top[i]; eq[i] = top[i].eq; }
    for (i = 0; i < m; i++) { G.nbag = 0; cgp_read(s, &r0, &r1); sim.plies = atoi(v[2]); sim_start(0, r0 - r1); sim_add(&pl[i]); for (k = 0; k < it; k++) sim_step(); board_stash(0); cgp_play(&pl[i], w); printf("%d\t%s\t%.2f\t%.2f\t%.2f\t%.2f\n", atoi(b), w, sim.win[0] / 2.5 / sim.cnt[0], sim.eq[0] / 8. / sim.cnt[0], eq[i] / 8., sim.util[0] / 7.5 / sim.cnt[0]); } fflush(stdout); }
  return 0; }
