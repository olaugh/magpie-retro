/* The same positions on the Mac and on the PlayStation, and what the engine finds there: the lines that begin with O must be the same. Those with T are times.
   One line in the file CFG on the disc (or the command line): LEXICON GAMES SEED WHAT CLOCK. WHAT, bits: 1 searches, 2 simulations, 4 endgames, 8 one tile in the bag; both with the budget that the game gives MAGPIE (Makefile), so their times are a whole turn's.
   Games are played by the engine; at every turn: the rack there, two others from the unseen tiles, and racks with one and two blanks; one best play and lists of 15 or 48. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
void simshow(u8 n, const Play *q) { (void)n; (void)q; }        /* no board here to show the simulations' plays on */
#include "heat.h"
#include "data.h"
#include "platform.h"
#ifdef PSX
#include "hw.h"
extern u8 wk_want; extern u32 *presets; extern void *prerest;
#include <stdarg.h>
/* two "files" that go to the debugger's window, line by line */
typedef int FILE_; static FILE_ fo = 'o', ft = 't'; static char lb[2][4200]; static int ln_[2];
static void fprintf_(FILE_ *f, const char *s, ...) { static char b[600]; int k = *f == 't', n; va_list a; char *p; va_start(a, s); n = vsprintf(b, s, a); va_end(a); for (p = b; n--; p++) { if (*p == '\n') { char *q = lb[k]; q[ln_[k]] = 0; for (; strlen(q) > 480; q += 480) { char c = q[480]; q[480] = 0; out("%c+%s", k ? 'T' : 'O', q); q[480] = c; } out("%c %s", k ? 'T' : 'O', q); ln_[k] = 0; } else if (ln_[k] < 4199) lb[k][ln_[k]++] = *p; } }
#define fprintf fprintf_
#define FILE FILE_
#define fflush(x)
#define fclose(x)
static int num_(const char **p) { int n = 0; while (**p == ' ') ++*p; while (**p > ' ') n = n * 10 + *(*p)++ - '0'; return n; }
#endif
#ifndef MARK
#define MARK
#endif
void heat_forget(void) { }
Heat *heat_room(u8 n) { static Heat h; (void)n; return &h; }
u16 v_ticks(void) { return 0; } u8 v_pad(void) { return 0; } void think_tick(void) { }       /* no time limits: the same on both machines */
u8 data_stop; static FILE *o, *t; static u32 nsearch; static u32 rx; static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; rx &= 0xFFFFFFFFu; return rx % n; }
typedef const char *Stat; static Stat rs = "rack", se[3] = {"best0", "best1", "best2"}, ls[3] = {"list0", "list1", "list2"}, sm[2][6] = {{0, 0, "sim2", 0, "sim4"}}, sb[3] = {"sim2_0", "sim2_1", "sim2_2"}, en = "end", bg = "bag";
static void add(Stat *s, u32 x) { fprintf(t, "%s %lu\n", *s, (unsigned long)x); }      /* tools/times.py makes the table */
static void plays(const char *what) { int i, j; fprintf(o, "%s %d:", what, ntop); for (i = 0; i < ntop; i++) { const Play *p = &top[i]; fprintf(o, " %d/%d/%d.%02x.", p->eq, p->score, p->dir, p->sq); for (j = 0; j < 16 && (j < p->len || p->t[j]); j++) fprintf(o, "%c", p->t[j] ? (p->t[j] & BLANK ? 96 : 64) + (p->t[j] & 31) : '.'); } fprintf(o, "\n"); }
static void one(const u8 *r) { int k = r[0] > 2 ? 2 : r[0]; u32 a; nsearch++; a = now_us(); rack_set(r); add(&rs, (u32)(now_us() - a)); wanted = 1; a = now_us(); generate(); add(&se[k], (u32)(now_us() - a)); fprintf(o, "%lu ", (unsigned long)plays_seen); plays("one");
  if (nsearch % 5 == 0) { wanted = nsearch % 2 ? 15 : 48; a = now_us(); generate(); add(&ls[k], (u32)(now_us() - a)); plays("list"); } }
