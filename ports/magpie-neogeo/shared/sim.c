#include "app.h"
#include "sim.h"
#include "winpct.h"
#include "heat.h"
Sim sim; Play arm[ENDARMS]; static u8 pool0[100], mixed[100], pool[100], n0, nb, nb0, me0[27], r[2][27]; static s16 e1; static u8 w1; static u16 u1; static u16 seed0, lapis;
#ifndef FIRST
#define FIRST 10
#endif
#ifndef CONSOLE_GB
#ifdef SCRATCH                  /* 3 KB that files.c uses as well, when a game is saved or loaded: never at the same time */
u32 scratch32[768];
#define k1 ((u8 (*)[512])(scratch32 + 512))
#define k4 scratch32
#define K4SIZE 2048
static u8 kon;
#else
static u8 k1[2][512] __attribute__((aligned(4))); static u32 k4[512]; static u8 kon;
#define K4SIZE sizeof k4
#endif
#include <string.h>
#define copy(a, b, n) memcpy(a, b, n)
void board_stash(u8 save) { if (save) { copy(k1[0], let[0], 512); copy(k1[1], csc[0], 512); copy((u8 *)k4, (const u8 *)crs[0], K4SIZE); kon = onboard; } else { copy(let[0], k1[0], 512); copy(csc[0], k1[1], 512); copy((u8 *)crs[0], (const u8 *)k4, K4SIZE); onboard = kon; } }
#endif
static u8 roll(u8 n) { u8 m = 1, v; while (m < n) m = (m << 1) | 1; do { sim.seed ^= (u16)(sim.seed << 7); sim.seed ^= sim.seed >> 9; sim.seed ^= (u16)(sim.seed << 8); v = (u8)sim.seed & m; } while (v >= n); return v; }
static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
void sim_start(u8 turn, s16 lead) FAR { u8 i, t; static u8 c[27]; for (i = 0; i < 27; i++) { me0[i] = rk[i]; c[i] = dist[i] - rk[i]; } i = 239; do { t = let[0][i]; if (t) c[t & BLANK ? 0 : t]--; } while (i--); n0 = 0; for (i = 0; i < 27; i++) for (t = c[i]; t; t--) pool0[n0++] = i;
  nb0 = inbag; sim.turn = turn; sim.lead = lead; sim.n = 0; sim.arms = 0; sim.judged = 255; if (!sim.plies) sim.plies = 2; seed0 = ((u16)turn << 8) + turn + 1; sim.seed = seed0; lapis = 0xFFFF; board_stash(1); }
void sim_add(const Play *p) FAR { if (sim.arms < ARMS) { arm[sim.arms] = *p; sim.win[sim.arms] = 0; sim.util[sim.arms] = 0; sim.cnt[sim.arms] = 0; sim.eq[sim.arms++] = 0; } }
/* p's play: tiles off the rack, new ones on. Returns the tiles it holds */
static u8 carry_out(u8 p, const Play *q) { u8 i, t, n = 0, *k = r[p]; if (q->dir <= DOWN) { board_play(q); for (i = 0; i < q->len; i++) if ((t = q->t[i]) != 0) k[t & BLANK ? 0 : t]--; } else if (q->dir == EXCHANGE) for (i = 0; i < q->n; i++) k[q->t[i]]--;
  for (i = 0; i < 27; i++) n += k[i]; while (n < 7 && nb) { k[pool[--nb]]++; n++; }
  if (q->dir == EXCHANGE) for (i = 0; i < q->n; i++) { pool[nb++] = q->t[i]; t = roll(nb); { u8 x = pool[t]; pool[t] = pool[nb - 1]; pool[nb - 1] = x; } } return n; }
static u8 worth2(const u8 *k) { u8 i, j, v = 0; for (i = 0; i < 27; i++) for (j = k[i]; j; j--) v += points[i]; return v; }
/* 250ths: how often the player to move wins, s eighths ahead with n tiles in the bag (over 0) and both racks full */
static u8 wins(s16 s, u8 n) { u8 neg = 0; u16 a; if (n > 86) n = 86; s += WO[n - 1]; if (s < 0) { neg = 1; s = -s; } a = (u16)((u32)(u16)s * WK[n - 1] >> 10); if (a > 127) a = 127; a = LG[a]; return neg ? 250 - (u8)a : (u8)a; }
/* 250ths: points, squashed: 1 / (1 + exp(-points / 100)). MAGPIE compares plays by (win + spread / 2) / 1.5, so between plays that all win or all lose
   the points decide; here that is 2 * win + spread, 0 to 750 */
