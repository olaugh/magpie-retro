#include "game.h"
#include "sim.h"
Game GAME_AT G; u16 seed = 1; s16 shown[2];
static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
static u16 next(void) { seed ^= (u16)(seed << 7); seed ^= seed >> 9; seed ^= (u16)(seed << 8); return seed; }
u16 rnd(u16 n) FAR { u16 m = 1, r; while (m < n) m <<= 1; do r = next() & (m - 1); while (r >= n); return r; }  /* no multiply */
static void draw(u8 p) { u8 c = 0, i; for (i = 0; i < 27; i++) c += G.rack[p][i]; while (c < 7 && G.nbag) { G.rack[p][G.bag[--G.nbag]]++; c++; } }
void game_new(u16 s, u8 first) FAR { u8 i, j, t; seed = s ? s : 1; G.nbag = 0; for (i = 0; i < 27; i++) { G.rack[0][i] = G.rack[1][i] = 0; for (j = 0; j < dist[i]; j++) G.bag[G.nbag++] = i; }
  for (i = 0; i < 20; i++) next(); for (i = 99; i; i--) { j = (u8)rnd(i + 1); t = G.bag[i]; G.bag[i] = G.bag[j]; G.bag[j] = t; }
  G.score[0] = G.score[1] = 0; G.last[0] = G.last[1] = 0; G.zeros = G.over = G.n = 0; G.turn = first; draw(first); draw(1 - first); board_clear(); }
static u8 worth(const u8 *r) { u8 i, s = 0, k; for (i = 0; i < 27; i++) for (k = r[i]; k; k--) s += points[i]; return s; }
void game_ready(void) FAR { u8 i; const u8 *o = G.rack[1 - G.turn]; inbag = G.nbag; for (i = 0; i < 27; i++) orack[i] = o[i]; rack_set(G.rack[G.turn]); }
static void copy(Play *a, const Play *b) { u8 i; a->eq = b->eq; a->score = b->score; a->sq = b->sq; a->dir = b->dir; a->len = b->len; a->n = b->n; for (i = 0; i < 16; i++) a->t[i] = b->t[i]; }
void game_commit(const Play *p) FAR { u8 i, j, t, me = G.turn, *r = G.rack[me]; Turn *h; if (G.over || G.n >= MAXTURNS) return;
  h = &G.t[G.n++]; copy(&h->p, p); h->bag = G.nbag; h->rank = 0; h->lost = 0; j = 0; for (i = 0; i < 27; i++) for (t = r[i]; t; t--) h->rack[j++] = i; while (j < 7) h->rack[j++] = 255;
  G.score[me] += p->score;
  if (p->dir <= DOWN) { board_play(p); for (i = 0; i < p->len; i++) if ((t = p->t[i]) != 0) r[t & BLANK ? 0 : t]--; draw(me); }
  else if (p->dir == EXCHANGE) { for (i = 0; i < p->n; i++) r[p->t[i]]--; draw(me); for (i = 0; i < p->n; i++) { G.bag[G.nbag++] = p->t[i]; j = (u8)rnd(G.nbag); t = G.bag[j]; G.bag[j] = G.bag[G.nbag - 1]; G.bag[G.nbag - 1] = t; } }
  if (p->score) G.zeros = 0; else G.zeros++;
  G.turn = 1 - me; t = 0; for (i = 0; i < 27; i++) t += r[i];
  if (!t) { { s16 w = worth(G.rack[1 - me]); G.last[me] = w + w; } G.over = 1; }
  else if (G.zeros >= 6 || G.n >= MAXTURNS) { G.last[0] = -(s16)worth(G.rack[0]); G.last[1] = -(s16)worth(G.rack[1]); G.over = 1; }
  if (G.over) { G.score[0] += G.last[0]; G.score[1] += G.last[1]; } }
/* The turns of a game alternate, so turn n's player is known from the player to move now */
static u8 who(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
u8 unpack_rack(const Turn *t, u8 *r) FAR { u8 i, n = 0; for (i = 0; i < 27; i++) r[i] = 0; for (i = 0; i < 7; i++) if (t->rack[i] < 27) { r[t->rack[i]]++; n++; } return n; }
void game_goto(u8 n) FAR { u8 i; static u8 r[27]; board_clear(); shown[0] = shown[1] = 0; for (i = 0; i < n; i++) { shown[who(i)] += G.t[i].p.score; if (G.t[i].p.dir <= DOWN) board_play(&G.t[i].p); }
  if (n >= G.n) { shown[0] = G.score[0]; shown[1] = G.score[1]; game_ready(); return; }
  inbag = G.t[n].bag; if (n + 1 < G.n) unpack_rack(&G.t[n + 1], orack); else for (i = 0; i < 27; i++) orack[i] = G.rack[1 - who(n)][i];
  unpack_rack(&G.t[n], r); rack_set(r); }
u8 same_play(const Play *a, const Play *b) FAR { u8 i, j, k; if (a->dir > DOWN || b->dir > DOWN) { if (a->dir != b->dir || a->n != b->n) return 0; if (a->dir == PASS) return 1; for (i = 0; i < a->n; i++) { k = 0; for (j = 0; j < a->n; j++) { if (a->t[j] == a->t[i]) k++; if (b->t[j] == a->t[i]) k--; } if (k) return 0; } return 1; }
  if (a->sq != b->sq || a->dir != b->dir || a->len != b->len) return 0; for (i = 0; i < a->len; i++) if (a->t[i] != b->t[i]) return 0; return 1; }
void game_analyze(u8 n, u8 want) FAR { u8 i; Turn *t = &G.t[n]; s16 e; game_goto(n); if (!inbag && t->p.dir != EXCHANGE) { e = endgame(&t->p, endrev); t->lost = e; t->rank = ownat < want ? ownat + 1 : NOTTOP; if (ntop > want) ntop = want; return; } wanted = want; generate(); t->rank = NOTTOP; for (i = 0; i < ntop; i++) if (same_play(&top[i], &t->p)) { t->rank = i + 1; break; }
  if (t->p.dir == PASS) { t->rank = top[0].dir == PASS ? 1 : NOTTOP; e = top[0].dir == PASS ? top[0].eq : (inbag ? -400 : leave_after(&t->p)); } else e = t->p.eq;
  t->lost = top[0].eq - e; if (t->lost < 0) t->lost = 0; if (t->lost == 0) t->rank = 1; }
