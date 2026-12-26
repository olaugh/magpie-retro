/* after common/game.c: the same bag, the same draws. The turns are read from the video RAM one at a time */
#include "game.h"
#include "sim.h"
#include "store.h"
Game G; u16 seed = 0; s16 shown[2]; Turn tc; Judge jc; static u8 tci;      /* tci: the turn in tc + 1 */
static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
Turn *turn_of(u8 i) { if (tci != i + 1) { st_turn_get(i, &tc, &jc); tci = i + 1; } return &tc; }
void turn_keep(void) { st_turn_put(tci - 1, &tc, &jc); }
void turn_none(void) { tci = 0; }
static u16 next(void) { seed ^= (u16)(seed << 7); seed ^= seed >> 9; seed ^= (u16)(seed << 8); return seed; }
u16 rnd(u16 n) { u16 m = 1, r; while (m < n) m <<= 1; do r = next() & (m - 1); while (r >= n); return r; }
static void draw(u8 p) { u8 c = 0, i; for (i = 0; i < 27; i++) c += G.rack[p][i]; while (c < 7 && G.nbag) { G.rack[p][G.bag[--G.nbag]]++; c++; } }
void game_new(u16 s, u8 first) { u8 i, j, t; seed = s ? s : 1; tci = 0; G.nbag = 0; for (i = 0; i < 27; i++) { G.rack[0][i] = G.rack[1][i] = 0; for (j = 0; j < dist[i]; j++) G.bag[G.nbag++] = i; }
  for (i = 0; i < 20; i++) next(); for (i = 99; i; i--) { j = (u8)rnd(i + 1); t = G.bag[i]; G.bag[i] = G.bag[j]; G.bag[j] = t; }
  G.score[0] = G.score[1] = 0; G.last[0] = G.last[1] = 0; G.zeros = G.over = G.n = 0; G.turn = first; draw(first); draw(1 - first); board_clear(); }
static u8 worth(const u8 *r) { u8 i, s = 0, k; for (i = 0; i < 27; i++) for (k = r[i]; k; k--) s += points[i]; return s; }
void game_ready(void) { u8 i; const u8 *o = G.rack[1 - G.turn]; inbag = G.nbag; for (i = 0; i < 27; i++) orack[i] = o[i]; rack_set(G.rack[G.turn]); }
void game_commit(const Play *p) { u8 i, j, t, me = G.turn, *r = G.rack[me]; if (G.over || G.n >= MAXTURNS) return;
  tc.p = *p; tc.bag = G.nbag; tc.rank = 0; tc.lost = 0; j = 0; for (i = 0; i < 27; i++) for (t = r[i]; t; t--) tc.rack[j++] = i; while (j < 7) tc.rack[j++] = 255; jc.w = jc.p = 0; jc.n = 0; jc.how = 0; tci = ++G.n; turn_keep();
  p = &tc.p; G.score[me] += p->score;
  if (p->dir <= DOWN) { board_play(p); for (i = 0; i < p->len; i++) if ((t = p->t[i]) != 0) r[t & BLANK ? 0 : t]--; draw(me); }
  else if (p->dir == EXCHANGE) { for (i = 0; i < p->n; i++) r[p->t[i]]--; draw(me); for (i = 0; i < p->n; i++) { G.bag[G.nbag++] = p->t[i]; j = (u8)rnd(G.nbag); t = G.bag[j]; G.bag[j] = G.bag[G.nbag - 1]; G.bag[G.nbag - 1] = t; } }
  if (p->score) G.zeros = 0; else G.zeros++;
  G.turn = 1 - me; t = 0; for (i = 0; i < 27; i++) t += r[i];
  if (!t) { { s16 w = worth(G.rack[1 - me]); G.last[me] = w + w; } G.over = 1; }
  else if (G.zeros >= 6 || G.n >= MAXTURNS) { G.last[0] = -(s16)worth(G.rack[0]); G.last[1] = -(s16)worth(G.rack[1]); G.over = 1; }
  if (G.over) { G.score[0] += G.last[0]; G.score[1] += G.last[1]; } }
/* The turns of a game alternate, so turn n's player is known from the player to move now */
u8 whose(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
u8 unpack_rack(const Turn *t, u8 *r) { u8 i, n = 0; for (i = 0; i < 27; i++) r[i] = 0; for (i = 0; i < 7; i++) if (t->rack[i] < 27) { r[t->rack[i]]++; n++; } return n; }
void game_goto(u8 n) { u8 i; static u8 r[27]; board_clear(); shown[0] = shown[1] = 0; for (i = 0; i < n; i++) { turn_of(i); shown[whose(i)] += tc.p.score; if (tc.p.dir <= DOWN) board_play(&tc.p); }
  if (n >= G.n) { shown[0] = G.score[0]; shown[1] = G.score[1]; game_ready(); return; }
  if (n + 1 < G.n) unpack_rack(turn_of(n + 1), orack); else for (i = 0; i < 27; i++) orack[i] = G.rack[1 - whose(n)][i];
  unpack_rack(turn_of(n), r); inbag = tc.bag; rack_set(r); }
u8 same_play(const Play *a, const Play *b) { u8 i, j, k; if (a->dir > DOWN || b->dir > DOWN) { if (a->dir != b->dir || a->n != b->n) return 0; if (a->dir == PASS) return 1; for (i = 0; i < a->n; i++) { k = 0; for (j = 0; j < a->n; j++) { if (a->t[j] == a->t[i]) k++; if (b->t[j] == a->t[i]) k--; } if (k) return 0; } return 1; }
  if (a->sq != b->sq || a->dir != b->dir || a->len != b->len) return 0; for (i = 0; i < a->len; i++) if (a->t[i] != b->t[i]) return 0; return 1; }
void letters_back(void) { u8 i, k, q; for (k = 0; k < 240; k++) let[0][k] = 0; for (i = 0; i < G.n; i++) { turn_of(i); if (tc.p.dir > DOWN) continue; q = tc.p.sq; for (k = 0; k < tc.p.len; k++, q += tc.p.dir ? 16 : 1) if (tc.p.t[k]) let[0][q] = tc.p.t[k]; } }
