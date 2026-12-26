/* Times the engine on the machine it runs on: BENCH LEXICON [g|m] [GAMES]. Games played by the engine, always the same; every search of a turn is timed by the processor's own clock counter,
   with the word graph and with the word map; then samples of simulations, endgames, and turns with one tile in the bag. Results go to BENCH.OUT. g: do not load the word map */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
#include "heat.h"
#include "wmp.h"
#include "data.h"
#ifdef __DJGPP__
static inline unsigned long long tsc(void) { unsigned long long t; __asm__ volatile("rdtsc" : "=A"(t)); return t; }
#else
#include <time.h>
static unsigned long long tsc(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
#endif
#ifdef HEATMAP
Heat *heat_room(u8 n) { static Heat h; (void)n; return &h; }
#endif
u16 v_ticks(void) { return (u16)(now_us() / 16667); } u8 v_pad(void) { return 0; } void think_tick(void) { }
u8 data_stop; static FILE *out; static double mhz;
#define SAY(...) { printf(__VA_ARGS__); fprintf(out, __VA_ARGS__); fflush(out); }
typedef struct { double sum, worst; long n; } Stat; static void add(Stat *s, double x) { s->sum += x; s->n++; if (x > s->worst) s->worst = x; }
static void say(const char *what, const Stat *s) { if (s->n) SAY("%-44s %6ld  %9.2f ms  worst %9.2f\n", what, s->n, s->sum / s->n / mhz / 1000, s->worst / mhz / 1000) }
static u32 rx = 12345; static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
int main(int c, char **v) { const char *lx = c > 1 ? v[1] : "NWL23"; int games = c > 3 ? atoi(v[3]) : 3, g, m, k, i, j; u32 t0, t1; unsigned long long a, b; static Stat rack, se[2][3], sm[2][6], en[2][2], bag[2]; static Game keep[8]; int nk = 0; char nm[60]; 
  now_init(); out = fopen("BENCH.OUT", "w"); t1 = now_us(); while ((t0 = now_us()) == t1) ; a = tsc(); while ((t1 = now_us()) - t0 < 900000) ; b = tsc(); mhz = (double)(b - a) / (t1 - t0); SAY("clock %.1f MHz; free memory %lu KB\n", mhz, (unsigned long)(free_ram() >> 10))
  t0 = now_us(); if (!data_load(lx, !(c > 2 && v[2][0] == 'g'), 0)) { SAY("no files for %s\n", lx) return 1; } t1 = now_us(); SAY("%s loaded in %.1f s; word map %s%s; free memory after it %lu KB\n", lx, (t1 - t0) / 1e6, wmp_on ? "there" : "not there: ", map_note, (unsigned long)(free_ram() >> 10))
  for (g = 0; g < games; g++) { game_new(g + 1, 0); while (!G.over) { u8 r[27], q[27]; game_ready(); memcpy(r, rk, 27); if (nk < 8 && G.n == 6 + nk % 4 * 3) keep[nk++] = G;
      for (k = 0; k < 3; k++) { memcpy(q, r, 27); if (r[0] > k) continue; while (q[0] < k) { int t = 0; for (i = 1; i < 27; i++) t += q[i]; if (!t) break; j = 1 + R(26); if (q[j]) { q[j]--; q[0]++; } } if (q[0] != k) continue; if (k == 2 && G.n % 3 && !r[0]) continue;
        a = tsc(); rack_set(q); b = tsc(); add(&rack, b - a); for (m = 0; m <= wmp_on; m++) { wmp_force = m ? 2 : 1; wanted = 1; a = tsc(); generate(); b = tsc(); add(&se[m][k], b - a); } }
      wmp_force = 0; game_ready(); if (!inbag) for (m = 0; m <= wmp_on; m++) for (k = 0; k < 2; k++) { if (g > 1 && k) continue; game_ready(); wmp_force = m ? 2 : 1; a = tsc(); endgame(0, k ? 200 : 50); b = tsc(); add(&en[m][k], (double)(b - a) / endused); }
      if (inbag == 1) for (m = 0; m <= wmp_on; m++) { game_ready(); wmp_force = m ? 2 : 1; a = tsc(); onebag(8, G.turn, G.score[G.turn] - G.score[1 - G.turn], 0, 0); b = tsc(); add(&bag[m], b - a); }
      wmp_force = 0; game_goto(G.n); game_ready(); wanted = 1; generate(); { Play p = top[0]; game_commit(&p); } } }
  SAY("rack and leaves, then searches for one best play\n") say("rack_set", &rack); for (m = 0; m < 2; m++) for (k = 0; k < 3; k++) { sprintf(nm, "word %s, %d blanks", m ? "map" : "graph", k); say(nm, &se[m][k]); }
  for (i = 0; i < nk; i++) { G = keep[i]; for (m = 0; m <= wmp_on; m++) for (k = 1; k < 6; k++) { int n = wmp_on && !m ? 6 : 30; wmp_force = m ? 2 : 1; game_goto(G.n); game_ready(); wanted = 10; generate(); sim.plies = k; { int nn = ntop; static Play p[16]; for (j = 0; j < nn; j++) p[j] = top[j]; sim_start(0, 0); for (j = 0; j < nn; j++) sim_add(&p[j]); } a = tsc(); for (j = 0; j < n; j++) sim_step(); b = tsc(); add(&sm[m][k], (double)(b - a) / n); } }
  SAY("one sample of one play in a simulation\n") for (m = 0; m < 2; m++) for (k = 1; k < 6; k++) { sprintf(nm, "word %s, %d plies", m ? "map" : "graph", k); say(nm, &sm[m][k]); }
  SAY("endgames, for each of the searches they made; one tile in the bag, a whole turn\n") for (m = 0; m < 2; m++) { for (k = 0; k < 2; k++) { sprintf(nm, "endgame, word %s, %d searches", m ? "map" : "graph", k ? 200 : 50); say(nm, &en[m][k]); } sprintf(nm, "one in the bag, word %s, 8 plays", m ? "map" : "graph"); say(nm, &bag[m]); }
  SAY("END\n") fclose(out); return 0; }
