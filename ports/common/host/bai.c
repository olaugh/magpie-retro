/* How well a simulation finds the best play for its number of samples. bai DICT FROM TO SAMPLES > table: for positions of games with itself, every sample's
   wins and points, dealt along the bag; then tools/bai.py replays the ways of choosing. PLIES=n */
#include <stdio.h>
#include <stdlib.h>
#include "../game.h"
#include "../sim.c"
u8 v_pad(void) { return 0; }
u8 *lexmem, *lvsmem, *wkmem; static u8 *rdf(const char *d, const char *e) { char n[200]; sprintf(n, "build/%s.%s", d, e); FILE *f = fopen(n, "rb"); long z; u8 *b; fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); b = malloc(z); fread(b, 1, z, f); fclose(f); return b; }
int main(int c, char **v) { int a = atoi(v[2]), b = atoi(v[3]), N = atoi(v[4]); lexmem = rdf(v[1], "gen.lex"); lvsmem = rdf(v[1], "gen.lvs"); wkmem = rdf(v[1], "wk"); if (getenv("PLIES")) sim.plies = atoi(getenv("PLIES"));
  for (int g = a; g < b; g++) { game_new(g + 1, 0); int stop = 2 + g * 7 % 15, done = 0; for (int k = 0; !G.over; k++) { int p = G.turn; game_ready(); wanted = 5; generate(); if (k >= stop && !done && ntop == 5 && inbag > 6 && abs(G.score[p] - G.score[1 - p]) < 90) { static Play t[5]; for (int i = 0; i < 5; i++) t[i] = top[i]; int bag = inbag;
        sim_start(k, G.score[p] - G.score[1 - p]); seed0 = g * 7919 + 1; for (int i = 0; i < 5; i++) sim_add(&t[i]); printf("P %d %d\n", g, n0); for (int i = 0; i < N; i++) { for (int q = 0; q < 5; q++) { sample(q, i); printf("%d %d ", w1, e1); } puts(""); } board_stash(0); inbag = bag; rack_set(me0); done = 1; game_ready(); wanted = 1; generate(); }
      Play x = top[0]; game_commit(&x); } } }