static u8 squash(s16 s) { u8 neg = 0; u16 a; if (s < 0) { neg = 1; s = -s; } a = (u16)((u32)(u16)s * 82 >> 12); if (a > 127) a = 127; a = LG[a]; return neg ? 250 - (u8)a : (u8)a; }
/* p moves, and both take what looks best until the end; sp: points for player 0 so far */
static COUNT calls; u8 ownat;
static void put(u8 *to, const u8 *from) { u8 i; for (i = 27; i; i--) *to++ = *from++; }
static void seek(u8 p, u8 want) { put(orack, r[1 - p]); inbag = 0; rack_set(r[p]); wanted = want; generate(); calls++; }
static s16 finish(u8 p, s16 sp) { static Play q; u8 passes = 0, t; for (;;) { seek(p, 1); if (simcut) return 0; q = top[0]; HEAT_NOTE(&q) SHOWS(255, &q)
    if (q.dir == PASS) { if (++passes == 2) return sp - worth2(r[0]) + worth2(r[1]); } else { passes = 0; if (p) sp -= q.score; else sp += q.score; if (!carry_out(p, &q)) { t = worth2(r[1 - p]); return p ? sp - t - t : sp + t + t; } } p = 1 - p; } }
#ifndef REPLIES
#define REPLIES 5
#endif
static Play reply[REPLIES]; static u8 opp0[27];
static u8 again(const Play *q) { board_stash(0); nb = 0; put(r[0], me0); put(r[1], opp0); return carry_out(0, q); }
#ifdef HOST
#define TICKS 0
#else
#define TICKS v_ticks()
#endif
/* endticks: the frames it may take, 0 any. Out of time, the budget becomes the searches done, so that the same again without a clock gives the same */
volatile u8 endtry = 16; volatile COUNT endrev = ENDBUDGET; u16 endticks; COUNT endused; static u16 endfrom;
static u8 spent(void) { if (calls >= endused) return 1; if (endticks && (u16)(TICKS - endfrom) > endticks) { endused = calls; return 1; } return 0; }
s16 endgame(Play *own, COUNT budget) FAR { static s16 val[ENDARMS]; static u8 sure[ENDARMS]; u8 n, a, i, b, m, mine = 255; COUNT from; s16 v, eq0; static Play q; sim.arms = 0; sim.n = 0; calls = 0; endused = budget; endfrom = TICKS;
  /* cut short by simcut (a target's limit on the time), it leaves out what was not finished, and endused says after how many searches that is */
  put(me0, rk); put(opp0, orack); board_stash(1); wanted = own ? endtry - 1 : endtry; generate(); n = ntop; eq0 = top[0].eq; if (simcut) endused = 0; for (a = 0; a < n; a++) { arm[a] = top[a]; if (own && same_play(&top[a], own)) mine = a; } if (own && mine == 255) { mine = n; arm[n++] = *own; }
  for (a = 0; a < n; a++) { sure[a] = 0; if (simcut || (a && a != mine && spent())) { val[a] = -32000; continue; } from = calls; if (again(&arm[a])) { val[a] = finish(1, arm[a].score); if (simcut) { val[a] = -32000; endused = from; } } else { val[a] = arm[a].score + worth2(r[1]) * 2; sure[a] = 1; } }
  while (!spent() && !simcut) { b = 0; for (a = 1; a < n; a++) if (val[a] > val[b]) b = a; if (sure[b]) break; again(&arm[b]); from = calls; seek(1, REPLIES); if (simcut) { endused = from; break; } m = ntop; for (i = 0; i < m; i++) reply[i] = top[i]; sure[b] = 1;
    for (i = 1; i < m && !spent(); i++) { again(&arm[b]); from = calls; if (carry_out(1, &reply[i])) { v = finish(0, arm[b].score - reply[i].score); if (simcut) { endused = from; break; } } else v = arm[b].score - reply[i].score - worth2(r[0]) * 2; if (v < val[b]) val[b] = v; } }
  for (a = 0; a < n; a++) if (val[a] > -4000) arm[a].eq = val[a] * 8; else arm[a].eq = -32000; if (own) own->eq = arm[mine].eq; q = arm[mine == 255 ? 0 : mine];
  ntop = 0; for (a = 0; a < n; a++) { for (i = ntop; i && top[i - 1].eq < arm[a].eq; i--) top[i] = top[i - 1]; top[i] = arm[a]; ntop++; } while (ntop > 1 && top[ntop - 1].eq == -32000) ntop--;
  ownat = 255; if (simcut && !endused) { ntop = 1; top[0].eq = eq0; } if (own) for (i = 0; i < ntop; i++) if (same_play(&top[i], &q)) { ownat = i; break; }
  board_stash(0); put(orack, opp0); rack_set(me0); inbag = 0; v = own ? top[0].eq - own->eq : 0; return v; }
