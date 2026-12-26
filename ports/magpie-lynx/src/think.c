/* The jobs of the search's C: a play made, MAGPIE's turn, a turn rated, a sample of a simulation. The simulation, the end and the one tile in the bag are common/sim.c's, with fewer plays looked at,
   and the board goes back by a list of what changed */
#include "eng.h"
#include "winpct.h"
static void put(u8 *to, const u8 *from) { u8 i; for (i = 0; i < 27; i++) to[i] = from[i]; }
static void copy(Play *a, const Play *b) { *a = *b; }
u8 same_play(const Play *a, const Play *b) { u8 i, j, k; if (a->dir > DOWN || b->dir > DOWN) { if (a->dir != b->dir || a->n != b->n) return 0; if (a->dir == PASS) return 1; for (i = 0; i < a->n; i++) { k = 0; for (j = 0; j < a->n; j++) { if (a->t[j] == a->t[i]) k++; if (b->t[j] == a->t[i]) k--; } if (k) return 0; } return 1; }
  if (a->sq != b->sq || a->dir != b->dir || a->len != b->len) return 0; for (i = 0; i < a->len; i++) if (a->t[i] != b->t[i]) return 0; return 1; }
/* ---- the game ---- */
static void ready(void) { put(rk, G.rack[G.turn]); put(orack, G.rack[1 - G.turn]); inbag = G.nbag; }
static u8 worth(const u8 *r) { u8 i, s = 0, k; for (i = 0; i < 27; i++) for (k = r[i]; k; k--) s += points[i]; return s; }
/* a play's static value, whatever was looked for: the review compares these. The rack is set */
static s16 value(const Play *p) { s16 v; if (p->dir == PASS) return 0; v = leave_after(p); if (p->dir == EXCHANGE) return v; v += p->score << 3; if (!onboard) v += opening(p->t, p->sq & 15, p->len); return v; }
static void commit(Play *p) { u8 i, j, t, me = G.turn, *r = G.rack[me]; Turn *h; static u8 c[27]; if (G.over || G.n >= MAXTURNS) return;
  p->eq = value(p); h = &tl[G.n++]; pack(p, &h->sq); h->bag = G.nbag; h->rank = 0; h->lost = h->w = h->p = 0; h->nh = 0;
  put(c, r); for (i = 0; i < p->len; i++) if ((t = p->t[i]) || p->dir == EXCHANGE) c[t & BLANK ? 0 : t]--; j = p->n; for (i = 0; i < 27; i++) for (t = c[i]; t; t--) h->t[j++] = i;
  put(r, c); G.score[me] += p->score; if (p->dir <= DOWN) board_play(p); if (p->dir != PASS) draw_up(me); if (p->dir == EXCHANGE) for (i = 0; i < p->n; i++) { G.bag[G.nbag++] = p->t[i]; j = (u8)rnd(G.nbag); t = G.bag[j]; G.bag[j] = G.bag[G.nbag - 1]; G.bag[G.nbag - 1] = t; }
  bdat = G.n; if (p->score) G.zeros = 0; else G.zeros++; G.turn = 1 - me; t = 0; for (i = 0; i < 27; i++) t += r[i];
  if (!t) { G.last[me] = worth(G.rack[1 - me]) * 2; G.over = 1; } else if (G.zeros >= 6 || G.n >= MAXTURNS) { G.last[0] = -(s16)worth(G.rack[0]); G.last[1] = -(s16)worth(G.rack[1]); G.over = 1; }
  if (G.over) { G.score[0] += G.last[0]; G.score[1] += G.last[1]; } }
/* the board before turn n, with its crossing letters */
static void board_to(u8 n) { static Play q; u8 i; if (!crsok || n < bdat) { if (n != bdat || !crsok) { board_clear(); for (i = 0; i < n; i++) { unpack(&tl[i].sq, &q); if (q.dir <= DOWN) { u8 k, s = q.sq; for (k = 0; k < q.len; k++, s += q.dir ? 16 : 1) if (q.t[k]) { let[s] = q.t[k]; onboard++; } } } board_all(); } }
  else for (i = bdat; i < n; i++) { unpack(&tl[i].sq, &q); board_play(&q); } bdat = n; crsok = 1; }
