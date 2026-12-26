/* heatcheck DATADIR/ HEAT.LOG... [cut]: the heat maps the test build wrote down, counted again on the Mac from the same samples by other means: not from the plays that heat.c is told of,
   but from the board, looked at before and after each tile play, with a turn for each search. Then, with "cut", simulations of its own whose samples are interrupted at random */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "app.h"
#include "sim.h"
#include "heat.h"
#include "data.h"
#include "wmp.h"
#include "../heatlog.h"
static struct { int turns, n[64]; u8 sq[64][16]; } spy; static u32 chance; static u32 rx = 77; static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
static void spy_play(const Play *q) { u8 b[256]; int i, k = spy.turns; memcpy(b, let[0], 256); board_play(q); if (!k || k > 63) return; for (i = 0; i < 240; i++) if (let[0][i] && !b[i]) spy.sq[k][spy.n[k]++] = i; }
static void spy_generate(void) { if (chance && !R(chance)) { if (R(2)) { simcut = 1; return; } generate(); simcut = 1; return; } generate(); spy.turns++; if (spy.turns < 64) spy.n[spy.turns] = 0; }
#define board_play spy_play
#define generate spy_generate
#include "../../shared/sim.c"
#undef board_play
#undef generate
u16 v_ticks(void) { return 0; } void think_tick(void) { } u8 data_stop; u8 you, plies; Summary sum; static Best rb[MAXTURNS]; static Kept kp[MAXTURNS]; Best *best_of(u8 n) { return rb + n; } void v_kept(Kept *k, u8 i, u8 s) { if (s) kp[i] = *k; else *k = kp[i]; } void best_keep(u8 n) { (void)n; }
static Heat mine, theirs; static u8 nospace; Heat *heat_room(u8 t) { (void)t; return nospace ? 0 : &theirs; }
static void count(Heat *h, int a) { int k, i; h->cnt[a]++; for (k = 1; k <= spy.turns && k <= h->plies; k++) { h->turns[a][k - 1]++; for (i = 0; i < spy.n[k]; i++) { h->c[a][k - 1][0][spy.sq[k][i]]++; if (spy.n[k] == 7) h->c[a][k - 1][1][spy.sq[k][i]]++; } } }
/* the colors' levels against MAGPIEdx's own arithmetic, in floating point */
static int levels(const Heat *h) { int a, k, b, i, bad = 0; u8 lv[240]; for (a = 0; a < h->arms; a++) for (k = 0; k < h->plies; k++) for (b = 0; b < 2; b++) { const u16 *c = h->c[a][k][b]; int hot = 0; for (i = 0; i < 240; i++) if (c[i] > hot) hot = c[i]; bad += heat_levels(h, a, k, b, lv) != hot; for (i = 0; i < 240; i++) { double l = hot ? (double)c[i] / hot : 0; int w = l < .04 ? 0 : 1 + (int)floor((l - .04) / .96 * (HEATS - 1) + .5 + 1e-9); bad += w != lv[i]; } } return bad; }
static int differ(const Heat *a, const Heat *b) { int n = 0; n += a->turn != b->turn || a->plies != b->plies || a->arms != b->arms; n += memcmp(a->cnt, b->cnt, sizeof a->cnt) != 0; n += memcmp(a->turns, b->turns, sizeof a->turns) != 0; n += memcmp(a->c, b->c, sizeof a->c) != 0; return n; }
int main(int c, char **v) { static HeatLog r; int f, lex = -1, bad = 0, maps = 0, cutn = 0, cuts = 0; long samples = 0, plays = 0, tiles = 0, sevens = 0, shortn = 0; data_dir = v[1];
  for (f = 2; f < c; f++) { FILE *h; int cutting = !strcmp(v[c - 1], "cut"); if (!strcmp(v[f], "cut")) break; h = fopen(v[f], "rb"); if (!h) { printf("%s: not there\n", v[f]); bad++; continue; }
    while (fread(&r, sizeof r, 1, h) == 1) { int a, k, i; s16 lead; if (r.magic != HLOG || r.size != sizeof r) { puts("not ours"); return 1; } if (r.lex != lex || r.map != wmp_on) { lex = r.lex; if (!data_load(lex ? "CSW24" : "NWL23", r.map, 0)) return 1; }
      G = r.g; you = r.you; game_goto(r.turn); lead = shown[G.turn ^ ((G.n - r.turn) & 1)]; lead -= shown[1 - (G.turn ^ ((G.n - r.turn) & 1))]; sim.plies = r.h.plies; nospace = 1; sim_start(r.turn, lead); for (a = 0; a < r.h.arms; a++) sim_add(&r.h.p[a]);
      memset(&mine, 0, sizeof mine); mine.turn = r.turn; mine.plies = r.h.plies; mine.arms = r.h.arms; for (a = 0; a < r.h.arms; a++) for (k = r.h.from[a]; k < r.h.from[a] + r.h.cnt[a]; k++) { spy.turns = 0; simcut = 0; chance = 0; if (!sample(a, k)) { puts("a sample failed"); bad++; } count(&mine, a); samples++; }
      if (differ(&mine, &r.h)) { bad++; printf("WRONG: the map of turn %d differs\n", r.turn); } i = levels(&r.h); if (i) { bad++; printf("WRONG: %d levels of turn %d\n", i, r.turn); } maps++;
      for (a = 0; a < r.h.arms; a++) for (k = 0; k < r.h.plies; k++) { plays += r.h.turns[a][k]; shortn += r.h.cnt[a] - r.h.turns[a][k]; for (i = 0; i < 240; i++) { tiles += r.h.c[a][k][0][i]; sevens += r.h.c[a][k][1][i]; } }
      /* interrupted ones, through sim_step and heat.c, with 1 to 5 turns */
      if (cutting && maps % 3 == 0) { int n = 0, goal_ = 150, lost = 0; board_stash(0); G = r.g; game_goto(r.turn); nospace = 0; sim.plies = 1 + maps / 3 % 5; sim_start(r.turn, lead); for (a = 0; a < r.h.arms; a++) sim_add(&r.h.p[a]); memset(&mine, 0, sizeof mine); mine.turn = r.turn; mine.plies = sim.plies; mine.arms = sim.arms; chance = 9; memset(&theirs, 0xAA, sizeof theirs);
        while (n < goal_) { if (n == goal_ / 2 && !lost) { lost = 1; memset(&theirs, maps & 1 ? 0 : 0xAA, sizeof theirs); memset(mine.cnt, 0, sizeof mine.cnt); memset(mine.turns, 0, sizeof mine.turns); memset(mine.c, 0, sizeof mine.c); }        /* the map is lost, the sums are not */ a = sim_next(); if (!nb0 && sim.cnt[a]) break; spy.turns = 0; simcut = 0; if (sim_step()) { count(&mine, a); n++; } else cuts++; } chance = 0; simcut = 0; cutn++; if (n) { for (i = a = 0; a < sim.arms; a++) if ((mine.cnt[a] != 0) != (heat_of(a) != 0)) i = 1; if (i || differ(&mine, &theirs)) { bad++; printf("WRONG: interrupted, the map of turn %d differs\n", r.turn); } } }
    } fclose(h); }
  printf("%d maps counted again: %ld samples, %ld turns (%ld cut off by the game's end), %ld tiles, %ld of them in bingos; %d simulations with %d interrupted samples; %d WRONG\n", maps, samples, plays, shortn, tiles, sevens, cutn, cuts, bad); return bad != 0; }
