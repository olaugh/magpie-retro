/* See brain.h */
#include <string.h>
#include "engine.h"
#include "platform.h"
#include "game.h"
#include "sim.h"
#include "eg.h"
#include "peg.h"
#include "brain.h"
u32 now_ms(void); static u32 lost_; static u32 clock_(void) { return now_ms() - lost_; } void brain_lost(u32 ms) { lost_ += ms; } Thought thought; void (*brain_tick)(void); volatile u8 brain_halt; static u32 t0, until; static u8 ready;
void brain_memory(void *t, u32 tb, void *l, u32 lb) { eg_memory(t, tb, l, lb); ready = 1; }
u32 brain_free = 20000;         /* a turn without clocks, ms */
/* The plan. What is left, less a reserve, is shared among the turns still to come by what they are worth: a turn with the simulation 2 parts, one that solves the pre-endgame 5, an endgame 3. A game goes on for about 9 tiles of the
   bag a round. The later turns' parts stay put aside whatever this turn does, so there is no fixed limit for one, and a turn that ends early leaves its time to the rest; the clock cannot run out, for a turn never gets more than its part */
u32 brain_share(s32 left, u8 bag, u8 what) { u32 parts, now, turns; s32 l; if (left < 0) return brain_free; l = left - 3000 - left / 50; if (l <= 300) return 0; now = what == T_END ? 3 : what == T_PEG ? 5 : 2; if (what == T_END) parts = 3 + 2 + 1; else { turns = bag / 9; parts = now + 2 * turns + (what == T_PEG ? 4 : 9); } return (u32)l / parts * now; }
static u8 halt_(void) { static u32 last; u32 t = clock_(); if (t != last) { last = t; if (brain_tick) { brain_tick(); t = clock_(); } thought.used = t - t0; } return brain_halt || t - t0 >= until; }
static void news_(const Play *p, s16 v, u8 d) { thought.best = *p; thought.value = v; thought.depth = d; }
static void pnews_(void) { thought.best = pegc[0].p; thought.value = (s16)((u32)pegc[0].win * 500 / peg.cases); thought.depth = peg.stage; }
/* is the play in front beyond doubt? sq: the sums of the samples' squares */
static u8 clear_(const float *sq) { u8 b = sim_best(), i; float nb = sim.cnt[b], mb, vb; if (nb < 200) return 0; mb = sim.util[b] / nb; vb = sq[b] / nb - mb * mb; for (i = 0; i < sim.arms; i++) if (i != b) { float n = sim.cnt[i], m, v, d; if (n < 20) return 0; m = sim.util[i] / n; v = sq[i] / n - m * m; d = mb - m; if (d <= 0 || d * d < 12.f * ((v + 100.f) / n + (vb + 100.f) / nb)) return 0; } return 1; }     /* 3.5 standard errors */
static void simulate(const Ask *a, const Play *best) { static float sq[ARMS]; static Play c[ARMS]; u8 i, n = 0; static u8 me[27]; memcpy(me, rk, 27); wanted = a->arms > MAXTOP ? MAXTOP : a->arms; generate(); for (i = 0; i < ntop && n < ARMS; i++) c[n++] = top[i]; if (n < 2 || until < 60) { top[0] = *best; ntop = 1; return; } memset(sq, 0, sizeof sq);
  sim.plies = a->plies; sim_start(0, a->lead); for (i = 0; i < n; i++) sim_add(&c[i]); thought.what = T_SIM;
  for (;;) { u8 k = sim_next(); u32 u = sim.util[k]; float d; if (halt_() || sim.n >= SIMMAX) break; if (!sim_step()) break; d = (float)(sim.util[k] - u); sq[k] += d * d; if (!(sim.n & 31)) { k = sim_best(); thought.best = arm[k]; thought.n = sim.n; thought.value = (s16)(sim.win[k] * 4 / sim.cnt[k]); if (!(sim.n & 127) && clear_(sq)) { thought.sure = 1; break; } } }
  i = sim.n ? sim_best() : 0; { Play p = arm[i]; board_stash(0); inbag = G.nbag; rack_set(me); top[0] = p; ntop = 1; } }
void brain(const Ask *a) { Play first; u8 what; t0 = clock_(); memset(&thought, 0, sizeof thought); brain_halt = 0; thought.what = T_STATIC; wanted = 1; blanks = 0; generate(); if (!ntop) return; first = thought.best = top[0];
  what = !inbag ? T_END : inbag == 1 && (a->how & B_PEG) ? T_PEG : T_SIM; until = thought.budget = brain_share(a->left, inbag, what); if (!until) return; { u32 spent = clock_() - t0; if (spent > until) return; }
  eg_stop = halt_; eg_news = 0; peg_news = 0;
  if (what == T_END) { if ((a->how & B_END) && ready) { thought.what = T_END; eg_news = news_; eg_begin(0); eg_run(&top[0], 0); eg_end(); ntop = 1; thought.value = eg.value; thought.sure = eg.solved; thought.depth = eg.depth; rack_set(G.rack[G.turn]); } else { endtry = 16; endticks = 0; endgame(0, ENDPLAY); ntop = 1; } }
  else if (what == T_PEG && ready) { thought.what = T_PEG; peg_news = pnews_; peg_clock = clock_; peg_time = until; if (!peg_run(a->lead)) { top[0] = first; ntop = 1; } else { pnews_(); thought.sure = peg.proven; } }
  else if (a->how & B_SIM) simulate(a, &first);
  else if (inbag == 1) { onebag(BAGPLAYS, 0, a->lead, 0, 0); }
  thought.best = top[0]; thought.used = clock_() - t0; eg_stop = 0; eg_news = 0; peg_news = 0; }
