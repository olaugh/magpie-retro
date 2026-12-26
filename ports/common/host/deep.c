/* deep DICT FROM TO : what looking further is worth once the bag is nearly empty. Full-strength greedy games to that point, then the player to move looks
   as far as each setting says (one tile in the bag: so many plays compared, that turn; none: so many searches, every turn of theirs), and all other
   turns have 200 searches. Prints for each game "p" or "e", then the final spread for that player with each setting. For tools/deep.py */
#include <stdio.h>
#include <stdlib.h>
#include "../game.h"
#include "../sim.h"
u8 v_pad(void) { return 0; }
u8 *lexmem, *lvsmem, *wkmem; static u8 *rdf(const char *d, const char *e) { char n[200]; sprintf(n, "build/%s.%s", d, e); FILE *f = fopen(n, "rb"); long z; u8 *b; fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); b = malloc(z); fread(b, 1, z, f); fclose(f); return b; }
static Game S; static Play none;
static int rest(int me, int b, int k) { int first = 1; while (!G.over) { int p = G.turn; Play q; game_ready(); wanted = 1;
    if (first && k) { if (k == 1) generate(); else onebag(k, p, G.score[p] - G.score[1 - p], 0, 0); } else if (!inbag) endgame(0, p == me ? b : 200); else generate();
    first = 0; q = top[0]; game_commit(&q); } return G.score[me] - G.score[1 - me]; }
static void back(void) { G = S; game_goto(G.n); game_ready(); }
int main(int c, char **v) { int a = atoi(v[2]), z = atoi(v[3]); static const int B[] = {1, 10, 24, 48, 100, 200}, K[] = {1, 2, 3, 5, 8, 12}; lexmem = rdf(v[1], "gen.lex"); lvsmem = rdf(v[1], "gen.lvs"); wkmem = rdf(v[1], "wk");
  for (int g = a; g < z; g++) { int pd = 0; game_new(g + 1, 0); while (!G.over) { game_ready(); 
      if (inbag == 1 && !pd) { pd = 1; S = G; int me = G.turn; printf("p"); for (int i = 0; i < 6; i++) if (K[i] < ARMS) { back(); printf(" %d", rest(me, 200, K[i])); } puts(""); back(); }
      if (!inbag) { S = G; int me = G.turn; printf("e"); for (int i = 0; i < 6; i++) { back(); printf(" %d", rest(me, B[i], 0)); } puts(""); break; }
      wanted = 1; generate(); Play q = top[0]; game_commit(&q); } } }