#ifdef PSX
void main_(void)
#else
int main(int c, char **v)
#endif
{ char lx[16] = "NWL23", dirn[80] = ""; int games = 2, seed = 1, what = 15, clock = 333, g, i, j, k, n; u32 a; FILE *f;
#ifndef PSX
  { static char p[80]; if (v[0]) { strncpy(p, v[0], 70); for (i = strlen(p); i && p[i - 1] != '/'; i--) ; p[i] = 0; strcpy(dirn, p); } }
#endif
#ifdef PSX
  { const RomFile *r; static char b[2048]; const char *p = b; if (!cd_start()) { out("no disc"); return; } r = rom_file("CFG"); cd_read(b, r->at, 64); b[63] = 0; for (i = 0; *p > ' '; i++) lx[i] = *p++; lx[i] = 0; games = num_(&p); seed = num_(&p); what = num_(&p); presets = room(PRES * 4); prerest = room(PRES * 16); wk_want = 1; o = &fo; t = &ft; clock = 0; }
#else
  if (c > 1) strcpy(lx, v[1]); if (c > 2) games = atoi(v[2]); if (c > 3) seed = atoi(v[3]); if (c > 4) what = atoi(v[4]); data_dir = getenv("DATA"); o = fopen(getenv("OUT"), "w"); t = fopen(getenv("TIMES") ? getenv("TIMES") : "/dev/null", "w");
#endif
  if (!o || !t) goto end; now_init(); rx = (u32)seed * 2654435761u + 1; rx &= 0xFFFFFFFFu; a = now_us(); if (!data_load(lx, 0, 0)) { fprintf(o, "no words\n"); fclose(o); fclose(t); goto end; } fprintf(t, "load %lu\n", (unsigned long)(now_us() - a));
  MARK;
  for (g = 0; g < games; g++) { static u8 bag[100]; game_new((u16)R(65535), 0); while (!G.over) { u8 r[27], q[27]; int nu = 0; Play p; game_ready(); memcpy(r, G.rack[G.turn], 27); fprintf(o, "game %d turn %d\n", g, G.n);
      if (what & 1) { one(r); for (i = 0; i < 27; i++) for (j = 0; j < G.rack[0][i] + G.rack[1][i]; j++) bag[nu++] = i; for (i = 0; i < G.nbag; i++) bag[nu++] = G.bag[i];
        for (k = 0; k < 2; k++) { memset(q, 0, 27); for (i = 0; i < 7 && i < nu; i++) { u8 x; j = i + R(nu - i); x = bag[i]; bag[i] = bag[j]; bag[j] = x; q[bag[i]]++; } one(q); }
        { int seen = 0; for (i = 0; i < 240; i++) if (let[0][i] & BLANK) seen++;        /* no more blanks than there are: the leaves' shares are looked up by how many are unseen */
        for (k = 1; k < 3 - seen; k++) { memcpy(q, r, 27); while (q[0] < k) { n = 0; for (i = 1; i < 27; i++) n += q[i]; if (!n) break; j = 1 + R(26); if (q[j]) { q[j]--; q[0]++; } } if (q[0] == k) one(q); } } game_ready(); }
      if ((what & 2) && inbag && G.n % 4 == 1) { static Play pl[16]; int y, b = rk[0] > 2 ? 2 : rk[0]; for (y = 0; y < 2; y++) { game_goto(G.n); game_ready(); wanted = 10; generate(); n = ntop; memcpy(pl, top, n * sizeof(Play)); sim.plies = y ? 4 : 2; sim_start(0, G.score[G.turn] - G.score[1 - G.turn]); for (j = 0; j < n; j++) sim_add(&pl[j]); a = now_us(); for (j = 0; j < (y ? 20 : 60); j++) sim_step(); a = now_us() - a; add(&sm[0][sim.plies], a / j); if (!y) add(&sb[b], a / j); fprintf(o, "sim %d:", sim.plies); for (j = 0; j < sim.arms; j++) fprintf(o, " %d/%lu/%ld", sim.cnt[j], (unsigned long)sim.win[j], (long)sim.eq[j]); fprintf(o, "\n"); } game_goto(G.n); game_ready(); }
      if ((what & 4) && !inbag) { a = now_us(); endgame(0, ENDPLAY); a = now_us() - a; add(&en, a); fprintf(o, "used %d ", endused); plays("end"); game_goto(G.n); game_ready(); }
      if ((what & 8) && inbag == 1) { a = now_us(); k = onebag(BAGPLAYS, G.turn, G.score[G.turn] - G.score[1 - G.turn], 0, 0); add(&bg, (u32)(now_us() - a)); fprintf(o, "bag %d ", k); plays("peg"); game_goto(G.n); game_ready(); }
      wanted = 1; generate(); p = top[0]; game_commit(&p); } fprintf(o, "over %d %d\n", G.score[0], G.score[1]); fflush(o); }
  MARK;
  fprintf(o, "END\n"); fprintf(t, "END\n"); fclose(o); fclose(t);
end:
#ifndef PSX
  return 0;
#endif
  }
