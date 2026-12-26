/* desk DICT WORDS LEAVES WK FROM TO FILE: what the small leaves cost. Built with -DTWIN (this engine's C twin) it plays games with itself and writes every play; built with common/engine.c as the other consoles have it,
   leaves of up to five tiles in 16 bits and all, it plays the same games turn by turn, looks for its own best play and values the twin's by its own leaves */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); if (z) *z = y; return b; }
u8 *wkmem; static u8 *lv; extern u8 blanks;
#ifdef TWIN
const u8 *nw; u32 nwplane; u8 nwregions; s16 leaf_at(u32 i) { return (s16)((signed char)lv[i] * 4); }
#else
u8 *lexmem; s16 leaf_at(u32 i) { return (s16)(lv[2 * i] << 8 | lv[2 * i + 1]); }
#endif
int main(int c, char **v) { long z; int g; FILE *f; static Play p; static long n[5], other[5], wrong; static double lost[5], worst[5];
#ifdef TWIN
  nw = rdf(v[2], &z); nwplane = z / 3; nwregions = (nwplane + 65535) >> 16; f = fopen(v[7], "wb");
#else
  lexmem = rdf(v[2], 0); f = fopen(v[7], "rb");
#endif
  lv = rdf(v[3], 0); wkmem = rdf(v[4], 0);
  for (g = atoi(v[5]); g < atoi(v[6]); g++) { game_new(g + 1, 0); while (!G.over) { game_ready(); blanks = 0; nerf = 0; wanted = 1; generate();
#ifdef TWIN
      p = top[0]; fwrite(&p, sizeof p, 1, f);
#else
      { static Play q; int k = !inbag ? 3 : rk[0] > 2 ? 2 : rk[0], i, m = 0; u8 sq[7], t[7]; s16 e; if (fread(&p, sizeof p, 1, f) != 1) return 1; if (p.dir <= DOWN) { for (i = 0; i < p.len; i++) if (p.t[i]) { sq[m] = p.sq + i * (p.dir ? 16 : 1); t[m++] = p.t[i]; } if (check_play(sq, t, m, &q) != OK || q.score != p.score) wrong++; e = q.eq; } else e = p.dir == EXCHANGE ? leave_after(&p) : p.eq;
        if (inbag > 7 || p.dir <= DOWN) { double d = (top[0].eq - e) / 8.; n[k]++; if (d > 0) { other[k]++; lost[k] += d; if (d > worst[k]) worst[k] = d; } if (d < 0) { printf("better than the best? game %d turn %d\n", g, G.n); wrong++; } } }
#endif
      game_commit(&p); } }
#ifndef TWIN
  { static const char *w[4] = {"no blank", "one blank", "two blanks", "bag empty"}; int k; printf("%s, games %s to %s: %ld plays wrong\n", v[1], v[5], v[6], wrong); for (k = 0; k < 4; k++) if (n[k]) printf("  %-10s %6ld turns: %4.1f%% another play, mean loss %.3f points a turn, worst %.1f\n", w[k], n[k], 100. * other[k] / n[k], lost[k] / n[k], worst[k]); }
#endif
  return 0; }
