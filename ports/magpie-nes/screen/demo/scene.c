/* scene LEX LVS GAME.gcg OUTDIR: the games the demo starts with, as the cartridge keeps them (structures without gaps): the three positions of samplepos and the
   whole game, analyzed and simulated by the desktop engine with the whole dictionary */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma pack(1)
#include "../../../common/app.h"
#include "../../../common/sim.h"
u8 *lexmem, *lvsmem, *wkmem; static u8 *rdf(const char *n) { FILE *f = fopen(n, "rb"); if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); long z = ftell(f); rewind(f); u8 *b = malloc(z); fread(b, 1, z, f); fclose(f); return b; }
u8 you, plies = 2, phase; Summary sum; Kept kk[MAXTURNS / 2]; Best bb[MAXTURNS]; Best *best_of(u8 n) { return bb + n; } void v_kept(Kept *k, u8 i, u8 save) { if (save) kk[i] = *k; else *k = kk[i]; } void v_keep(void) {} u16 v_ticks(void) { return 0; } u8 hz = 60; void think_tick(void) {}
typedef struct { int who; char rack[9], at[5], w[17]; int score; } L; static L t[60]; static int nt;
static void rackof(u8 *r, const char *s) { memset(r, 0, 27); for (; *s; s++) r[*s == '?' ? 0 : *s - 64]++; }
static void state(int upto, int me) { static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; int i, j; memset(&G, 0, sizeof G); game_new(1, t[0].who ^ me); 
  for (i = 0; i <= upto; i++) { int p = t[i].who ^ me; char left[9]; rackof(G.rack[p], t[i].rack); if (i + 1 < nt) rackof(G.rack[1 - p], t[i + 1].rack); else rackof(G.rack[1 - p], "?"); if (i == upto && upto < nt) break; if (i == nt) break;
    Play q; memset(&q, 0, sizeof q); game_ready(); if (t[i].at[0] == '-') { q.dir = EXCHANGE; for (j = 1; t[i].at[j]; j++) q.t[q.n++] = t[i].at[j] - 64; q.len = q.n; q.eq = leave_after(&q); }
    else { u8 sq[7], tl[7], n = 0; int down = t[i].at[0] >= 'A', r, c; if (down) { c = t[i].at[0] - 'A'; r = atoi(t[i].at + 1) - 1; } else { r = atoi(t[i].at) - 1; c = t[i].at[strlen(t[i].at) - 1] - 'A'; } for (j = 0; t[i].w[j]; j++) if (t[i].w[j] != '.') { char ch = t[i].w[j]; sq[n] = down ? (r + j) << 4 | c : r << 4 | (c + j); tl[n++] = ch >= 'a' ? BLANK | (ch - 96) : ch - 64; }
      int e = check_play(sq, tl, n, &q); if (e != OK || q.score != t[i].score) { printf("turn %d %s %s: %d, %d points, not %d\n", i + 1, t[i].at, t[i].w, e, q.score, t[i].score); exit(1); } }
    game_commit(&q); if (i + 1 == nt) break; }
  if (upto < nt) { int c[27], n = 0; for (i = 0; i < 27; i++) c[i] = dist[i] - G.rack[0][i] - G.rack[1][i]; for (i = 0; i < 240; i++) if (let[0][i]) c[let[0][i] & BLANK ? 0 : let[0][i]]--; for (i = 0; i < 27; i++) for (; c[i] > 0; c[i]--) G.bag[n++] = i; if (n != G.nbag) { printf("%d in the bag, not %d\n", n, G.nbag); exit(1); } for (i = n - 1; i > 0; i--) { j = rnd(i + 1); u8 x = G.bag[i]; G.bag[i] = G.bag[j]; G.bag[j] = x; } } }
static void out(const char *d, const char *n, const void *p, int z) { char f[300]; sprintf(f, "%s/%s", d, n); FILE *o = fopen(f, "wb"); fwrite(p, 1, z, o); fclose(o); }
int main(int c, char **v) { lexmem = rdf(v[1]); lvsmem = rdf(v[2]); char l[200]; FILE *f = fopen(v[3], "r"); while (fgets(l, 200, f)) { if (l[0] != '>') continue; L *x = t + nt; char a[20], s[20]; x->who = l[2] - '1'; if (sscanf(l + 5, "%8s %19s %19s", x->rack, a, s) != 3 || x->rack[0] == '(') continue; strcpy(x->at, a); if (a[0] != '-') { strcpy(x->w, s); sscanf(l + 5, "%*s %*s %*s %d", &x->score); } nt++; }
  static const int at[3] = {15, 22, 4}; int i, k; if (sizeof(Game) != 2754 || sizeof(Best) != 121 || sizeof(Kept) != 88) { puts("sizes"); return 1; }
  for (i = 0; i < 3; i++) { state(at[i], t[at[i]].who); char n[20]; sprintf(n, "g%d.bin", i); out(v[4], n, &G, sizeof G); printf("position %d: turn %d, %d to %d, %d in the bag\n", i + 1, G.n + 1, G.score[0], G.score[1], G.nbag); }
  state(nt, 0); if (!G.over) { puts("not over"); return 1; } printf("the game: %d turns, %d to %d\n", G.n, G.score[0], G.score[1]); judge_clear();
  for (i = 0; i < G.n; i++) { if (t[i].who) continue; endtry = MAXTOP; endrev = 200; game_analyze(i, NBEST); bb[i].n = ntop; for (k = 0; k < ntop; k++) bb[i].p[k] = top[k]; judge_static(i); if (G.j[i].how != J_SOLVED) { judge_load(i); while (sim.n < 400 && sim_step()) ; judge_save(); } printf("turn %2d: rank %d, win %d.%d%%, %d eighths, grade %d, %d iters\n", i + 1, G.t[i].rank, G.j[i].w / 10, G.j[i].w % 10, G.j[i].p, grade(i), G.j[i].n); }
  game_goto(G.n); out(v[4], "g3.bin", &G, sizeof G); out(v[4], "best.bin", bb, sizeof bb); out(v[4], "kept.bin", kk, sizeof kk); return 0; }
