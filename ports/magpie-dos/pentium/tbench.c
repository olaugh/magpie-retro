/* For the timing model (../p5sim): TBENCH LEXICON KIND BLANKS_OR_PLIES GRAPH(1)_OR_MAP(2). KIND s: searches for one best play, i: samples of simulations, e: endgames.
   What is timed lies between the two marks the model looks for; everything else runs untimed. The positions are those of BENCH's first two games */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
#include "heat.h"
#include "wmp.h"
#include "data.h"
#ifdef HEATMAP
Heat *heat_room(u8 n) { static Heat h; (void)n; return &h; }
#endif
u16 v_ticks(void) { return 0; } u8 v_pad(void) { return 0; } void think_tick(void) { } u8 data_stop;
static void __attribute__((noinline)) on(void) { __asm__ volatile("xchgw %%bx,%%bx" ::: "memory"); } static void __attribute__((noinline)) off(void) { __asm__ volatile("xchgw %%cx,%%cx" ::: "memory"); }
static u32 rx = 12345; static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
int main(int c, char **v) { int kind = v[2][0], arg = atoi(v[3]), how = atoi(v[4]), g, i, j; long n = 0, work = 0; now_init(); if (!data_load(v[1], how == 2, 0)) return 1; printf("%s %c %d %s, map %d\n", v[1], kind, arg, how == 2 ? "map" : "graph", wmp_on);
  for (g = 0; g < 2; g++) { game_new(g + 1, 0); while (!G.over) { u8 r[27], q[27]; game_ready(); memcpy(r, rk, 27); wmp_force = how;
      if (kind == 's') { memcpy(q, r, 27); while (q[0] < arg) { int t = 0; for (i = 1; i < 27; i++) t += q[i]; if (!t) break; j = 1 + R(26); if (q[j]) { q[j]--; q[0]++; } } if (q[0] == arg) { rack_set(q); wanted = 1; on(); generate(); off(); n++; work++; } }
      if (kind == 'e' && !inbag) { on(); endgame(0, arg); off(); n++; work += endused; }
      if (kind == 'i' && G.n % 5 == 4 && inbag > 7) { static Play p[16]; int nn; wanted = 8; generate(); nn = ntop; for (j = 0; j < nn; j++) p[j] = top[j]; sim.plies = arg; sim_start(G.n, 0); for (j = 0; j < nn; j++) sim_add(&p[j]); on(); for (j = 0; j < 8; j++) sim_step(); off(); n++; work += 8; }
      wmp_force = 0; game_goto(G.n); game_ready(); wanted = 1; generate(); { Play p = top[0]; game_commit(&p); } } }
  printf("windows %ld, units %ld\n", n, work); return 0; }
