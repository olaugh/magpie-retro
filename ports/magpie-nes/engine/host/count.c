/* count WORDS LV8 FROM TO: what the twin's search does a turn, by blanks. Games of the engine with itself, one play wanted; two blanks try 12 letters */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); if (z) *z = y; return b; }
u8 *wkmem; static u8 *lv8; s16 leaf_at(u32 i) { return (s16)((signed char)lv8[i] * 4); } const u8 *nw; u32 nwplane; u8 nwregions; extern u8 blanks;
u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_score, n_starts, n_span, n_prearcs, n_cut; static u32 *cn[10] = {&n_arcs, &n_prearcs, &n_pre, &n_test, &n_hit, &n_lay, &n_score, &n_starts, &n_span, &n_cut}; static const char *nm[10] = {"arcs", "level arcs", "entries", "tests", "hits", "laid", "scored", "starts", "bound steps", "cut"};
int main(int c, char **v) { long z; double s[3][10] = {{0}}, m[3][10] = {{0}}; int k[3] = {0}, g, i, w; nw = rdf(v[1], &z); nwplane = z / 3; nwregions = (nwplane + 65535) >> 16; lv8 = rdf(v[2], 0);
  for (g = atoi(v[3]); g < atoi(v[4]); g++) { game_new(g + 1, 0); while (!G.over) { game_ready(); for (i = 0; i < 10; i++) *cn[i] = 0; w = rk[0]; blanks = w > 1 ? 12 : 0; wanted = 1; generate(); blanks = 0; k[w]++; for (i = 0; i < 10; i++) { s[w][i] += *cn[i]; if (*cn[i] > m[w][i]) m[w][i] = *cn[i]; } game_commit(&top[0]); } }
  for (w = 0; w < 3; w++) { printf("%d blanks (%d):", w, k[w]); for (i = 0; i < 10; i++) printf(" %s %.0f (%.0f)", nm[i], s[w][i] / k[w], m[w][i]); puts(""); } return 0; }
