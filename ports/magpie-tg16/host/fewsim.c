/* fewsim DICT WK FROM TO: does a simulation need every letter for a blank? The C twin simulates every 4th turn of its own games, five best plays, 10 samples each, 2 plies, with blanks as all letters, as the 4 and as the 8 that the leaves like best, the same deals; and 200 each with all letters, to know better.
   cc -O2 -w -DHOST -DTWIN -DFEW=20 -DPRES=1280 -DDICT_CSW24 -Ihost -Icommon -Isrc -o build/fewsim host/fewsim.c host/stub.c build/engine_n.c common/game.c common/nerf.c build/sim_even.c -lm
   Printed: how far the winning chances (percent) are from those better ones, and what the play that comes out first gives up by them */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); if (z) *z = y; return b; }
u8 *wkmem; static u8 *lv; const u8 *nw; u32 nwplane; u8 nwregions; s16 leaf_at(u32 i) { return (s16)((signed char)lv[i] * 4); } extern u8 blanks;
static double W[4][9]; static void go(int k, u8 few, int each) { int i; s16 lead = G.score[G.turn] - G.score[1 - G.turn]; game_ready(); blanks = 0; wanted = 5; generate(); sim.plies = 2; sim_start(G.turn, lead); for (i = 0; i < ntop; i++) sim_add(&top[i]); sim.judged = 255; blanks = few; if (each > 10) { extern int even; even = each; } while (sim.n < each * sim.arms) if (!sim_step()) break; { extern int even; even = 0; } for (i = 0; i < sim.arms; i++) W[k][i] = sim.win[i] * .4 / sim.cnt[i]; blanks = 0; board_stash(0); }
int main(int c, char **v) { long z; char n[200]; int g, i, k; long t = 0, p = 0; double e[3] = {0}, loss[3] = {0}; sprintf(n, "build/%s.nw", v[1]); nw = rdf(n, &z); nwplane = z / 3; nwregions = (nwplane + 65535) >> 16; sprintf(n, "build/%s.lv8", v[1]); lv = rdf(n, 0); wkmem = rdf(v[2], 0);
  for (g = atoi(v[3]); g < atoi(v[4]); g++) { game_new(g + 1, 0); while (!G.over) { static Play q; game_ready(); if (inbag > 1 && G.n % 4 == 1) { go(3, 0, 200); go(0, 0, 10); go(1, 4, 10); go(2, 8, 10); t++; for (k = 0; k < 3; k++) { int b = 0, r = 0; for (i = 0; i < sim.arms; i++) { e[k] += fabs(W[k][i] - W[3][i]); if (W[k][i] > W[k][b]) b = i; if (W[3][i] > W[3][r]) r = i; } loss[k] += W[3][r] - W[3][b]; } p += sim.arms; game_ready(); }
      wanted = 1; generate(); q = top[0]; game_commit(&q); } }
  printf("%s, %ld turns: 10 samples a play against 200: all letters %.2f %% off, 4 letters %.2f, 8 letters %.2f; the first play gives up %.2f, %.2f, %.2f %%\n", v[1], t, e[0] / p, e[1] / p, e[2] / p, loss[0] / t, loss[1] / t, loss[2] / t); return 0; }
