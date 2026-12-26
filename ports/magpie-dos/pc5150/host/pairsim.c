/* pairsim FROM TO SAMPLES PLAYS ENDGAMESEARCHES PLIES LEX LVS (built with common/engine.c game.c sim.c, host/stub.c -DSEARCHING): games, seats changed: A simulates the N best plays S samples in all (common/sim.c), B plays the best at once; both play the endgame greedily unless END */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "sim.h"
u8 v_pad(void) { return 0; }
u8 *lexmem, *lvsmem, *wkmem; static u8 *rdf(const char *n) { FILE *f = fopen(n, "rb"); long z; u8 *b; fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); b = malloc(z); fread(b, 1, z, f); fclose(f); return b; }
int main(int c, char **v) { int g, a = atoi(v[1]), b = atoi(v[2]), S = atoi(v[3]), N = atoi(v[4]), E = atoi(v[5]), seat; double s = 0, q = 0, n = 0, w = 0; lexmem = rdf(v[7]); lvsmem = rdf(v[8]); if (c > 6) sim.plies = atoi(v[6]);
  for (g = a; g < b; g++) { double x = 0; for (seat = 0; seat < 2; seat++) { game_new(g + 1, 0); while (!G.over) { int me = G.turn == seat; Play t[16]; game_ready(); int nt; wanted = me && S && inbag ? N : 1; 
        if (me && E && !inbag) { endgame(0, E); t[0] = top[0]; } else { generate(); nt = ntop; memcpy(t, top, nt * sizeof *t); if (me && S && inbag && nt > 1) { int lead = G.score[seat] - G.score[1 - seat], i; sim_start(G.n, lead); for (i = 0; i < nt; i++) sim_add(&t[i]); for (i = 0; i < S; i++) if (!sim_step()) break; i = sim_best(); board_stash(0); inbag = G.nbag; t[0] = t[i]; } }
        game_goto(G.n); game_ready(); game_commit(&t[0]); } int d = G.score[seat] - G.score[1 - seat]; x += d; w += d > 0 ? 1 : d ? 0 : .5; } x /= 2; s += x; q += x * x; n++; }
  printf("samples %d, plays %d, endgame searches %d: %.0f pairs %+.2f points a game +-%.2f, wins %.1f%%\n", S, N, E, n, s / n, 1.96 * sqrt((q / n - s * s / n / n) / n), 50 * w / n); return 0; }