static void rack_of(u8 i, u8 *r) { u8 k, t; for (k = 0; k < 27; k++) r[k] = 0; for (k = 0; k < 7; k++) if ((t = tl[i].t[k]) != 255) r[t & BLANK ? 0 : t]++; }
static u8 who(u8 n) { return G.turn ^ ((G.n - n) & 1); }
static s16 ahead(u8 n) { u8 i, me = who(n); s16 v = 0; for (i = 0; i < n; i++) if (who(i) == me) v += tl[i].score; else v -= tl[i].score; return v; }
static void goto_(u8 n) { board_to(n); if (n >= G.n) { ready(); return; } inbag = tl[n].bag; rack_of(n, rk); if (n + 1 < G.n) rack_of(n + 1, orack); else put(orack, G.rack[1 - who(n)]); }
/* ---- playing on ---- */
static u8 pool0[93], pool[93], n0, nb, nb0, me0[27], opp0[27], r[2][27]; static u16 lot, lot0;
static u8 roll(u8 n) { u8 m = 1, v; while (m < n) m = (m << 1) | 1; do { lot ^= (u16)(lot << 7); lot ^= lot >> 9; lot ^= (u16)(lot << 8); v = (u8)lot & m; } while (v >= n); return v; }
/* p's play: tiles off the rack, new ones on. Returns the tiles it holds */
static u8 carry_out(u8 p, const Play *q) { u8 i, t, n = 0, *k = r[p]; if (q->dir <= DOWN) { board_play(q); for (i = 0; i < q->len; i++) if ((t = q->t[i]) != 0) k[t & BLANK ? 0 : t]--; } else if (q->dir == EXCHANGE) for (i = 0; i < q->n; i++) k[q->t[i]]--;
  for (i = 0; i < 27; i++) n += k[i]; while (n < 7 && nb) { k[pool[--nb]]++; n++; }
  if (q->dir == EXCHANGE) for (i = 0; i < q->n; i++) { pool[nb++] = q->t[i]; t = roll(nb); { u8 x = pool[t]; pool[t] = pool[nb - 1]; pool[nb - 1] = x; } } return n; }
/* 250ths: how often the player to move wins, s eighths ahead with n tiles in the bag (over 0) and both racks full */
static u8 curve(s16 s, u16 k, u8 sh) { u8 neg = 0; u16 a; u32 z; if (s < 0) { neg = 1; s = -s; } z = (u32)(u16)s * k >> sh; a = z > 127 ? 127 : (u16)z; a = LG[a]; return neg ? 250 - (u8)a : (u8)a; }
static u8 wins(s16 s, u8 n) { if (n > 86) n = 86; return curve(s + WO[n - 1], WK[n - 1], 10); }
static u8 squash(s16 s) { return curve(s, 82, 12); }     /* MAGPIE compares plays by (win + spread / 2) / 1.5: here 2 * win + this, 0 to 750 */
static u8 calls, endused;
static void seek(u8 p, u8 n) { put(orack, r[1 - p]); put(rk, r[p]); inbag = 0; want = n; rack_set(); search(); calls++; }
/* p moves, and both take what looks best until the end; sp: points for player 0 so far */
static s16 finish(u8 p, s16 sp) { static Play q; u8 passes = 0, t; for (;;) { seek(p, 1); if (stopf) return 0; q = top[0]; if (q.dir == PASS) { if (++passes == 2) return sp - worth(r[0]) + worth(r[1]); } else { passes = 0; if (p) sp -= q.score; else sp += q.score; if (!carry_out(p, &q)) { t = worth(r[1 - p]); return p ? sp - t - t : sp + t + t; } } p = 1 - p; } }
/* ---- the bag is empty: the eight best played out to the end, then the replies to the best until it stands, or budget searches are used up, or the time. top[] gets them in order, eq now the points still to be won.
   own (or 0) is rated too: returns what it loses, in eighths, and its place in ownat, 255 if not among the best ---- */
