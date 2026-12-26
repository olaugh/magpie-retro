/* The endgame alone. On the Mac: egtest LEXICON POSITIONS NODES: solves the CGP positions of an empty bag; NODES: allowed, 0 any. A line: number, value, depth, solved, nodes, leaves, arcs, plays looked at, boards changed, lines, seconds, the play.
   On the console: the same with the file POS of the disc and a limit in milliseconds in CFG; it also tells which play was the best after each of the MARKS: "M number ms play value depth".
   egtest LEXICON POSITIONS NODES PLAYS: what plays are worth: PLAYS has lines "number play"; a line each: number, play, value for the one who lays it, solved */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "data.h"
#include "eg.h"
#include "sim.h"
#include "heat.h"
void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 n) { return 0; } u16 v_ticks(void) { return 0; } void think_tick(void) { } u8 data_stop;
#ifdef GC
#include "hw.h"
#include "cgp.h"
extern u32 *presets; extern void *prerest; static u32 t0, lim; static u32 marks[] = {100, 300, 1000, 3000, 10000, 30000, 100000, 300000, 0}; static u8 mk; static Play now_; static s16 nowv; static u8 nowd; static int num;
static void told(u32 t) { char w[40]; while (marks[mk] && marks[mk] <= lim && t >= marks[mk]) { cgp_play(&now_, w); out("M %d %lu %s %d %d", num, marks[mk], w, nowv, nowd); mk++; } }
static u8 stop_(void) { u32 t = now_ms() - t0; told(t); return t >= lim; } static void news(const Play *p, s16 v, u8 d) { now_ = *p; nowv = v; nowd = d; }
void main_(void) { static char cf[64] ALIGN32; const RomFile *r; char *p, *q, lx[8]; u8 i; u32 ttb, lb; if (!cd_start()) { out("no disc"); return; } r = rom_file("CFG"); cd_read(cf, r->at, 64); memcpy(lx, cf, 5); lx[5] = 0; lim = 0; for (p = cf + 6; *p >= '0'; p++) lim = lim * 10 + *p - '0'; ttb = 0; for (p++; *p >= '0'; p++) ttb = ttb * 10 + *p - '0'; lb = 0; for (p++; *p >= '0'; p++) lb = lb * 10 + *p - '0';
  presets = room(PRES * 4); prerest = room(PRES * 16); if (!data_load(lx, 0, 0)) { out("no words"); return; } r = rom_file("POS"); p = room(r->size + 64); cd_read(p, r->at, r->size); p[r->size] = 0; eg_memory(room(ttb * 1024), ttb * 1024, room(lb * 1024), lb * 1024); eg_stop = stop_; eg_news = news;
  for (; *p > ' '; p = q + 1) { Play b; char w[40]; int r0, r1; u32 t; for (q = p; *q != '\n' && *q; q++) ; if (!*q) q--; *q = 0; num = 0; for (; *p >= '0'; p++) num = num * 10 + *p - '0'; for (p++; *p != ' '; p++) ; p++; if (!cgp_read(p, &r0, &r1)) { out("%d bad", num); continue; } wk_arcs = wk_moves = wk_makes = wk_lines = wk_nodes = 0; mk = 0; memset(&now_, 0, sizeof now_); now_.dir = PASS; t0 = now_ms(); { u32 u = now_us(); eg_begin(0); { u32 v; eg_run(&b, 0); v = now_us(); t = v - u; } now_ = b; nowv = eg.value; nowd = eg.depth; told(0xFFFFFFFF); } eg_end();
    cgp_play(&b, w); out("E %d %d %d %d %lu %lu %lu %lu %lu %lu %lu %s", num, eg.value, eg.depth, eg.solved, eg.nodes, eg.leaves, wk_arcs, wk_moves, wk_makes, wk_lines, t, w); } out("END"); }
