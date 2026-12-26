/* The review's judgement: what each of the person's turns gave up, in winning chances and in points. First from the static equities; then turn by turn,
   in rounds, from the simulation, for as long as the summary is on the screen. The two are mixed, the static one counting as PRIOR samples: against native
   MAGPIE at 5 plies over 151 positions that grades better than either alone up to some 400 samples. With the bag empty the endgame search has the last word */
#include "app.h"
#include "sim.h"
#define PRIOR 50
/* a program without games of MAGPIE against itself need not know of them */
#ifndef WATCHED
#define WATCHED 0
#define whom you
#define KEPTS (MAXTURNS / 2)
#endif
#ifndef CONSOLE_GB
static
#endif
Kept ke;                /* on the Game Boy the robot looks at it: there is no other copy in work RAM */
u16 simticks; u8 simdone;       /* judge_run: v_ticks() it may take, 0 any; there was nothing more to learn */
/* the plays that are simulated, in a byte: figures put aside for others are not gone on with */
static u8 looks(void) { u8 a, k, m; u16 h = sim.arms; for (a = 0; a < sim.arms; a++) { const Play *p = &arm[a]; h = (u16)(h * 31 + p->dir); h = (u16)(h * 31 + p->sq); h = (u16)(h * 31 + p->score); h = (u16)(h * 31 + p->eq); m = p->dir <= DOWN ? p->len : p->n; for (k = 0; k < m && k < 15; k++) h = (u16)(h * 31 + p->t[k]); } return (u8)(h ^ h >> 8); }
static u8 mover(u8 i) { return (u8)(G.turn ^ ((G.n - i) & 1)); }
static u8 ours(u8 i) { return WATCHED || mover(i) == you; }       /* the turns that are judged */
static u8 place(u8 i) { return WATCHED ? i : i >> 1; }             /* where a turn's simulation is put aside */
void judge_clear(void) FAR { u8 i; ke.n = 0; for (i = 0; i < MAXTURNS; i++) { G.j[i].w = G.j[i].p = 0; G.j[i].n = 0; G.j[i].how = 0; if (i < KEPTS) v_kept(&ke, i, 1); } }
/* 100ths of a percent that the static loss is worth, from the best play's chance of winning (250ths) and the tiles in the bag: 0.62% a point in an even
   game with 50 in it, more with fewer */
static s16 worthwin(s16 lost, u8 w, u8 bag) { static const u8 f[13] = {208, 208, 179, 159, 146, 136, 128, 122, 117, 112, 108, 105, 105}; u16 x = (u16)w * (250 - w); return (s16)(((s32)lost * (u8)(x >> 6) >> 4) * f[bag >> 3] >> 8); }
static void set(u8 i, u16 n, s16 lw, s16 lp, u16 best) { Turn *t = &G.t[i]; Judge *j = &G.j[i]; s16 pr = worthwin(t->lost, (u8)(best / 40), t->bag); s32 a = ((s32)lw * n + (s32)pr * PRIOR) / (s32)(n + PRIOR);
  if (a < 0) a = 0; j->w = (s16)((a + 5) / 10); a = ((s32)lp * n + (s32)t->lost * PRIOR) / (s32)(n + PRIOR); if (a < 0) a = 0; j->p = (s16)a; j->n = n; j->how = J_MIX; if (t->bag > 7 && (best <= 50 || best >= 9950)) j->how = J_MIX | J_DECIDED; }
static s16 ahead(u8 i) { u8 m = mover(i); return shown[m] - shown[1 - m]; }
/* from the sums in sim */
static void judge(u8 i) { u8 b = sim_best(), q = sim.judged; u16 wb, wq; if (!sim.cnt[b] || !sim.cnt[q]) return; wb = (u16)(sim.win[b] * 40 / sim.cnt[b]); wq = (u16)(sim.win[q] * 40 / sim.cnt[q]);
  set(i, sim.n, (s16)wb - (s16)wq, (s16)(sim.eq[b] / (s32)sim.cnt[b]) - (s16)(sim.eq[q] / (s32)sim.cnt[q]), wb); }
/* turn i has just been analyzed: the engine is at its position, top[] has the best plays */
void judge_static(u8 i) FAR { Turn *t = &G.t[i]; Judge *j = &G.j[i]; s16 lead = ahead(i), v;
  if (!t->bag && t->p.dir != EXCHANGE) { u8 a, b; v = lead * 8 + top[0].eq; a = v > 0 ? 2 : !v; v -= t->lost; b = v > 0 ? 2 : !v; j->w = (s16)(a > b ? a - b : 0) * 500; j->p = t->lost; j->n = 0; j->how = J_SOLVED; return; }
  set(i, 0, 0, 0, (u16)sim_static(&top[0], lead) * 40);
  if (ntop < 2 && t->rank == 1) j->how = J_SOLVED;      /* nothing else to play */
  else if (ours(i)) { v_kept(&ke, place(i), 0); if (ke.n && ke.plies == plies) { judge_load(i); judge(i); } } }
