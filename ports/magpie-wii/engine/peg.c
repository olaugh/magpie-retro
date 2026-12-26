/* See peg.h. A case is a set of tiles that could be in the bag. For plays that empty the bag, both racks are then known: mine is my rack and the drawn tiles less the play, so all plays of a case share the solver's lists and its table.
   A play that leaves tiles in the bag (a pass; one tile, when two are there) is answered by the other side's best static play, and the endgame follows. If tiles are left even then, the other side is taken to have them */
#include <string.h>
#include "engine.h"
#include "platform.h"
#include "eg.h"
#include "peg.h"
#include "game.h"
u8 same_play(const Play *a, const Play *b);
#define SCEN 100
Peg peg; PegCand pegc[PEGC]; void (*peg_news)(void); u32 (*peg_clock)(void); u32 peg_time;
typedef struct { u8 in[4], w; } Case; static Case cs[SCEN]; static u8 ncs, k_;           /* the tiles in the bag, how many ways */
typedef struct { s16 v; s8 c; u8 ex, dp; } Cell; static Cell cell[PEGC][SCEN]; static u16 row[PEGC];  /* v: my points against the other's from here on; c: 2 won, 1 even, 0 lost; ex: 1 the outcome is proven, 2 the points as well */
static u8 un[27], me0[27]; static s16 lead_; static u8 halt; static void put(u8 *a, const u8 *b) { memcpy(a, b, 27); }
static u16 choose(u8 n, u8 k) { return k == 0 ? 1 : k == 1 ? n : k == 2 ? n * (n - 1) / 2 : n * (n - 1) * (n - 2) / 6; }
static void cases(u8 from, u8 n, u8 *t, u16 w) { u8 i, k; if (n == k_) { if (ncs < SCEN) { memcpy(cs[ncs].in, t, 4); cs[ncs++].w = w; } return; } for (i = from; i < 27; i++) for (k = 1; k <= un[i] && n + k <= k_; k++) { u8 j; for (j = 0; j < k; j++) t[n + j] = i; cases(i + 1, n + k, t, w * choose(un[i], k)); } }
/* the standing of a play over all cases */
static void sum_(PegCand *q, u16 r) { u8 i; q->win = 0; q->gain = 0; q->open = 0; for (i = 0; i < ncs; i++) { Cell *c = &cell[r][i]; q->win += c->c * cs[i].w; q->gain += (s32)(c->v + lead_) * cs[i].w; if (!c->ex) q->open++; } }
static u8 better(const PegCand *a, const PegCand *b) { return a->win != b->win ? a->win > b->win : a->gain != b->gain ? a->gain > b->gain : a->key > b->key; }
static void order(int n) { int i, j; for (i = 0; i < n; i++) sum_(&pegc[i], row[i]); for (i = 1; i < n; i++) { PegCand x = pegc[i]; u16 r = row[i]; for (j = i; j && better(&x, &pegc[j - 1]); j--) { pegc[j] = pegc[j - 1]; row[j] = row[j - 1]; } pegc[j] = x; row[j] = r; } }
extern s16 eg_two(const Play *q, const Play *r, int depth, int a, int b, u8 *exact);
/* a play that leaves tiles in the bag: over the ways the case's tiles can lie, the drawn ones first */
#define NMEMO 256
static struct { u16 cand; u8 key[7]; Play r; } memo[NMEMO]; 
static const Play *answer(const Play *q, u16 cand, const u8 *opp, u8 left) { u8 i, n = 0, t; static u8 key[8]; u32 h = cand * 77u; for (i = 0; i < 27; i++) for (t = opp[i]; t; t--) key[n++] = i; for (i = 0; i < 7; i++) h = (h ^ key[i]) * 0x01000193u; h = (h ^ h >> 13) & (NMEMO - 1);
  if (memo[h].cand == cand + 1 && !memcmp(memo[h].key, key, 7)) return &memo[h].r; { u8 z[27]; memset(z, 0, 27); put(orack, z); inbag = left; if (q->dir <= DOWN) board_play(q); rack_set(opp); wanted = 1; generate(); memo[h].cand = cand + 1; memcpy(memo[h].key, key, 7); memo[h].r = top[0]; if (memo[h].r.dir == EXCHANGE) memo[h].r.dir = PASS; eg_board(); } return &memo[h].r; }
