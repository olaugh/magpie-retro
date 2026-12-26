/* pos WORDS LVS WK FROM TO FILE: boards of games the frozen engine plays with itself, and on every board nine racks: the game's own, and drawn ones, with no blank, one or two,
   whole and at the end of the game, with a blank as a few letters, and the players of a rating. Built with common/engine.c (FROZEN) it writes what it finds: the equities of the
   best plays, and a sum over the cross sets; built with this engine it searches the same and compares */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
extern u8 blanks;
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); if (fread(b, 1, y, f) != y) exit(1); fclose(f); if (z) *z = y; return b; }
#ifdef FROZEN
u8 *lexmem, *lvsmem, *wkmem;
static void load(char **v) { lexmem = rdf(v[1], 0); lvsmem = rdf(v[2], 0); wkmem = rdf(v[3], 0); }
#else
static u8 *lv; u8 *wknow, leaf5 = 1; s16 *leaves; u8 *g2; u32 rootF, rootB; extern u32 *sets2; extern void *rest2;
u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_back, n_span, n_prearcs, n_crarcs; static u32 *cn[11] = {&n_arcs, &n_prearcs, &n_pre, &n_test, &n_hit, &n_lay, &n_rec, &n_starts, &n_back, &n_span, &n_crarcs}; static const char *nm[11] = {"arcs", "level arcs", "entries", "tests", "hits", "tiles laid", "records", "starts", "of them ends", "bound steps", "cross arcs"};
s16 leafv(u32 i) { return (s16)(lv[i * 2] << 8 | lv[i * 2 + 1]); }
#define BE(p) ((u32)(p)[0] << 24 | (p)[1] << 16 | (p)[2] << 8 | (p)[3])
static void load(char **v) { g2 = rdf(v[1], 0); rootF = BE(g2 + 4); rootB = getenv("ONE") ? 0 : BE(g2 + 8); lv = rdf(v[2], 0); wknow = rdf(v[3], 0); sets2 = malloc(8 * 6000); rest2 = malloc(2 * 24 * 6000);  }
#endif
static FILE *f; static long npos, bad, kinds[9], kb[9]; static int game;
static void out(const void *p, int n, int kind) {
#ifdef FROZEN
  fwrite(p, 1, n, f);
#else
  static u8 b[400]; if (fread(b, 1, n, f) != n) { puts("file ends"); exit(1); } if (memcmp(b, p, n)) { bad++; if (kind < 9) kb[kind]++; if (bad < 6) { int i; printf("game %d turn %d kind %d:", game, G.n, kind); if (n < 100) for (i = 0; i < n / 2; i++) printf(" %d/%d", ((s16 *)p)[i], ((s16 *)b)[i]); puts(""); } }
#endif
}
static void look(const u8 *r, int kind, int want, int few, int level) { s16 e[17]; int i; npos++; kinds[kind]++; nerf = level; nseed = G.n * 77 + game; rack_set(r); wanted = want; blanks = few; generate(); blanks = 0; nerf = 0; memset(e, 0, sizeof e); e[0] = ntop; for (i = 0; i < ntop; i++) e[i + 1] = top[i].eq; out(e, sizeof e, kind); 
#ifndef FROZEN
  /* that the play is worth what it says, and may be played */
  for (i = 0; i < ntop; i++) if (top[i].dir <= DOWN) { u8 sq[7], t[7], n = 0, k; static Play q; for (k = 0; k < top[i].len; k++) if (top[i].t[k]) { sq[n] = top[i].dir ? top[i].sq + 16 * k : top[i].sq + k; t[n++] = top[i].t[k]; } nerf = level; k = check_play(sq, t, n, &q); nerf = 0; if (k || q.eq != top[i].eq || q.score != top[i].score) { printf("play %d of kind %d: error %d, %d %d, really %d %d\n", i, kind, k, top[i].eq, top[i].score, q.eq, q.score); bad++; break; } }
#endif
}
static u32 rs = 1; static u32 rn(u32 n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs % n; }
static void deal(u8 *un, u8 *r, int n, int bl) { int i, t, k = 0; memset(r, 0, 27); for (i = 1; i < 27; i++) k += un[i]; r[0] = bl; for (i = bl; i < n && k; i++) { t = rn(k--); { int z = 1; while (t >= un[z]) t -= un[z++]; un[z]--; r[z]++; } } }
int main(int c, char **v) { int a = atoi(v[4]), b = atoi(v[5]); static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; load(v); f = fopen(v[6],
#ifdef FROZEN
  "wb"
#else
  "rb"
#endif
  ); for (game = a; game < b; game++) { static Play p; game_new(game + 1, 0); rs = game * 2654435761u + 1; while (!G.over) { u8 un[27], w[27], r[27], o[27], bag, bl, i; int t; u32 h = 0;
      for (i = 0; i < 27; i++) un[i] = dist[i]; for (t = 0; t < 240; t++) if ((i = let[0][t]) != 0) un[i & BLANK ? 0 : i]--;
      for (t = 0; t < 512; t++) if (!let[0][t] && (t & 15) < 15 && (t & 255) < 240) h = h * 31 + csc[0][t] * 7 + crs[0][t]; out(&h, 4, 8);
      game_ready(); bag = inbag; memcpy(r, rk, 27); look(r, 0, 15, 0, 0); p = top[0];
#ifndef FROZEN
      if (fread(&p, sizeof p, 1, f) != 1) return 1;
#else
      fwrite(&p, sizeof p, 1, f);
#endif
      memcpy(w, un, 27); deal(w, r, 7, 0); if (inbag) look(r, 1, 1, 0, 0);
      if (inbag) { memcpy(w, un, 27); deal(w, r, 7, 1); look(r, 2, G.n & 1 ? 1 : 10, 0, 0); look(r, 5, 1, G.n % 3 == 0 ? 1 : G.n % 3 == 1 ? 4 : 8, 0); memcpy(w, un, 27); deal(w, r, 7, 2); if (rn(4) == 0) look(r, 3, 1, 0, 0); look(r, 5, 1, G.n % 3 == 0 ? 4 : G.n % 3 == 1 ? 1 : 8, 0);
        memcpy(w, un, 27); deal(w, r, 7, rn(3) == 0); look(r, 6, 1, 0, 1 + rn(4)); }
      /* near the end and at it: racks of 1 to 7, the bag empty or almost */
      if (onboard > 40) { int n = 1 + rn(7), m = 1 + rn(7); memcpy(w, un, 27); bl = rn(3); if (bl > n) bl = 0; deal(w, r, n, bl); deal(w, o, m, 0); inbag = 0; memcpy(orack, o, 27); look(r, 4, rn(2) ? 1 : 16, 0, 0); memcpy(w, un, 27); inbag = 1 + rn(8); deal(w, r, 7, rn(2)); look(r, 7, 1, 0, 0); }
      inbag = bag; game_ready(); game_commit(&p); } }
#ifndef FROZEN
  { static const char *w[9] = {"the games' own", "no blank", "one blank", "two blanks", "bag empty, 1-7 tiles, 0-2 blanks", "a blank as 1, 4 or 8 letters", "rated players", "1-8 in the bag", "cross sets"}; int i; printf("%ld searches, %ld differ\n", npos, bad); for (i = 0; i < 9; i++) if (kinds[i] || kb[i]) printf("  %6ld %s: %ld\n", kinds[i], w[i], kb[i]); }
  if (getenv("COUNT")) { int i; for (i = 0; i < 11; i++) printf(" %s %.0f", nm[i], (double)*cn[i] / npos); puts(""); }
#endif
  return bad != 0; }