#define REPLIES 4
static u8 spent(void) { if (stopf) { if (calls < endused) endused = calls; return 1; } return calls >= endused; }
static u8 again(const Play *q) { board_back(); nb = 0; put(r[0], me0); put(r[1], opp0); return carry_out(0, q); }
s16 endgame(Play *own, u8 budget) { static s16 val[NTOP + 1]; static u8 sure[NTOP + 1]; static Play reply[REPLIES]; static Play q; u8 n, a, i, b, m, mine = 255; s16 v; calls = 0; endused = budget; put(me0, rk); put(opp0, orack); want = NTOP; rack_set(); search(); n = ntop;
  for (a = 0; a < n; a++) { copy(&arm[a], &top[a]); if (own && same_play(&top[a], own)) mine = a; } if (own && mine == 255) { mine = n; copy(&arm[n++], own); } if (stopf) { ntop = 1; return 0; }
  board_hold(); for (a = 0; a < n; a++) { sure[a] = 0; if (a && a != mine && spent()) { val[a] = -32000; continue; } if (again(&arm[a])) { v = finish(1, arm[a].score); val[a] = stopf ? -32000 : v; } else { val[a] = arm[a].score + worth(r[1]) * 2; sure[a] = 1; } }
  while (!spent()) { b = 0; for (a = 1; a < n; a++) if (val[a] > val[b]) b = a; if (sure[b]) break; again(&arm[b]); seek(1, REPLIES); if (stopf) break; m = ntop; for (i = 0; i < m; i++) copy(&reply[i], &top[i]); sure[b] = 1;
    for (i = 1; i < m && !spent(); i++) { again(&arm[b]); if (carry_out(1, &reply[i])) v = finish(0, arm[b].score - reply[i].score); else v = arm[b].score - reply[i].score - worth(r[0]) * 2; if (stopf) break; if (v < val[b]) val[b] = v; } }
  board_free(); for (a = 0; a < n; a++) arm[a].eq = val[a] > -4000 ? val[a] * 8 : -32000; if (own) own->eq = arm[mine].eq; q = arm[mine == 255 ? 0 : mine];
  ntop = 0; for (a = 0; a < n; a++) { i = ntop; while (i && top[i - 1].eq < arm[a].eq) i--; if (i == NTOP) continue; if (ntop < NTOP) ntop++; for (m = ntop - 1; m > i; m--) copy(&top[m], &top[m - 1]); copy(&top[i], &arm[a]); } while (ntop > 1 && top[ntop - 1].eq == -32000) ntop--;
  ownat = 255; if (own) for (i = 0; i < ntop; i++) if (same_play(&top[i], &q)) { ownat = i; break; }
  put(orack, opp0); put(rk, me0); inbag = 0; v = own ? top[0].eq - own->eq : 0; return v; }
/* ---- what is unseen by the player of rk ---- */
static void unseen(void) { u8 i, t; static u8 c[27]; for (i = 0; i < 27; i++) c[i] = dist[i] - rk[i]; i = 239; do { t = let[i]; if (t) c[t & BLANK ? 0 : t]--; } while (i--); n0 = 0; for (i = 0; i < 27; i++) for (t = c[i]; t; t--) pool0[n0++] = i; put(me0, rk); nb0 = inbag; }
/* ---- one tile in the bag: the k best plays by equity, each played out with every tile that could be the one in the bag; the one that wins most, then gains most, becomes top[0]. cases: only so many plays, 0 any. Out of time it judges by the plays seen to their end;
   returns how many, and under two top[0] is the best by equity ---- */
u8 onebag(u8 k, s16 lead, u8 cases) { u8 a, n, x, z, h, best = 0, bw = 0, w, rest, done = 0, few = blim, i; s16 v, pts, bp = 0; static u8 un[27]; want = k; rack_set(); search(); n = ntop; if (n < 2 || top[0].dir > DOWN || stopf) { ntop = 1; return 0; } for (a = 0; a < n; a++) copy(&arm[a], &top[a]);
  unseen(); for (i = 0; i < 27; i++) un[i] = 0; for (i = 0; i < n0; i++) un[pool0[i]]++; if (!blim) blim = 4; board_hold();
  for (a = 0; a < n; a++) if (arm[a].dir <= DOWN) { w = 0; pts = 0; rest = n0; for (x = 0; x < 27; x++) if ((z = un[x]) != 0) { put(opp0, un); opp0[x]--; board_back(); pool[0] = x; nb = 1; put(r[0], me0); put(r[1], opp0);
      if (carry_out(0, &arm[a])) v = finish(1, arm[a].score); else v = arm[a].score + worth(r[1]) * 2; if (stopf) goto out; for (h = z; h; h--) pts += v; v += lead; w += v > 0 ? z + z : v ? 0 : z; rest -= z; if (done && (u8)(w + rest + rest) < bw) break; }
    if (!done || w > bw || (w == bw && pts > bp)) { best = a; bw = w; bp = pts; } if (++done == cases) break; }
  out: if (done < 2) done = best = 0; blim = few; board_free(); inbag = nb0; put(rk, me0); copy(&top[0], &arm[best]); ntop = 1; return done; }
