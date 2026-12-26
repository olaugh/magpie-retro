/* The pre-endgame alone: pegtest LEXICON POSITIONS MS [N]: the CGP positions with tiles in the bag; a line each: number, cases, stage, proven, twice the wins, points, ms, the play; and the N best with -DALL. On the console the same with POS and CFG (LEXICON MS) of the disc */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "data.h"
#include "eg.h"
#include "peg.h"
#include "game.h"
#include "brain.h"
static int how_;                /* 1: the simulation instead of the solver, as brain.c would do it */
#include "sim.h"
#include "heat.h"
void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 n) { return 0; } u16 v_ticks(void) { return 0; } void think_tick(void) { } u8 data_stop;
#include "cgp.h"
#ifdef GC
#include "hw.h"
#define SAY out
#else
#define SAY(...) (printf(__VA_ARGS__), putchar('\n'), fflush(stdout))
#endif
static u32 t0, lim; static u8 stop_(void) { return lim && now_ms() - t0 >= lim; }
static void one(char *b, int show) { int n = atoi_(b), r0, r1, i; char *s = b, w[40]; while (*s != ' ') s++; s++; while (*s != ' ') s++; if (!cgp_read(s + 1, &r0, &r1)) { SAY("%d bad", n); return; } if (how_) { Ask a; memset(&a, 0, sizeof a); a.how = B_SIM; a.plies = how_ == 1 ? 2 : 4; a.arms = 15; a.left = -1; a.lead = r0 - r1; brain_free = lim; { u8 k = inbag, i_; static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; u8 un[27]; memset(&G, 0, sizeof G); memcpy(un, dist, 27); for (i = 0; i < 240; i++) if ((i & 15) < 15 && let[0][i]) un[let[0][i] & BLANK ? 0 : let[0][i]]--; for (i_ = 0; i_ < 27; i_++) un[i_] -= rk[i_]; G.nbag = k; memcpy(G.rack[0], rk, 27); { u8 z = 0; for (i_ = 0; i_ < 27; i_++) while (un[i_]) { un[i_]--; if (z < k) G.bag[z] = i_; else G.rack[1][i_]++; z++; } } G.score[0] = r0; G.score[1] = r1; } t0 = now_ms(); brain(&a); t0 = now_ms() - t0; cgp_play(&top[0], w); SAY("%d 1 0 0 0 %d %d %s", n, (int)sim.n, (int)t0, w); return; }
  t0 = now_ms(); peg_time = lim; peg_clock = now_ms; eg_stop = stop_; if (!peg_run(r0 - r1)) { SAY("%d no", n); return; } t0 = now_ms() - t0; cgp_play(&top[0], w); SAY("%d %d %d %d %d %d %d %s", n, peg.cases, peg.stage, peg.proven, pegc[0].win, (int)pegc[0].gain, (int)t0, w);
  for (i = 0; i < show && i < peg.n; i++) { cgp_play(&pegc[i].p, w); SAY("   %2d %s  win %d of %d  gain %d  depth %d open %d", i + 1, w, pegc[i].win, 2 * peg.cases, (int)pegc[i].gain, pegc[i].depth, pegc[i].open); } }
#ifdef GC
extern u32 *presets; extern void *prerest;
void main_(void) { static char cf[64] ALIGN32; const RomFile *r; char *p, *q, lx[8]; if (!cd_start()) return; r = rom_file("CFG"); cd_read(cf, r->at, 64); memcpy(lx, cf, 5); lx[5] = 0; lim = atoi_(cf + 6); { char *q_ = cf + 6; while (*q_ >= '0') q_++; how_ = *q_ == ' ' ? q_[1] - '0' : 0; } presets = room(PRES * 4); prerest = room(PRES * 16); if (!data_load(lx, 0, 0)) return; r = rom_file("POS"); p = room(r->size + 64); cd_read(p, r->at, r->size); p[r->size] = 0; brain_memory(room(4 << 20), 4 << 20, room(4 << 20), 4 << 20); for (; *p > ' '; p = q + 1) { for (q = p; *q != '\n' && *q; q++) ; if (!*q) q--; *q = 0; one(p, 0); } out("END"); }
#else
int main(int c, char **v) { FILE *f = fopen(v[2], "r"); char b[400]; data_dir = getenv("DATA"); if (!data_load(v[1], 0, 0)) return 1; lim = atoi(v[3]); eg_memory(calloc(1, 4 << 20), 4 << 20, calloc(1, 4 << 20), 4 << 20); while (fgets(b, sizeof b, f)) one(b, c > 4 ? atoi(v[4]) : 0); return 0; }
#endif
