/* what a blank tried as only its likeliest letters costs and saves: blank FROM TO, over full-power games */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../game.h"
u8 v_pad(void) { return 0; } u8 *lexmem, *lvsmem, *wkmem; static u8 *rdf(const char *n) { FILE *f = fopen(n, "rb"); long z; u8 *b; fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); b = malloc(z); fread(b, 1, z, f); fclose(f); return b; }
int main(int c, char **v) { static const int K[7] = {1, 2, 3, 4, 6, 8, 12}; double st[3][8] = {0}, lo[3][8] = {0}, mx[3][8] = {0}; int n[3] = {0}, hit[3][8] = {0}, bad = 0; lexmem = rdf("build/NWL23.gen.lex"); lvsmem = rdf("build/NWL23.gen.lvs");
  for (int g = atoi(v[1]); g < atoi(v[2]); g++) { game_new(g + 1, g & 1); while (!G.over) { game_ready(); wanted = 1; blanks = 0; generate(); Play best = top[0]; int b = rk[0]; if (b) { n[b]++; st[b][7] += steps; if (steps > mx[b][7]) mx[b][7] = steps;
          for (int j = 0; j < 7; j++) { blanks = K[j]; generate(); blanks = 0; double l = (best.eq - top[0].eq) / 8.; if (l < 0) bad++; lo[b][j] += l; hit[b][j] += l == 0; st[b][j] += steps; if (steps > mx[b][j]) mx[b][j] = steps;
            if (top[0].dir <= DOWN) { u8 s[7], t[7]; int m = 0; Play q; for (int i = 0; i < top[0].len; i++) if (top[0].t[i]) { s[m] = top[0].sq + (top[0].dir ? i * 16 : i); t[m++] = top[0].t[i]; } Play x = top[0]; int e = check_play(s, t, m, &q); if (e || q.eq != x.eq || q.score != x.score) bad++; } } }
      game_commit(&best); } }
  for (int b = 1; b < 3; b++) { printf("%d blank%s, %d turns: all letters %.0f steps, worst %.0f\n", b, b > 1 ? "s" : "", n[b], st[b][7] / n[b], mx[b][7]); for (int j = 0; j < 7; j++) printf("  %2d letters: same play %.0f%%, loses %.2f points, steps %.0f%% of all, worst %.0f\n", K[j], 100. * hit[b][j] / n[b], lo[b][j] / n[b], 100 * st[b][j] / st[b][7], mx[b][j]); } printf("%d wrong\n", bad); }