/* One tile in the bag. The best k plays by equity, in that order, each played out with every tile that could be the one in the bag; the play that wins
   most, then gains most, becomes top[0]. A play is dropped once it cannot catch the best. ticks: frames it may take, 0 any. It starts if two plays look
   like fitting, a playout being some 1.25 times the first search, or half of one with a blank as every letter, and gives up as soon as they do not; after two it goes on while another fits. cases: stop after so many
   plays, 0 all. It returns how many plays were seen to their end, or 0, and top[0] is the best by equity. bagsearch, bagplay: frames of the first
   search and of a playout */
volatile u16 bagsearch, bagplay;
u8 onebag(u8 k, u8 turn, s16 lead, u16 ticks, u8 cases) FAR { u8 i, a, n, x, z, h, best = 0, bw = 0, w, rest, done = 0, two = 0, few = blanks; s16 v, pts, bp = 0; u16 from = TICKS, gen, t, np = 0; static u8 un[27];
  bagplay = 0; wanted = k; generate(); n = ntop; bagsearch = gen = (u16)(TICKS - from); if (n < 2 || top[0].dir > DOWN) { ntop = 1; return 0; } for (a = 0; a < n; a++) arm[a] = top[a];
  sim_start(turn, lead); for (i = 0; i < 27; i++) un[i] = 0; for (i = 0; i < n0; i++) if (!un[pool0[i]]++) two += 2; if (!blanks) blanks = 4;      /* a blank as few letters: as good here, and never slow */
  if (ticks && (gen >= ticks || (u16)((u16)(gen >> 4) * (few || !me0[0] ? 5 : 2) * two) > (u16)(ticks - gen) >> 2)) goto out;
  for (a = 0; a < n; a++) if (arm[a].dir <= DOWN) { w = 0; pts = 0; rest = n0; if (ticks && done > 1 && (u16)(((u16)(TICKS - from - gen) >> 3) * (done + 1)) > (u16)(((u16)(ticks - gen) >> 3) * done)) break;
    for (x = 0; x < 27; x++) if ((z = un[x]) != 0) {
      if (ticks) { t = (u16)(TICKS - from); if (t > ticks || (done < 2 && np > 1 && (u16)(((u16)(t - gen) >> 3) * two) > (u16)(((u16)(ticks - gen) >> 3) * np))) goto out; }
      put(opp0, un); opp0[x]--; board_stash(0); pool[0] = x; nb = 1; put(r[0], me0); put(r[1], opp0);
      if (carry_out(0, &arm[a])) v = finish(1, arm[a].score); else v = arm[a].score + worth2(r[1]) * 2; np++; for (h = z; h; h--) pts += v; v += lead; w += v > 0 ? z + z : v ? 0 : z;
      rest -= z; if (done && (u8)(w + rest + rest) < bw) break; }
    if (!done || w > bw || (w == bw && pts > bp)) { best = a; bw = w; bp = pts; } if (++done == cases) break; }
  out: if (np) bagplay = (u16)((u16)(TICKS - from - gen) / np); if (done < 2) done = best = 0;
  blanks = few; board_stash(0); sim.arms = 0; inbag = nb0; rack_set(me0); top[0] = arm[best]; ntop = 1; return done; }
/* Sample k of play a. The unseen tiles are shuffled once a lap and dealt from seven tiles further along each time: over a lap every tile is on
   the opponent's rack once (the odd few left over aside), and each deal by itself is still a fair one. Every play gets the same deals in the same
   order, however many it has had. NOCYCLE: a shuffle every time, to compare */
