/* Positions for the tests of the solvers, as CGP lines: genpos LEXICON GAMES SEED BAG: games played by the engine with static plays; from each the first position with BAG tiles in the bag (0: the empty bag, both racks known).
   A line: the number, the bag, then the CGP that native MAGPIE reads: board, racks (the other's only with an empty bag), points */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
#include "heat.h"
#include "data.h"
void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 n) { return 0; } u16 v_ticks(void) { return 0; } void think_tick(void) { }
static char ch(u8 t) { return t & BLANK ? 96 + (t & 31) : 64 + (t & 31); }
static void rack(const u8 *k) { for (int i = 0; i < 27; i++) for (int j = 0; j < k[i]; j++) putchar(i ? 64 + i : '?'); }
int main(int c, char **v) { int games = atoi(v[2]), seed = atoi(v[3]), bag = atoi(v[4]), g, n = 0; data_dir = getenv("DATA"); if (!data_load(v[1], 0, 0)) return 1;
  for (g = 0; n < games && g < games * 20; g++) { game_new((u16)(seed * 7919 + g * 31 + 1), 0); while (!G.over) { Play p; game_ready();
      if (inbag == bag) { const u8 *a = G.rack[G.turn], *o = G.rack[1 - G.turn]; int r, q, e; printf("%d %d ", n++, bag);
        for (r = 0; r < 15; r++) { for (e = q = 0; q < 15; q++) { u8 x = let[0][r * 16 + q]; if (!x) e++; else { if (e) printf("%d", e); e = 0; putchar(ch(x)); } } if (e) printf("%d", e); putchar(r < 14 ? '/' : ' '); }
        rack(a); putchar('/'); if (!bag) rack(o); printf(" %d/%d %d\n", G.score[G.turn], G.score[1 - G.turn], G.zeros); break; }
      if (!inbag && bag) break; wanted = 1; generate(); p = top[0]; game_commit(&p); } } return 0; }
