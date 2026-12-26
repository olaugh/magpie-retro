/* Games in pairs with the same bags: A begins one, B the other. match LEXICON PAIRS SEED MINUTES A B, where a player is HOW,PLIES,ARMS (brain.h). On the console the line is the file CFG, and the clocks are the console's own.
   "G pair game scoreA scoreB secondsA secondsB turns overtime", at the end the totals; "B ..": the longest turns */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "data.h"
#include "game.h"
#include "sim.h"
#include "eg.h"
#include "peg.h"
#include "brain.h"
#include "heat.h"
void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 n) { return 0; } u16 v_ticks(void) { return 0; } void think_tick(void) { } u8 data_stop;
#ifdef GC
#include "hw.h"
extern u32 *presets; extern void *prerest;
#define SAY out
#else
#define SAY(...) (printf(__VA_ARGS__), putchar('\n'), fflush(stdout))
#endif
static int num(const char **p) { int n = 0; while (**p == ' ' || **p == ',') ++*p; while (**p >= '0' && **p <= '9') n = n * 10 + *(*p)++ - '0'; return n; }
static u32 cnt[6], ms[6], most[6], ssum[6], solved; static void run(const char *p) { int pairs = num(&p), seed_ = num(&p), min = num(&p), g, s, i; Ask pl[2]; for (i = 0; i < 2; i++) { pl[i].how = num(&p); pl[i].plies = num(&p); pl[i].arms = num(&p); }
  for (g = 0; g < pairs; g++) for (s = 0; s < 2; s++) { s32 left[2]; int turns = 0; left[0] = left[1] = min * 60000; game_new((u16)((seed_ + g) * 40503u + 1), s); while (!G.over) { u8 t = G.turn; Play q; u32 a, w; game_ready(); pl[t].left = min ? left[t] : -1; pl[t].lead = G.score[t] - G.score[1 - t]; a = now_ms(); brain(&pl[t]); q = top[0]; a = now_ms() - a; left[t] -= a; turns++; w = thought.what; if (pl[t].how) { cnt[w]++; ms[w] += a; if (a > most[w]) most[w] = a; if (w == T_SIM) ssum[w] += sim.n; if (thought.sure) ssum[w == T_SIM ? 5 : w]++; } game_commit(&q); }
    SAY("G %d %d %d %d %ld %ld %d %d", seed_ + g, s, G.score[0], G.score[1], (long)(min * 60000 - left[0]) / 1000, (long)(min * 60000 - left[1]) / 1000, turns, left[0] < 0 || left[1] < 0); }
  for (i = 1; i < 5; i++) if (cnt[i]) SAY("B %s turns %lu mean ms %lu most %lu, %s %lu", i == 1 ? "static" : i == 2 ? "sim" : i == 3 ? "peg" : "end", (unsigned long)cnt[i], (unsigned long)(ms[i] / cnt[i]), (unsigned long)most[i], i == 2 ? "iterations a turn" : "solved", (unsigned long)(i == 2 ? ssum[2] / cnt[2] : ssum[i])); if (cnt[2]) SAY("B sim stopped early %lu", (unsigned long)ssum[5]); SAY("END"); }
#ifdef GC
void main_(void) { static char cf[64] ALIGN32; const RomFile *r; char lx[8]; if (!cd_start()) return; r = rom_file("CFG"); cd_read(cf, r->at, 64); memcpy(lx, cf, 5); lx[5] = 0; presets = room(PRES * 4); prerest = room(PRES * 16); if (!data_load(lx, 0, 0)) return; brain_memory(room(4 << 20), 4 << 20, room(4 << 20), 4 << 20); run(cf + 6); }
#else
extern u8 clock_kind; static void kind_(void) { clock_kind = thought.what == T_PEG || thought.what == T_END; }
int main(int c, char **v) { static char b[200]; int i; brain_tick = kind_; data_dir = getenv("DATA"); if (!data_load(v[1], 0, 0)) return 1; brain_memory(calloc(1, 4 << 20), 4 << 20, calloc(1, 4 << 20), 4 << 20); for (i = 2; i < c; i++) { strcat(b, v[i]); strcat(b, " "); } run(b); return 0; }
#endif