/* ---- a sample ---- */
#define SIMLETTERS 4            /* a blank in a simulation: the four likeliest letters and the rack's */
static u8 w1; static u16 u1; static s16 e1; static u8 px[4][8], pt[4][8], npx[4];
static void show(const Play *q, u8 c) { u8 i, s = q->sq; if (!showing || q->dir > DOWN) return; for (i = 0; i < q->len; i++, s += q->dir ? 16 : 1) if (q->t[i]) vsq(s, q->t[i], c); }
/* Sample k of play a. The unseen tiles are shuffled once a lap and dealt from seven tiles further along each time: over a lap every tile is on the opponent's rack once, and each deal by itself is still a fair one. Every play gets the same deals in the same order */
static u8 sample(u8 a, u16 k) { u8 i, j, t, p, left, over = 0, ply; u16 lap = n0 < 14 ? 1 : n0 / 7; s16 sp, lv[2]; static Play q; j = (u8)(k % lap); lap = k / lap;
  lot = (lap + 1) * 40503u ^ lot0; if (!lot) lot = 1; roll(255); roll(255); for (i = n0 - 1; i; i--) { p = roll(i + 1); t = pool0[i]; pool0[i] = pool0[p]; pool0[p] = t; }
  j = j ? n0 - j * 7 : 0; for (i = 0; i < n0; i++) { pool[i] = pool0[j]; if (++j == n0) j = 0; } lot = k * 25173u + 13849u; if (!lot) lot = 1; roll(255); roll(255);
  put(r[0], me0); for (i = 0; i < 27; i++) r[1][i] = 0; for (nb = n0; nb > nb0; ) r[1][pool[--nb]]++;
  q = arm[a]; show(&q, 0); sp = q.score; lv[1] = 0; lv[0] = q.eq - (s16)(q.score << 3); if (q.dir <= DOWN) lv[0] -= peg_value(q.n); left = carry_out(0, &q); if (!left) { over = 1; t = worth(r[1]); sp += t; sp += t; } else if (!nb0) { sp = finish(1, sp); over = 1; }
  for (p = 1, ply = 0; !over && ply < sim.plies; ply++, p = 1 - p) { put(orack, r[1 - p]); put(rk, r[p]); inbag = nb; want = 1; rack_set(); search(); if (stopf) return 0; q = top[0]; show(&q, p); lv[p] = q.dir == PASS ? 0 : q.eq - (s16)(q.score << 3); if (q.dir <= DOWN) lv[p] -= peg_value(q.n); if (p) sp -= q.score; else sp += q.score; left = carry_out(p, &q);
    if (left && !nb) { sp = finish(1 - p, sp); over = 1; break; }
    if (!left) { over = 1; t = worth(r[1 - p]); if (p) { sp -= t; sp -= t; } else { sp += t; sp += t; } } }
  if (stopf) return 0;
  sp *= 8; u1 = squash(sp + sim.lead * 8); if (!over) sp += lv[0] - lv[1]; e1 = sp; sp += sim.lead * 8;
  if (over) w1 = sp > 0 ? 250 : sp ? 0 : 125; else w1 = p ? 250 - wins(-sp, nb) : wins(sp, nb); u1 += w1; u1 += w1; return 1; }
u8 sim_static(const Play *p, s16 lead) { u8 n = p->dir <= DOWN ? p->n : 0; n = inbag > n ? inbag - n : 1; return 250 - wins(-(lead * 8 + p->eq), n); }
#define FIRST 10
u8 sim_best(void) { u8 i, j = 0; u32 a, b; for (i = 1; i < sim.arms; i++) if (sim.cnt[i]) { a = sim.util[i] * sim.cnt[j]; b = sim.util[j] * sim.cnt[i]; if (a > b || (a == b && sim.eq[i] * (s32)sim.cnt[j] > sim.eq[j] * (s32)sim.cnt[i])) j = i; } return j; }
/* which play to look at next: every one ten times, then the best so far or, if it has had more, the one it is hardest to tell from */
u8 sim_next(void) { u8 i, b, c = 255; u16 m, n, d; u32 z, least = 0; s32 x; for (b = i = 0; i < sim.arms; i++) if (sim.cnt[i] < sim.cnt[b]) b = i; if (sim.cnt[b] < FIRST) return b;
  b = sim_best(); n = sim.cnt[b]; if (sim.judged < sim.arms && sim.cnt[sim.judged] < n) return sim.judged; for (i = 0; i < sim.arms; i++) if (i != b) { m = sim.cnt[i]; x = (s32)(sim.util[b] * 5 / n) - (s32)(sim.util[i] * 5 / m); d = x < 0 ? 0 : (u16)x; z = ((u32)n * m << 4) / (n + m); if (z > 4000) z = 4000; z = ((u32)d * d >> 4) * z >> 4; if (c == 255 || z < least) { c = i; least = z; } }
  return c != 255 && sim.cnt[c] < n ? c : b; }
