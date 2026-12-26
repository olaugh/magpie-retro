/* Speed and equality, without the game: every position of a file made on the desktop by the consoles' frozen engine (magpie-68k/engine2/test/genpos.c), with its best equity. The driver puts into bench_v: list, positions (0 all), what to
   do (bits below), samples for each simulation; then 1 into bench_go. Times are by the picture's half lines, 31.8 millionths of a second */
#include <string.h>
#include "hw.h"
#include "engine.h"
#include "game.h"
#include "sim.h"
#include "heat.h"
#include "words.h"
extern void out(const char *f, ...);
#define DO_BEST 1               /* the best play, as in a simulation */
#define DO_LIST 2               /* the ten best, as in the review */
#define DO_GPU 16               /* with the graphics processor; 32 the signal processor */
#define DO_SAME 128             /* the same search with nothing left to find, by each of the two and by both at once */
extern void gpu_same(u8 which, u32 room, u32 *t);
extern u8 fast68; extern u32 gpu_calls;
#define DO_SIM 4                /* simulations: 8 plays, 2 plies, in every fourth position with 15 tiles or more in the bag */
volatile u32 bench_go, bench_done, bench_v[4]; Game G; u8 you; void think_tick(void) { } u16 v_ticks(void) { return (u16)fields; } void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 t) { return 0; } u8 hz; void pad_read(void);
static const u8 *p; typedef struct { u32 n, t, worst; } Sumt; static Sumt best_[3], list_[3], sim_, lay_;
static void add(Sumt *s, u32 t) { s->n++; s->t += t; if (t > s->worst) s->worst = t; }
static void rack7(u8 *r) { u8 i; for (i = 0; i < 27; i++) r[i] = 0; for (i = 0; i < 7; i++, p++) if (*p < 27) r[*p]++; }
static void show(u16 n, u8 k, const Play *q) { u8 i; if (!(bench_v[2] & 64)) return; out("%u.%u eq %d score %d sq %02x dir %d len %d n %d:", n, k, q->eq, q->score, q->sq, q->dir, q->len, q->n); for (i = 0; i < q->len; i++) out("%c", q->t[i] ? q->t[i] & BLANK ? (q->t[i] & 31) + 96 : q->t[i] + 64 : '.'); out("\n"); }
static Sumt same_[5]; static u32 us(u32 t, u32 n) { u32 h; if (!n) return 0; h = t / n * 318 + t % n * 318 / n; return h / 10; }     /* in millionths of a second */
static void tell(const char *s, const Sumt *t) { u32 m = us(t->t, t->n), w = us(t->worst, 1); if (t->n) out("%s: %lu, mean %lu.%02lu ms, worst %lu.%02lu ms\n", s, t->n, m / 1000, m % 1000 / 10, w / 1000, w % 1000 / 10); }
static u32 hash, wrong, searches, samples; static void mixin(const Play *q) { u8 i; hash = hash * 33 + (u16)q->eq; hash = hash * 33 + (u16)q->score; hash = hash * 33 + (q->sq << 8 | q->dir << 6 | q->len); for (i = 0; i < 16; i++) hash = hash * 31 + q->t[i]; }
int main(void) { static u8 r[27]; u8 i, b; u16 np = 0; u32 t0, todo, simh = 0; jag_start(); while (!bench_go) ; words_open(bench_v[0]); p = *(const u8 **)(TABLES + 32); todo = bench_v[1]; fast68 = bench_v[2] >> 4 & 3; board_clear();
  for (;;) switch (*p++) { case 0: goto end; case 'N': board_clear(); break;
    case 'M': { static Play q; q.eq = p[0] << 8 | p[1]; q.score = p[2] << 8 | p[3]; q.sq = p[4]; q.dir = p[5]; q.len = p[6]; q.n = p[7]; for (i = 0; i < 16; i++) q.t[i] = p[8 + i]; p += 24; t0 = halves(); board_play(&q); add(&lay_, halves() - t0); break; }
    case 'P': { s16 e; p += 2; inbag = *p++; rack7(r); rack7(orack); e = p[0] << 8 | p[1]; p += 2; if (todo && searches == todo) goto end; searches++; b = r[0];
      if (bench_v[2] & DO_BEST) { t0 = halves(); rack_set(r); wanted = 1; generate(); add(best_ + b, halves() - t0); show(searches, 0, top); if (top[0].eq != e) wrong++; mixin(top); if ((bench_v[2] & DO_SAME) && onboard) { u32 t[3]; gpu_same(1, LATER, t); add(same_, t[0]); gpu_same(2, LATER, t); add(same_ + 1, t[1]); gpu_same(3, LATER, t); add(same_ + 2, t[0]); add(same_ + 3, t[1]); add(same_ + 4, t[2]); } }
      if (bench_v[2] & DO_LIST) { t0 = halves(); rack_set(r); wanted = 10; generate(); add(list_ + b, halves() - t0); for (i = 0; i < ntop; i++) { show(searches, i, top + i); mixin(top + i); } }
      if ((bench_v[2] & DO_SIM) && inbag > 14 && !(np++ & 3)) { static Play a[8]; u8 n; u32 k; rack_set(r); wanted = 8; generate(); if ((n = ntop) < 2) break; for (i = 0; i < n; i++) a[i] = top[i]; sim.plies = 2; sim_start(0, 0); for (i = 0; i < n; i++) sim_add(a + i); for (k = 0; k < bench_v[3]; k++) { t0 = halves(); sim_step(); add(&sim_, halves() - t0); samples++; } for (i = 0; i < n; i++) simh = simh * 31 + sim.win[i] * 7 + sim.eq[i]; board_stash(0); }
      break; }
    default: out("what is this\n"); goto end; }
  end: out("%lu positions, %lu not the desktop's best; all plays' sum %08lx, simulations' %08lx\n", searches, wrong, hash, simh); tell("best, no blank", best_); tell("best, 1 blank", best_ + 1); tell("best, 2 blanks", best_ + 2); tell("ten best, no blank", list_); tell("ten best, 1 blank", list_ + 1); tell("ten best, 2 blanks", list_ + 2); tell("laying a play", &lay_); tell("samples", &sim_); out("plays taken from the graphics processor: %lu\n", gpu_calls); tell("no plays left, graphics processor", same_); tell("signal processor", same_ + 1); tell("graphics beside signal", same_ + 2); tell("signal beside graphics", same_ + 3); tell("both", same_ + 4); bench_done = 1; for (;;) ; }