static int partly(const Play *q, u16 cand, u8 s, int depth, int a, int b, u8 *exact) { u8 used = q->dir <= DOWN ? q->n : 0, i, me[27], op[27], first, n = 0, ex; s32 v = 0; const Case *c = &cs[s]; *exact = 0; (void)a; (void)b;
  for (i = 0; i < k_; i++) { if (i && c->in[i] == c->in[i - 1] && used) continue; put(me, me0); put(op, un); { u8 j, w = 1; for (j = 0; j < k_; j++) op[c->in[j]]--; if (used) { me[c->in[i]]++; if (k_ == 2 && c->in[0] == c->in[1]) w = 2; } { const Play *r = answer(q, cand, op, k_ - used); int x; for (j = 0; j < k_; j++) if (!used || j != i) op[c->in[j]]++; eg_racks(me, op); x = eg_two(q, r, depth, -2000, 2000, &ex); if (x == EG_NONE) return EG_NONE; v += x * w; n += w; } } if (!used) break; }
  return v >= 0 ? (v + n / 2) / n : -((-v + n / 2) / n); }
/* one cell. sure: only who wins */
static u8 look(int i, u8 s, int depth, u8 sure) { Cell *c = &cell[row[i]][s]; const Play *q = &pegc[i].p; int v, a = -2000, b = 2000; u8 ex; if (c->ex >= (sure ? 1 : 2) || (sure && c->dp >= depth)) return 1; if (sure) { a = -lead_ - 1; b = -lead_ + 1; }
  if (q->dir <= DOWN && q->n >= k_) { v = eg_play(q, depth, a, b, &ex); } else { v = partly(q, row[i], s, depth, a, b, &ex); { u8 me[27], op[27], j; put(me, me0); put(op, un); for (j = 0; j < k_; j++) { me[cs[s].in[j]]++; op[cs[s].in[j]]--; } if (v != EG_NONE) eg_racks(me, op); } }
  if (v == EG_NONE) return 0; c->c = v + lead_ > 0 ? 2 : v + lead_ == 0 ? 1 : 0; if (!sure || q->n < k_) c->v = v; else if ((c->v + lead_ > 0) != (c->c == 2)) c->v = v;      /* the bound is nearer than the old guess */
  c->dp = depth; if (ex) c->ex = sure ? 1 : 2; return 1; }
static void racks(u8 s) { u8 me[27], op[27], j; put(me, me0); put(op, un); for (j = 0; j < k_; j++) { me[cs[s].in[j]]++; op[cs[s].in[j]]--; } eg_racks(me, op); }
/* the play in front first, all its cases so deep; if it falls behind, the next one that is in front. So when time runs out the one in front is never there only because it has not been looked at */
static u8 leader(int n, int depth) { u8 s; for (s = 0; s < ncs; ) { Cell *c = &cell[row[0]][s]; if (c->ex || c->dp >= depth) { s++; continue; } racks(s); if (!look(0, s, depth, 1)) return 0; sum_(&pegc[0], row[0]); if (n > 1 && better(&pegc[1], &pegc[0])) { order(n); if (peg_news) peg_news(); s = 0; } else s++; } return 1; }
/* the first n plays, all cases, so deep */
static u8 stage(int n, int depth, u8 sure) { u8 s; int i; u32 t0 = peg_clock ? peg_clock() : 0; if (sure && !leader(n, depth)) return 0; for (s = 0; s < ncs; s++) { racks(s); if (eg_stop && eg_stop()) return 0;
    for (i = 0; i < n; i++) if (!look(i, s, depth, sure)) return 0;
    if (depth == 1 && peg_time && peg_clock) { u32 one = (peg_clock() - t0) / (s + 1); while (n > 12 && one * ncs > peg_time / 3) { n = n * 2 / 3; one = one * 2 / 3; } if (n < peg.n) { peg.n = n; } }
    peg.scen = s + 1; if (peg_news) peg_news(); }
  for (i = 0; i < n; i++) pegc[i].depth = depth; return 1; }
