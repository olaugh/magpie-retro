/* The review's judgement, after common/review.c: what each turn gave up, in winning chances and in points. First from the static equities, then from the simulation; the two are mixed, the static one
   counting as PRIOR samples. With the bag empty the endgame search has the last word. A turn's plays and sums stand in the video RAM, one place a turn (store.c): the person's have 30, MAGPIE's share 5 */
#include "app.h"
#include "sim.h"
#include "store.h"
#define PRIOR 50
#define ENDREVIEW 24            /* searches for an endgame */
#define PLACES 35
u8 ord[6]; Summary sum;
u8 ours(u8 i) { return G.watched || whose(i) == you; }
/* where turn i is */
static u8 slotof(u8 i) { if (G.watched) return i < PLACES - 1 ? i : PLACES - 1; return whose(i) == you ? i >> 1 : 30 + (u8)(i >> 1) % 5; }
void judge_clear(void) { u8 i; for (i = 0; i < PLACES; i++) st_sim_clear(i); }
/* 100ths of a percent that the static loss is worth, from the best play's chance of winning (250ths) and the tiles in the bag */
static s16 worthwin(s16 lost, u8 w, u8 bag) { static const u8 f[13] = {208, 208, 179, 159, 146, 136, 128, 122, 117, 112, 108, 105, 105}; u16 x = (u16)w * (250 - w); return (s16)(((s32)lost * (u8)(x >> 6) >> 4) * f[bag >> 3] >> 8); }
static void set(u16 n, s16 lw, s16 lp, u16 b) { s16 pr = worthwin(tc.lost, (u8)(b / 40), tc.bag); s32 a = ((s32)lw * n + (s32)pr * PRIOR) / (s32)(n + PRIOR);
  if (a < 0) a = 0; jc.w = (s16)((a + 5) / 10); a = ((s32)lp * n + (s32)tc.lost * PRIOR) / (s32)(n + PRIOR); if (a < 0) a = 0; jc.p = (s16)a; jc.n = n; jc.how = J_MIX; if (tc.bag > 7 && (b <= 50 || b >= 9950)) jc.how = J_MIX | J_DECIDED; }
static s16 ahead(u8 i) { u8 m = whose(i); return shown[m] - shown[1 - m]; }
/* from the sums in sim */
void judge_look(void) { u8 b = sim_best(), q = sim.judged; u16 wb, wq; if (jc.how == J_SOLVED || !sim.n || !sim.cnt[b] || !sim.cnt[q]) return; wb = (u16)(sim.win[b] * 40 / sim.cnt[b]); wq = (u16)(sim.win[q] * 40 / sim.cnt[q]);
  set(sim.n, (s16)wb - (s16)wq, (s16)(sim.eq[b] / (s32)sim.cnt[b]) - (s16)(sim.eq[q] / (s32)sim.cnt[q]), wb); }
/* the grade before a simulation: top[] has the best plays */
static void judge_static(s16 lead) { s16 v; if (!tc.bag && tc.p.dir != EXCHANGE) { u8 a, b; v = lead * 8 + top[0].eq; a = v > 0 ? 2 : !v; v -= tc.lost; b = v > 0 ? 2 : !v; jc.w = (s16)(a > b ? a - b : 0) * 500; jc.p = tc.lost; jc.n = 0; jc.how = J_SOLVED; return; }
  set(0, 0, 0, (u16)sim_static(&top[0], lead) * 40); if (ntop < 2 && tc.rank == 1) jc.how = J_SOLVED; }       /* nothing else to play */
u8 judge_make(u8 i) { u8 k, in = 255; s16 e; Turn *t = &tc; game_goto(i); nerf = 0; blanks = 0; endtry = 16; endticks = 0; simcut = 0;
  if (!inbag && t->p.dir != EXCHANGE) { e = endgame(&t->p, ENDREVIEW); if (simcut) goto cut; t->lost = e; t->rank = ownat < NBEST ? ownat + 1 : NOTTOP; if (ntop > NBEST) ntop = NBEST; }
  else { wanted = NBEST; generate(); if (simcut) goto cut; t->rank = NOTTOP; for (k = 0; k < ntop; k++) if (same_play(&top[k], &t->p)) { t->rank = k + 1; break; }
    if (t->p.dir == PASS) { t->rank = top[0].dir == PASS ? 1 : NOTTOP; e = top[0].dir == PASS ? top[0].eq : (inbag ? -400 : leave_after(&t->p)); } else e = t->p.eq; t->lost = top[0].eq - e; if (t->lost < 0) t->lost = 0; if (t->lost == 0) t->rank = 1; }
  judge_static(ahead(i)); sim.plies = opt.plies; sim_start(i, ahead(i)); for (k = 0; k < ntop; k++) { sim_add(&top[k]); if (same_play(&top[k], &t->p)) in = k; } if (in == 255) { in = sim.arms; sim_add(&t->p); } sim.judged = in; jc.spare = sim.arms; st_sim_put(slotof(i)); turn_keep(); return 1;
cut: simcut = 0; tc.rank = 0; turn_none(); sim.arms = 0; return 0; }
u8 judge_load(u8 i) { u8 k; game_goto(i); sim.plies = opt.plies; sim_start(i, ahead(i)); if (!st_sim_get(slotof(i)) || sim.turn != i) { sim.arms = 0; sim.n = 0; sim.turn = i; return 0; }
  if (sim.plies != opt.plies) { sim.plies = opt.plies; sim.n = 0; for (k = 0; k < sim.arms; k++) { sim.cnt[k] = 0; sim.win[k] = sim.util[k] = 0; sim.eq[k] = 0; } turn_of(i); if (jc.how != J_SOLVED) { set(0, 0, 0, (u16)sim_static(&arm[0], sim.lead) * 40); turn_keep(); } } return 1; }
