/* The endgame of common/sim.c by itself, for the 5150: no simulation, no table of winning chances, and the board put aside by memcpy. The same plays in the same order, so the
   same answers. endticks: how long it may take, in v_ticks() (18.2 a second here), 0 any; it then ends with the best so far */
#include <string.h>
#include "game.h"
#include "sim.h"
#define REPLIES 5
volatile u8 endtry = 16, endrev = ENDBUDGET; u16 endticks; u8 endused, ownat; u16 v_ticks(void);
static u8 r[2][27], me0[27], opp0[27], calls, kon; static u16 endfrom; static u8 k1[2][512]; static u32 k4[2][256]; static Play reply[REPLIES], arm86[MAXTOP];
void board_stash(u8 save) { if (save) { memcpy(k1[0], let, 512); memcpy(k1[1], csc, 512); memcpy(k4, crs, sizeof k4); kon = onboard; } else { memcpy(let, k1[0], 512); memcpy(csc, k1[1], 512); memcpy(crs, k4, sizeof k4); onboard = kon; } }
/* p's play: tiles off the rack. Returns the tiles it holds */
static u8 carry_out(u8 p, const Play *q) { u8 i, t, n = 0, *k = r[p]; if (q->dir <= DOWN) { board_play(q); for (i = 0; i < q->len; i++) if ((t = q->t[i]) != 0) k[t & BLANK ? 0 : t]--; } for (i = 0; i < 27; i++) n += k[i]; return n; }
static u8 worth2(const u8 *k) { u8 i, j, v = 0; for (i = 0; i < 27; i++) for (j = k[i]; j; j--) v += points[i]; return v; }
static void seek(u8 p, u8 want) { memcpy(orack, r[1 - p], 27); inbag = 0; rack_set(r[p]); wanted = want; generate(); calls++; }
/* p moves, and both take what looks best until the end; sp: points for player 0 so far */
static s16 finish(u8 p, s16 sp) { static Play q; u8 passes = 0, t; for (;;) { seek(p, 1); if (simcut) return 0; q = top[0];
    if (q.dir == PASS) { if (++passes == 2) return sp - worth2(r[0]) + worth2(r[1]); } else { passes = 0; if (p) sp -= q.score; else sp += q.score; if (!carry_out(p, &q)) { t = worth2(r[1 - p]); return p ? sp - t - t : sp + t + t; } } p = 1 - p; } }
static u8 again(const Play *q) { board_stash(0); memcpy(r[0], me0, 27); memcpy(r[1], opp0, 27); return carry_out(0, q); }
static u8 spent(void) { if (calls >= endused) return 1; if (endticks && (u16)(v_ticks() - endfrom) > endticks) { endused = calls; return 1; } return 0; }
#define arm arm86
s16 endgame(Play *own, u8 budget) FAR { static s16 val[MAXTOP]; static u8 sure[MAXTOP]; u8 n, a, i, b, m, mine = 255; s16 v; static Play q; calls = 0; endused = budget; endfrom = v_ticks();
  memcpy(me0, rk, 27); memcpy(opp0, orack, 27); board_stash(1); wanted = own ? endtry - 1 : endtry; generate(); n = ntop; for (a = 0; a < n; a++) { arm[a] = top[a]; if (own && same_play(&top[a], own)) mine = a; } if (own && mine == 255) { mine = n; arm[n++] = *own; }
  for (a = 0; a < n; a++) { sure[a] = 0; if (a && a != mine && spent()) { val[a] = -32000; continue; } if (again(&arm[a])) val[a] = finish(1, arm[a].score); else { val[a] = arm[a].score + worth2(r[1]) * 2; sure[a] = 1; } }
  while (!spent()) { b = 0; for (a = 1; a < n; a++) if (val[a] > val[b]) b = a; if (sure[b]) break; again(&arm[b]); seek(1, REPLIES); m = ntop; for (i = 0; i < m; i++) reply[i] = top[i]; sure[b] = 1;
    for (i = 1; i < m && !spent(); i++) { again(&arm[b]); if (carry_out(1, &reply[i])) v = finish(0, arm[b].score - reply[i].score); else v = arm[b].score - reply[i].score - worth2(r[0]) * 2; if (v < val[b]) val[b] = v; } }
  for (a = 0; a < n; a++) if (val[a] > -4000) arm[a].eq = val[a] * 8; else arm[a].eq = -32000; if (own) own->eq = arm[mine].eq; q = arm[mine == 255 ? 0 : mine];
  ntop = 0; for (a = 0; a < n; a++) { for (i = ntop; i && top[i - 1].eq < arm[a].eq; i--) top[i] = top[i - 1]; top[i] = arm[a]; ntop++; } while (ntop > 1 && top[ntop - 1].eq == -32000) ntop--;
  ownat = 255; if (own) for (i = 0; i < ntop; i++) if (same_play(&top[i], &q)) { ownat = i; break; }
  board_stash(0); memcpy(orack, opp0, 27); rack_set(me0); inbag = 0; v = own ? top[0].eq - own->eq : 0; return v; }