#else
#include <time.h>
#include "cgp.h"
static u32 lim; static u8 stop_(void) { return lim && eg.nodes >= lim; }
static u8 find_play(const char *s, Play *q) { static u8 r[27]; int col, row, d = 0, i; const char *w; memset(q, 0, sizeof *q); if (!strncmp(s, "pass", 4)) { q->dir = PASS; return 1; } if (*s >= 'A' && *s <= 'O') { d = 1; col = *s - 'A'; row = atoi(s + 1) - 1; } else { row = atoi(s) - 1; for (w = s; *w <= '9'; w++) ; col = *w - 'A'; } w = strchr(s, ' ') + 1; q->sq = row << 4 | col; q->dir = d;
  { u8 at = d ? SWAP(q->sq) : q->sq; for (i = 0; w[i] > ' '; i++) if (!let[d][(u8)(at + i)]) { q->t[i] = w[i] >= 'a' ? BLANK | (w[i] - 96) : w[i] - 64; q->n++; } q->len = i; { int sum = 0, cs = 0, wm = 1; for (i = 0; i < q->len; i++) { u8 a = at + i, t = q->t[i], b, v, m, l; if (!t) { u8 o = let[d][a]; if (!(o & BLANK)) sum += points[o]; continue; } b = bon[a]; v = t & BLANK ? 0 : points[t]; l = b == 1 ? 2 : b == 2 ? 3 : 1; m = b == 3 ? 2 : b == 4 ? 3 : 1; sum += v * l; wm *= m; if (csc[d][a] != NOCROSS) cs += (csc[d][a] + v * l) * m; } q->score = sum * wm + cs + (q->n == 7 ? 50 : 0); } } return 1; }
int main(int c, char **v) { FILE *f = fopen(v[2], "r"), *g = c > 4 ? fopen(v[4], "r") : 0; char b[400], x[100]; u32 ttb = (getenv("TT") ? atoi(getenv("TT")) : 4096) * 1024u, lb = (getenv("LISTS") ? atoi(getenv("LISTS")) : 4096) * 1024u; data_dir = getenv("DATA"); if (!data_load(v[1], 0, 0)) return 1; lim = atoi(v[3]); eg_memory(calloc(1, ttb), ttb, calloc(1, lb), lb); eg_stop = stop_;
  if (g) { static char pos[2000][400]; while (fgets(b, sizeof b, f)) strcpy(pos[atoi(b)], b); while (fgets(x, sizeof x, g)) { Play p, q; int r0, r1, n = atoi(x), i, val; char *s = pos[n], *y = strchr(x, ' ') + 1; u8 k[27], left = 0; y[strcspn(y, "\n")] = 0; if (!cgp_read(strchr(strchr(s, ' ') + 1, ' ') + 1, &r0, &r1)) return 1; find_play(y, &p); memcpy(k, rk, 27); if (p.dir != PASS) { board_play(&p); for (i = 0; i < p.len; i++) if (p.t[i]) k[p.t[i] & BLANK ? 0 : p.t[i]]--; } for (i = 0; i < 27; i++) left += k[i];
      if (!left) { val = p.score; for (i = 0; i < 27; i++) val += 2 * points[i] * orack[i]; printf("%d %s %d 1\n", n, y, val); } else { u8 o[27]; memcpy(o, orack, 27); memcpy(orack, k, 27); rack_set(o); eg_begin(p.dir == PASS); eg_run(&q, 0); eg_end(); printf("%d %s %d %d\n", n, y, p.score - eg.value, eg.solved); } fflush(stdout); } return 0; }
  while (fgets(b, sizeof b, f)) { Play p; char w[40]; int n = atoi(b); clock_t t = clock(); int r0, r1; if (!cgp_read(strchr(strchr(b, ' ') + 1, ' ') + 1, &r0, &r1)) { printf("%d bad\n", n); continue; } wk_arcs = wk_moves = wk_makes = wk_lines = wk_nodes = 0; eg_begin(0); eg_run(&p, 0); eg_end(); cgp_play(&p, w); printf("%d %d %d %d %u %u %u %u %u %u %.4f %s\n", n, eg.value, eg.depth, eg.solved, eg.nodes, eg.leaves, wk_arcs, wk_moves, wk_makes, wk_lines, (double)(clock() - t) / CLOCKS_PER_SEC, w); fflush(stdout); } return 0; }
#endif