void judge_save(void) { if (!sim.arms || !sim.n) return; st_sim_put(slotof(sim.turn)); turn_of(sim.turn); judge_look(); turn_keep(); }
u16 judge_goal(u8 arms) { return (u16)rounds * 10 * arms; }
/* the one with the least first */
u8 judge_next(void) { u8 i, b = 255; u16 l = 65535; for (i = 0; i < G.n; i++) if (ours(i)) { turn_of(i); if (tc.rank && jc.how != J_SOLVED && jc.n < judge_goal(jc.spare) && jc.n < l) { l = jc.n; b = i; } } return b; }
/* MAGPIEdx's scale, which is Macondo's: win% lost to 3 an inaccuracy, to 7 a mistake, a blunder beyond; under 1, less than we can tell for sure, just good.
   With the game decided and more than a rack in the bag, points: 15 and 30. An endgame: a worse result is a blunder, else points: 7 and 15 */
static u8 grade_(const Judge *j) { if (j->how & J_DECIDED) return j->p < 2 ? G_BEST : j->p < 16 ? G_GOOD : j->p <= 120 ? G_INACC : j->p <= 240 ? G_MISTAKE : G_BLUNDER;
  if (j->how == J_SOLVED) return j->w ? G_BLUNDER : !j->p ? G_BEST : j->p < 16 ? G_GOOD : j->p <= 56 ? G_INACC : j->p <= 120 ? G_MISTAKE : G_BLUNDER;
  return j->w < 3 ? G_BEST : j->w < 10 ? G_GOOD : j->w <= 30 ? G_INACC : j->w <= 70 ? G_MISTAKE : G_BLUNDER; }
u8 grade(void) { return grade_(&jc); }
void tally(void) { static Judge w[5]; static u8 wg[5]; u8 i, j, k, g; sum.lost = sum.w = 0; sum.nworst = 0; for (i = 0; i < 5; i++) sum.count[i] = 0;
  for (i = 0; i < G.n; i++) { if (whose(i) != whom) continue; turn_of(i); if (!tc.rank) continue; g = grade(); sum.count[g]++; sum.lost += jc.p; sum.w += jc.w; if (g < G_INACC) continue;
    for (j = 0; j < sum.nworst; j++) if (g != wg[j] ? g > wg[j] : jc.w != w[j].w ? jc.w > w[j].w : jc.p > w[j].p) break; if (j == 5) continue; if (sum.nworst < 5) sum.nworst++; for (k = sum.nworst - 1; k > j; k--) { sum.worst[k] = sum.worst[k - 1]; w[k] = w[k - 1]; wg[k] = wg[k - 1]; } sum.worst[j] = i; w[j] = jc; wg[j] = g; } }
/* the plays by winning chances once they are simulated, those that win as often by points; before that as they came, by equity */
void order(void) { u8 i, k, a, b; u32 x, z; for (i = 0; i < sim.arms; i++) ord[i] = i; if (!sim.n) { if (sim.judged < sim.arms) for (i = sim.judged; i && arm[ord[i - 1]].eq < arm[sim.judged].eq; i--) { ord[i] = ord[i - 1]; ord[i - 1] = sim.judged; } return; }
  for (i = 1; i < sim.arms; i++) { a = ord[i]; for (k = i; k; k--) { b = ord[k - 1]; if (!sim.cnt[a]) break; if (sim.cnt[b]) { x = sim.win[a] * sim.cnt[b]; z = sim.win[b] * sim.cnt[a]; if (x < z || (x == z && sim.eq[a] * (s32)sim.cnt[b] <= sim.eq[b] * (s32)sim.cnt[a])) break; } ord[k] = b; } ord[k] = a; } }
static s16 tenths(s16 v) { return v < 0 ? -(s16)(((s32)-v * 10 + 4) >> 3) : (s16)(((s32)v * 10 + 4) >> 3); }
s16 eq10(u8 a) { return tenths(sim.cnt[a] ? (s16)(sim.eq[a] / (s32)sim.cnt[a]) : arm[a].eq); }
s16 win10(u8 a) { return (s16)((sim.win[a] * 4 + (sim.cnt[a] >> 1)) / sim.cnt[a]); }
#ifdef HOST
u8 slotof_(u8 i) { return slotof(i); }
#endif