extern s16 lval[128];
u8 peg_run(s16 lead) { static Play cand[PEGC]; static s16 key[PEGC]; static Play best[MAXTOP]; static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; u8 t[4], i, nb, bag0 = inbag, or0[27]; int n = 0, j, x, d; static const u8 K[] = {24, 12, 8, 6, 5, 4, 4, 4, 4, 3, 3, 3};
  k_ = inbag; if (!k_ || k_ > PEGMAX) return 0; lead_ = lead; put(me0, rk); put(or0, orack); for (i = 0; i < 27; i++) un[i] = dist[i] - rk[i]; for (i = 0; i < 240; i++) if (let[0][i]) un[let[0][i] & BLANK ? 0 : let[0][i]]--; { u8 z = 0; for (i = 0; i < 27; i++) z += un[i]; if (z != 7 + k_) return 0; }
  memset(&peg, 0, sizeof peg); ncs = 0; cases(0, 0, t, 1); for (i = 1; i < ncs; i++) { Case c = cs[i]; u8 y; for (y = i; y && cs[y - 1].w < c.w; y--) cs[y] = cs[y - 1]; cs[y] = c; } for (i = 0; i < ncs; i++) peg.cases += cs[i].w; memset(memo, 0, sizeof memo);
  wanted = MAXTOP; generate(); nb = ntop; memcpy(best, top, nb * sizeof(Play)); if (!nb) return 0; if (best[0].dir == PASS) { ntop = 1; return 1; }
  eg_begin(0); { u8 z[27]; memset(z, 0, 27); for (j = 0, i = 0; i < 27 && j < 7; i++) { u8 m = un[i]; while (m && j < 7) { z[i]++; m--; j++; } } eg_racks(me0, z); }
  for (i = 0; i < nb; i++) if (best[i].dir != EXCHANGE && (best[i].dir <= DOWN)) { pegc[n].p = best[i]; pegc[n].key = best[i].eq; n++; }
  if (k_ == 1) { int m = eg_plays(cand, key, PEGC, me0, 0); for (j = 0; j < m && n < PEGC - 1; j++) { for (x = 0; x < nb; x++) if (cand[j].sq == best[x].sq && cand[j].dir == best[x].dir && cand[j].len == best[x].len && !memcmp(cand[j].t, best[x].t, 16)) break; if (x == nb) { pegc[n].p = cand[j]; pegc[n].key = -10000 + cand[j].score; n++; } } }
  /* with two tiles in the bag there are up to 36 cases: only the best static plays, and no pass, for whose answer a static play is too weak a guess */
  if (k_ == 1 || !n) { memset(&pegc[n].p, 0, sizeof(Play)); pegc[n].p.dir = PASS; pegc[n].key = -20000; n++; } else if (n > 40) n = 40; peg.n = n; memset(cell, 0, sizeof cell); for (j = 0; j < n; j++) { row[j] = j; for (i = 0; i < ncs; i++) { cell[j][i].v = -2000; } }
  /* greedy playouts for all: those not reached stay behind */
  d = stage(n, 1, 0); if (!d && !peg.scen) { /* no time for one case: the best static play */ for (j = 0; j < n; j++) if (same_play(&pegc[j].p, &best[0])) { PegCand c = pegc[0]; pegc[0] = pegc[j]; pegc[j] = c; } } else { if (!d) for (i = peg.scen; i < ncs; i++) for (j = 0; j < n; j++) { cell[j][i].v = 0; cell[j][i].c = 0; } order(n); }
  if (d) for (x = 0; x < 12; x++) { int m = K[x] < n ? K[x] : n, open = 0; peg.stage = x + 1; if (!stage(m, x ? 2 * x + 2 : 3, 1)) { order(m); break; } order(m); for (j = 0; j < m; j++) open += pegc[j].open; if (peg_news) peg_news(); if (!open) { peg.proven = 1; /* who wins is known: now the points, for those that win as often as the best */ for (j = 1; j < m && pegc[j].win == pegc[0].win; j++) ; if (j > 1 && !stage(j, 2 * x + 2, 0)) { order(j); break; } if (j > 1) order(j); break; } }
  eg_end(); put(orack, or0); inbag = bag0; rack_set(me0); top[0] = pegc[0].p; ntop = 1; top[0].eq = pegc[0].key; return 1; }
