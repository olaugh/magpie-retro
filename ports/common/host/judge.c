/* The simulation as a judge of plays, for tools/judge.py to compare with native MAGPIE. judge DICT FROM TO PLIES: a position from each game, the five best
   plays and a weaker player's, and what the simulation says of them after 25 .. 3200 samples (win% and points ahead of now) */
#include <stdio.h>
#include <stdlib.h>
#include "../game.h"
#include "../sim.h"
u8 v_pad(void) { return 0; }
u8 *lexmem, *lvsmem, *wkmem; static u8 *rdf(const char *d, const char *e) { char n[200]; sprintf(n, "build/%s.%s", d, e); FILE *f = fopen(n, "rb"); long z; u8 *b; fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); b = malloc(z); fread(b, 1, z, f); fclose(f); return b; }
static char ch(u8 t) { return t & BLANK ? 96 + (t & 31) : 64 + (t & 31); }
static void play(const Play *p) { int r = p->sq >> 4, c = p->sq & 15; if (p->dir == PASS) { printf("pass"); return; } if (p->dir == EXCHANGE) { printf("ex "); for (int i = 0; i < p->n; i++) putchar(p->t[i] ? 64 + p->t[i] : '?'); return; }
  if (p->dir) printf("%c%d ", 'A' + c, r + 1); else printf("%d%c ", r + 1, 'A' + c); for (int i = 0; i < p->len; i++) { u8 q = p->sq + (p->dir ? i * 16 : i); putchar(ch(p->t[i] ? p->t[i] : let[0][q])); } }
int main(int c, char **v) { int a = atoi(v[2]), b = atoi(v[3]); lexmem = rdf(v[1], "gen.lex"); lvsmem = rdf(v[1], "gen.lvs"); wkmem = rdf(v[1], "wk");
  for (int g = a; g < b; g++) { game_new(g + 1, 0); int stop = g * 7 % 20, done = 0; for (int k = 0; !G.over; k++) { int p = G.turn; game_ready(); wanted = 5; generate(); Play best = top[0];
      if (k >= stop && !done && ntop > 1 && inbag > 1) { static Play t[6]; int n = ntop, in = -1, bag = inbag; static u8 me[27]; for (int i = 0; i < 27; i++) me[i] = rk[i]; for (int i = 0; i < n; i++) t[i] = top[i]; nseed = g * 91 + 7; nerf = 3; wanted = 1; game_ready(); generate(); nerf = 0; Play h = top[0]; for (int i = 0; i < n; i++) if (same_play(&t[i], &h)) in = i; if (in < 0) { in = n; t[n++] = h; }
        printf("G %d %d %d\nC ", g, bag, in); for (int r = 0; r < 15; r++) { int e = 0; for (int q = 0; q < 15; q++) { u8 x = let[0][r * 16 + q]; if (!x) e++; else { if (e) printf("%d", e); e = 0; putchar(ch(x)); } } if (e) printf("%d", e); putchar(r < 14 ? '/' : ' '); } for (int i = 0; i < 27; i++) for (int j = 0; j < me[i]; j++) putchar(i ? 64 + i : '?'); printf("/ %d/%d 0\n", G.score[p], G.score[1 - p]); printf("M "); for (int i = 0; i < n; i++) { if (i) printf(", "); play(&t[i]); } printf("\nE"); for (int i = 0; i < n; i++) printf(" %d", t[i].eq); puts("");
        inbag = bag; rack_set(me); sim.plies = atoi(v[4]); sim_start(k, G.score[p] - G.score[1 - p]); for (int i = 0; i < n; i++) sim_add(&t[i]); if (getenv("JUDGE")) sim.judged = in; int cp[] = {25, 50, 100, 200, 400, 800, 3200}; for (int q = 0; q < 7; q++) { while (sim.n < cp[q] && sim_step()) ; printf("S %d", cp[q]); for (int i = 0; i < n; i++) printf(" %.2f,%.2f,%d", sim.win[i] / 2.5 / sim.cnt[i], sim.eq[i] / 8. / sim.cnt[i], sim.cnt[i]); puts(""); }
        board_stash(0); inbag = bag; rack_set(me); done = 1; game_ready(); }
      game_commit(&best); } } }
