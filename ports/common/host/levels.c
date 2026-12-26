/* the rated players against each other and against full power. levels DICT A B FROM TO (5 to 8: full power, a blank tried as 1 to 4 letters, no endgame search; 9: full power without the endgame search; 0 full, 1 2200, 2 1800, 3 1400, 4 1000) */
#include <stdio.h>
#include <stdlib.h>
#include "../game.h"
#include "../sim.h"
u8 v_pad(void) { return 0; } static long cs; static int cn, cm;
u8 *lexmem, *lvsmem, *wkmem; static u8 *rdf(const char *d, const char *e) { char n[200]; sprintf(n, "build/%s.%s", d, e); FILE *f = fopen(n, "rb"); long z; u8 *b; fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); b = malloc(z); fread(b, 1, z, f); fclose(f); return b; }
int main(int c, char **v) { static const int R[10] = {9999, 2200, 1800, 1400, 1000, 1, 2, 3, 4, 9998}; int lv[2] = {atoi(v[2]), atoi(v[3])}, a = atoi(v[4]), b = atoi(v[5]), n = 0; int BUD = c > 6 ? atoi(v[6]) : ENDBUDGET; double w = 0, s[2] = {0}, bi[2] = {0}, ex[2] = {0}, tl[2] = {0}, pl[2] = {0}; lexmem = rdf(v[1], "gen.lex"); lvsmem = rdf(v[1], "gen.lvs"); wkmem = rdf(v[1], "wk");
  for (int g = a; g < b; g++) for (int f = 0; f < 2; f++) { srand(g * 2 + f + 1); game_new(g + 1, f); while (!G.over) { int p = G.turn; game_ready(); wanted = 1; nerf = lv[p] >= 5 ? 0 : lv[p]; blanks = lv[p] >= 5 && lv[p] < 9 ? lv[p] - 4 : 0; nseed = rand() >> 8; if (!lv[p] && !inbag) { endgame(0, BUD); } else generate(); nerf = 0; Play x = top[0]; if (x.dir <= DOWN) { pl[p]++; tl[p] += x.n; bi[p] += x.n == 7; } ex[p] += x.dir == EXCHANGE; game_commit(&x); }
      n++; s[0] += G.score[0]; s[1] += G.score[1]; w += G.score[0] > G.score[1] ? 1 : G.score[0] == G.score[1] ? .5 : 0; }
  printf("budget %d: ", BUD); printf("%s %d against %d: %d games, wins %.1f%%;", v[1], R[lv[0]], R[lv[1]], n, 100 * w / n); for (int p = 0; p < 2; p++) printf(" [%d: score %.1f bingos %.2f exchanges %.2f tiles %.2f]", R[lv[p]], s[p] / n, bi[p] / n, ex[p] / n, tl[p] / pl[p]); puts(""); }