static u8 sample(u8 a, u16 k) { u8 i, j, t, p, left, over = 0, ply; u16 lap = n0 < 14 ? 1 : n0 / 7; s16 sp, lv[2]; static Play q; HEAT_BEGIN
#ifdef NOCYCLE
  lap = 1;
#endif
  j = (u8)(k % lap); lap = k / lap; if (lap != lapis) { lapis = lap; sim.seed = (lap + 1) * 40503u ^ seed0; if (!sim.seed) sim.seed = 1; roll(255); roll(255); for (i = 0; i < n0; i++) mixed[i] = pool0[i]; for (i = n0 - 1; i; i--) { p = roll(i + 1); t = mixed[i]; mixed[i] = mixed[p]; mixed[p] = t; } }
  j = j ? n0 - j * 7 : 0; for (i = 0; i < n0; i++) { pool[i] = mixed[j]; if (++j == n0) j = 0; } sim.seed = k * 25173u + 13849u; if (!sim.seed) sim.seed = 1; roll(255); roll(255);
  board_stash(0); inbag = nb0 /* the bag as it is when the play is made, not as the last sample left it: peg_value() below reads it */; put(r[0], me0); for (i = 0; i < 27; i++) r[1][i] = 0; for (nb = n0; nb > nb0; ) r[1][pool[--nb]]++;
  q = arm[a]; sp = q.score; lv[1] = 0; lv[0] = q.eq - (s16)(q.score << 3); if (q.dir <= DOWN) lv[0] -= peg_value(q.n); left = carry_out(0, &q); SHOWS(0, &q) if (!left) { over = 1; t = worth2(r[1]); sp += t; sp += t; } else if (!nb0) { sp = finish(1, sp); over = 1; }
  for (p = 1, ply = 0; !over && ply < sim.plies; ply++, p = 1 - p) { put(orack, r[1 - p]); inbag = nb; rack_set(r[p]); wanted = 1; generate(); if (simcut) return 0; q = top[0]; HEAT_NOTE(&q) lv[p] = q.dir == PASS ? 0 : q.eq - (s16)(q.score << 3); if (q.dir <= DOWN) lv[p] -= peg_value(q.n); if (p) sp -= q.score; else sp += q.score; left = carry_out(p, &q); SHOWS(ply + 1, &q)
    if (left && !nb) { sp = finish(1 - p, sp); over = 1; break; }        /* nothing left to draw: to the end */
    if (!left) { over = 1; t = worth2(r[1 - p]); if (p) { sp -= t; sp -= t; } else { sp += t; sp += t; } } }
  if (simcut) return 0;
  sp *= 8; u1 = squash(sp + sim.lead * 8); if (!over) sp += lv[0] - lv[1]; e1 = sp; sp += sim.lead * 8;
  if (over) w1 = sp > 0 ? 250 : sp ? 0 : 125; else w1 = p ? 250 - wins(-sp, nb) : wins(sp, nb); u1 += w1; u1 += w1; return 1; }
u8 sim_static(const Play *p, s16 lead) FAR { u8 n = p->dir <= DOWN ? p->n : 0; n = inbag > n ? inbag - n : 1; return 250 - wins(-(lead * 8 + p->eq), n); }
/* the play that looks best */
u8 sim_best(void) FAR { u8 i, j = 0; WIDE a, b; for (i = 1; i < sim.arms; i++) if (sim.cnt[i]) { a = (WIDE)sim.util[i] * sim.cnt[j]; b = (WIDE)sim.util[j] * sim.cnt[i]; if (a > b || (a == b && sim.eq[i] / (s32)sim.cnt[i] > sim.eq[j] / (s32)sim.cnt[j])) j = i; } return j; }
/* Which play to look at next, best arm identification with a top two: every play a few times, then the best so far or, if it has had more, the one
   it is hardest to tell from: the least d * d / (1/n + 1/m), d apart after n and m samples */
u8 sim_next(void) FAR { u8 i, b, c = 255; u16 m, n, d; u32 z, least = 0; s32 x; for (b = i = 0; i < sim.arms; i++) if (sim.cnt[i] < sim.cnt[b]) b = i; if (sim.cnt[b] < FIRST) return b;
  b = sim_best(); n = sim.cnt[b]; if (sim.judged < sim.arms && sim.cnt[sim.judged] < n) return sim.judged; for (i = 0; i < sim.arms; i++) if (i != b) { m = sim.cnt[i]; x = (s32)(sim.util[b] * 5 / n) - (s32)(sim.util[i] * 5 / m); d = x < 0 ? 0 : (u16)x; z = (u32)(((WIDE)n * m << 4) / ((u32)n + m)); if (z > 4000) z = 4000; z = ((u32)d * d >> 4) * z >> 4; if (c == 255 || z < least) { c = i; least = z; } }
  return c != 255 && sim.cnt[c] < n ? c : b; }        /* 255: there is only one */
u8 sim_step(void) FAR { u8 a = sim_next(); if (!nb0 && sim.cnt[a]) return 0; { u8 ok;
#ifdef SIMBLANKS                /* a blank as few letters */
    blanks = SIMBLANKS;
#endif
    ok = sample(a, sim.cnt[a]); blanks = 0; if (!ok) return 0; } HEAT_DONE(a) sim.win[a] += w1; sim.util[a] += u1; sim.eq[a] += e1; sim.cnt[a]++; sim.n++; return 1; }