static u8 step(void) { u8 a = sim_next(), f; if (sim.arms < 2) return 0; goto_(sim.turn); unseen(); lot0 = ((u16)sim.turn << 8) + sim.turn + 1; if (!nb0 && sim.cnt[a]) return 0; f = blim; blim = SIMLETTERS; board_hold(); f = sample(a, sim.cnt[a]); board_free(); blim = 0; if (!f) return 0; sim.win[a] += w1; sim.util[a] += u1; sim.eq[a] += e1; sim.cnt[a]++; sim.n++; return 1; }
/* ---- MAGPIE's turn ---- */
static u8 think(void) { u8 how = think_.how; s16 lead = G.score[G.turn] - G.score[1 - G.turn]; ready(); nerf = think_.nerf; nseed = think_.seed; blim = think_.blim; think_.done = think_.cut = 0; stopf = 0; began = now(); limit = think_.limit; want = 1;
  if (how == 1) { endgame(0, think_.tries); think_.done = endused; } else if (how == 2) think_.done = onebag(think_.tries, lead, 0); else { rack_set(); search(); }
  if (stopf & ST_TIME) think_.cut = 1; how = stopf & ST_KEY; limit = 0; stopf = 0; nerf = 0; if (how) return 1; copy(&pv, &top[0]); blim = 0; ready(); rack_set(); commit(&pv); return 0; }
/* ---- a turn looked back at: common/review.c ---- */
#define PRIOR 50
#define ENDREVIEW 24
/* 100ths of a percent that the static loss is worth, from the best play's chance of winning (250ths) and the tiles in the bag */
static s16 worthwin(s16 lost, u8 w, u8 bag) { static const u8 f[13] = {208, 208, 179, 159, 146, 136, 128, 122, 117, 112, 108, 105, 105}; u16 x = (u16)w * (250 - w); return (s16)(((s32)lost * (u8)(x >> 6) >> 4) * f[bag >> 3] >> 8); }
static u8 judge(u8 i) { Turn *t = &tl[i]; u8 k, in = 255, rank; static Play own; s16 e, lost, lead = ahead(i); stopf = 0; limit = 0; nerf = 0; blim = 0; goto_(i); unpack(&t->sq, &own); if (rk[0] > 1) blim = 12;
  if (!inbag && own.dir != EXCHANGE) { lost = endgame(&own, ENDREVIEW); if (stopf) return 0; rank = ownat < NBEST ? ownat + 1 : NOTTOP; }
  else { want = NBEST; rack_set(); search(); if (stopf) return 0; rank = NOTTOP; for (k = 0; k < ntop; k++) if (same_play(&top[k], &own)) { rank = k + 1; break; }
    if (own.dir == PASS) { rank = top[0].dir == PASS ? 1 : NOTTOP; e = top[0].dir == PASS ? top[0].eq : (inbag ? -400 : leave_after(&own)); } else e = own.eq; lost = top[0].eq - e; if (lost < 0) lost = 0; if (!lost) rank = 1; }
  if (ntop > NBEST) ntop = NBEST; t->rank = rank; t->lost = lost; t->p = lost; t->nh = J_MIX;
  if (!inbag && own.dir != EXCHANGE) { u8 a, b; e = lead * 8 + top[0].eq; a = e > 0 ? 2 : !e; e -= lost; b = e > 0 ? 2 : !e; t->w = (s16)(a > b ? a - b : 0) * 500; t->nh = J_SOLVED; }
  else { u8 w = sim_static(&top[0], lead); e = worthwin(lost, w, inbag); t->w = (e + 5) / 10; if (inbag > 7 && (w <= 1 || w >= 249)) t->nh = J_MIX | J_DECIDED; if (ntop < 2 && rank == 1) t->nh = J_SOLVED; }
  sim.turn = i; sim.lead = lead; sim.n = 0; sim.arms = 0; for (k = 0; k < ntop; k++) { if (same_play(&top[k], &own)) in = k; copy(&arm[sim.arms++], &top[k]); } if (in == 255) { in = sim.arms; copy(&arm[sim.arms++], &own); } sim.judged = in; for (k = 0; k < ARMS; k++) { sim.win[k] = sim.util[k] = 0; sim.eq[k] = 0; sim.cnt[k] = 0; } return 1; }
/* ---- */
u8 prep(u8 f) { if (f == F_THINK) { board_to(G.n); return think(); } if (f == F_JUDGE) return judge(arg); if (f == F_STEP) { stopf = 0; limit = 0; return step(); }
  if (f == F_PLAY) { board_to(G.n); stopf = 0; if (pv.dir <= DOWN && !words_ok(&pv)) return 1; ready(); blim = 0; rack_set(); commit(&pv); return 0; }
  if (f == F_VALUE) { board_to(G.n); ready(); blim = 0; rack_set(); pv.eq = value(&pv); return 0; }
  board_all(); rack_set(); search(); return 0; }