/* the sums of the plays of a simulation */
static void sums(u32 *to, const u32 *from) { u8 k; for (k = 0; k < sim.arms; k++) to[k] = from[k]; }
/* the simulation of turn i, as far as it has come: the five best and the play made */
void judge_load(u8 i) FAR { u8 k, in = 255; const Play *p = &G.t[i].p; Best *b = best_of(i); game_goto(i); sim.plies = plies; sim_start(i, ahead(i)); for (k = 0; k < b->n; k++) { sim_add(&b->p[k]); if (same_play(&b->p[k], p)) in = k; } if (in == 255) { in = sim.arms; sim_add(p); } sim.judged = in;
  if (ours(i)) { v_kept(&ke, place(i), 0); if (ke.n && ke.plies == plies && ke.spare == looks()) { sim.n = ke.n; sums(sim.win, ke.win); sums((u32 *)sim.eq, (const u32 *)ke.eq); sums(sim.util, ke.util); for (k = 0; k < sim.arms; k++) sim.cnt[k] = ke.cnt[k]; } } }
/* it has gone further */
void judge_save(void) FAR { u8 k, i = sim.turn; if (!ours(i) || !sim.n) return; sums(ke.win, sim.win); sums((u32 *)ke.eq, (const u32 *)sim.eq); sums(ke.util, sim.util); for (k = 0; k < sim.arms; k++) ke.cnt[k] = sim.cnt[k]; ke.n = sim.n; ke.plies = sim.plies; ke.spare = looks(); v_kept(&ke, place(i), 1); if (G.j[i].how != J_SOLVED) judge(i); v_keep(); }
volatile u16 goal;      /* the round: samples for each turn */
/* the turn to look at next, 255 if there is none */
u8 judge_next(void) FAR { u8 i; for (goal = 25; goal <= 3200; goal += goal) for (i = 0; i < G.n; i++) if (ours(i) && G.t[i].rank && G.j[i].how != J_SOLVED && G.j[i].n < goal) return i; return 255; }
/* puts the letters of the finished game back on the board; the panel reads them for the plays' names */
void letters_back(void) FAR { u8 i, k; for (k = 0; k < 240; k++) if ((k & 15) != 15) let[0][k] = 0; for (i = 0; i < G.n; i++) { const Play *p = &G.t[i].p; u8 q = p->sq; if (p->dir <= DOWN) for (k = 0; k < p->len; k++, q += p->dir ? 16 : 1) if (p->t[k]) let[0][q] = p->t[k]; } }
/* takes it up to the round's samples, or to a button. */
void judge_run(u8 i) FAR { u16 t0; judge_load(i); simcut = 0; cutkeys = 255; simdone = 0; t0 = v_ticks(); while (sim.n < goal && (!simticks || (u16)(v_ticks() - t0) < simticks)) if (!sim_step()) { simdone = !simcut; break; } cutkeys = 0; simcut = 0; judge_save(); letters_back(); }
/* MAGPIEdx's scale, which is Macondo's: win% lost to 3 an inaccuracy, to 7 a mistake, a blunder beyond; under 1, less than we can tell for sure, just good.
   With the game decided and more than a rack in the bag, points: 15 and 30. An endgame: a worse result is a blunder, else points: 7 and 15 */
u8 grade(u8 i) FAR { const Judge *j = &G.j[i]; if (j->how & J_DECIDED) return j->p < 2 ? G_BEST : j->p < 16 ? G_GOOD : j->p <= 120 ? G_INACC : j->p <= 240 ? G_MISTAKE : G_BLUNDER;
  if (j->how == J_SOLVED) return j->w ? G_BLUNDER : !j->p ? G_BEST : j->p < 16 ? G_GOOD : j->p <= 56 ? G_INACC : j->p <= 120 ? G_MISTAKE : G_BLUNDER;
  return j->w < 3 ? G_BEST : j->w < 10 ? G_GOOD : j->w <= 30 ? G_INACC : j->w <= 70 ? G_MISTAKE : G_BLUNDER; }
static u8 worse(u8 a, u8 b) { u8 x = grade(a), y = grade(b); if (x != y) return x > y; if (G.j[a].w != G.j[b].w) return G.j[a].w > G.j[b].w; return G.j[a].p > G.j[b].p; }
/* the summary, of the turns analyzed so far */
void tally(void) FAR { u8 i, j, g; sum.lost = sum.w = 0; sum.turns = sum.nworst = 0; for (i = 0; i < 5; i++) sum.count[i] = 0;
  for (i = 0; i < G.n; i++) { if (mover(i) != whom || !G.t[i].rank) continue; g = grade(i); sum.count[g]++; sum.turns++; sum.lost += G.j[i].p; sum.w += G.j[i].w; if (g < G_INACC) continue; for (j = sum.nworst; j && worse(i, sum.worst[j - 1]); j--) if (j < 5) sum.worst[j] = sum.worst[j - 1]; if (j < 5) { sum.worst[j] = i; if (sum.nworst < 5) sum.nworst++; } } }
