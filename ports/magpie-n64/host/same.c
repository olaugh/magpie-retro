/* The same positions on the Mac and on the PSP, and what the engine finds there: SAME.OUT must be the same file. Times go to TIME.OUT, which is the machine's own.
   One line in SAME.CFG beside the program (or the command line): LEXICON GAMES SEED WHAT CLOCK. WHAT, bits: 1 searches, 2 simulations, 4 endgames, 8 one tile in the bag; both with the budget that the game gives MAGPIE (Makefile), so their times are a whole turn's.
   Games are played by the engine; at every turn: the rack there, two others from the unseen tiles, and racks with one and two blanks; one best play and lists of 15 or 48. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
void simshow(u8 n, const Play *q) { (void)n; (void)q; }        /* no board here to show the simulations' plays on */
#include "heat.h"
#include "wmp.h"
#include "data.h"
#include "platform.h"
#ifdef N64
#include "hw.h"
#include <stdarg.h>
/* two "files" that go to the debugger's window, line by line */
typedef int FILE_; static FILE_ fo = 'o', ft = 't'; static char lb[2][4200]; static int ln_[2];
static void fprintf_(FILE_ *f, const char *s, ...) { static char b[600]; int k = *f == 't', n; va_list a; char *p; va_start(a, s); n = vsprintf(b, s, a); va_end(a); for (p = b; n--; p++) { if (*p == '\n') { char *q = lb[k]; q[ln_[k]] = 0; for (; strlen(q) > 480; q += 480) { char c = q[480]; q[480] = 0; out("%c+%s", k ? 'T' : 'O', q); q[480] = c; } out("%c %s", k ? 'T' : 'O', q); ln_[k] = 0; } else if (ln_[k] < 4199) lb[k][ln_[k]++] = *p; } }
#define fprintf fprintf_
#define FILE FILE_
#define fflush(x)
#define fclose(x)
static u8 *pool_; static void *from_pool(u32 n) { u8 *p; n = (n + 63) & ~63u; p = pool_; pool_ += n; return p; }        /* taken before the words, which fill the rest */
#define malloc(n) from_pool(n)
static void qsort(float *a, long n, int z, int (*c)(const void *, const void *)) { long g, i, j; float x; for (g = n / 2; g; g = g == 2 ? 1 : g * 5 / 11) for (i = g; i < n; i++) { x = a[i]; for (j = i; j >= g && a[j - g] > x; j -= g) a[j] = a[j - g]; a[j] = x; } }
static int num_(const char **p) { int n = 0; while (**p == ' ') ++*p; while (**p > ' ') n = n * 10 + *(*p)++ - '0'; return n; }
#endif
#ifdef __PSP__
#include <pspkernel.h>
#include <psppower.h>
PSP_MODULE_INFO("MAGPIEbench", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
PSP_MAIN_THREAD_STACK_SIZE_KB(256);
PSP_HEAP_SIZE_KB(-1024);
u32 heap_left(void) { return 0; }
#define MARK __asm__ volatile("sll $0, $0, 31")          /* tools/ppsspp-model.patch prints its counts here */
#endif
#ifndef MARK
#define MARK
#endif
#ifdef PROFILE
u32 prof[4000000];
#endif
Heat *heat_room(u8 n) { static Heat h; (void)n; return &h; }
u16 v_ticks(void) { return 0; } u8 v_pad(void) { return 0; } void think_tick(void) { }       /* no time limits: the same on both machines */
u8 data_stop; static FILE *o, *t; static u32 nsearch; static u32 rx; static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; rx &= 0xFFFFFFFFu; return rx % n; }
#ifdef N64
#define ST 1000
#else
#define ST 20000
#endif
typedef struct { double sum, worst; long n; float *all; } Stat; static Stat rs, se[3], ls[3], sm[2][6], sb[3], en, bg;
static void add(Stat *s, double x) { if (!s->all) s->all = malloc(ST * sizeof(float)); if (s->n < ST && s->all) s->all[s->n] = (float)x; s->sum += x; s->n++; if (x > s->worst) s->worst = x; }
static int cmpf(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return x < y ? -1 : x > y; }
static void tell(const char *n, Stat *s) { long k = s->n > ST ? ST : s->n; if (!s->n) return; qsort(s->all, k, sizeof(float), cmpf); fprintf(t, "%-34s %6ld  mean %9.2f  median %9.2f  95%% %9.2f  worst %9.2f ms\n", n, s->n, s->sum / s->n / 1000, s->all[k / 2] / 1000, s->all[k * 95 / 100] / 1000, s->worst / 1000); }
static void plays(const char *what) { int i, j; fprintf(o, "%s %d:", what, ntop); for (i = 0; i < ntop; i++) { const Play *p = &top[i]; fprintf(o, " %d/%d/%d.%02x.", p->eq, p->score, p->dir, p->sq); for (j = 0; j < 16 && (j < p->len || p->t[j]); j++) fprintf(o, "%c", p->t[j] ? (p->t[j] & BLANK ? 96 : 64) + (p->t[j] & 31) : '.'); } fprintf(o, "\n"); }
static void one(const u8 *r) { int k = r[0] > 2 ? 2 : r[0]; u32 a; nsearch++; a = now_us(); rack_set(r); add(&rs, (u32)(now_us() - a)); wanted = 1; a = now_us(); generate(); add(&se[k], (u32)(now_us() - a)); fprintf(o, "%lu ", (unsigned long)plays_seen); plays("one");
  if (nsearch % 5 == 0) { wanted = nsearch % 2 ? 15 : 48; a = now_us(); generate(); add(&ls[k], (u32)(now_us() - a)); plays("list"); } }
#ifdef N64
void main_(void)
#else
int main(int c, char **v)
#endif
{ char lx[16] = "NWL23", dirn[80] = ""; int games = 2, seed = 1, what = 15, clock = 333, g, i, j, k, n; u32 a; FILE *f;
#ifndef N64
  { static char p[80]; if (v[0]) { strncpy(p, v[0], 70); for (i = strlen(p); i && p[i - 1] != '/'; i--) ; p[i] = 0; strcpy(dirn, p); } }
#endif
#ifdef N64
  { const RomFile *r = rom_file("CFG"); static char b[64] ALIGN16; const char *p = b; pi_read(b, r->at, 64); b[63] = 0; for (i = 0; *p > ' '; i++) lx[i] = *p++; lx[i] = 0; games = num_(&p); seed = num_(&p); what = num_(&p); pool_ = room(100 << 10); if (ram_size <= 0x400000 && room_left() > 2290 << 10) room(room_left() - (2290 << 10)); /* as much as the game leaves for the words */ o = &fo; t = &ft; clock = 0; }
#elif defined __PSP__
  { char b[100]; sprintf(b, "%sSAME.CFG", dirn); if ((f = fopen(b, "r")) != 0) { fscanf(f, "%15s %d %d %d %d", lx, &games, &seed, &what, &clock); fclose(f); } data_dir = dirn; scePowerSetClockFrequency(clock, clock, clock / 2); sprintf(b, "%sSAME.OUT", dirn); o = fopen(b, "w"); sprintf(b, "%sTIME.OUT", dirn); t = fopen(b, "w"); }
#else
  if (c > 1) strcpy(lx, v[1]); if (c > 2) games = atoi(v[2]); if (c > 3) seed = atoi(v[3]); if (c > 4) what = atoi(v[4]); data_dir = getenv("DATA"); o = fopen(getenv("OUT"), "w"); t = fopen("/dev/null", "w");
#endif
  if (!o || !t) goto end; now_init(); rx = (u32)seed * 2654435761u + 1; rx &= 0xFFFFFFFFu; a = now_us(); if (!data_load(lx, 0, 0)) { fprintf(o, "no words\n"); fclose(o); fclose(t); goto end; } fprintf(t, "%s, clock %d, words read in %.2f s\n", lx, clock, (u32)(now_us() - a) / 1e6);
  MARK;
  for (g = 0; g < games; g++) { static u8 bag[100]; game_new((u16)R(65535), 0); while (!G.over) { u8 r[27], q[27]; int nu = 0; Play p; game_ready(); memcpy(r, G.rack[G.turn], 27); fprintf(o, "game %d turn %d\n", g, G.n);
      if (what & 1) { one(r); for (i = 0; i < 27; i++) for (j = 0; j < G.rack[0][i] + G.rack[1][i]; j++) bag[nu++] = i; for (i = 0; i < G.nbag; i++) bag[nu++] = G.bag[i];
        for (k = 0; k < 2; k++) { memset(q, 0, 27); for (i = 0; i < 7 && i < nu; i++) { u8 x; j = i + R(nu - i); x = bag[i]; bag[i] = bag[j]; bag[j] = x; q[bag[i]]++; } one(q); }
        { int seen = 0; for (i = 0; i < 240; i++) if (let[0][i] & BLANK) seen++;        /* no more blanks than there are: the leaves' shares are looked up by how many are unseen */
        for (k = 1; k < 3 - seen; k++) { memcpy(q, r, 27); while (q[0] < k) { n = 0; for (i = 1; i < 27; i++) n += q[i]; if (!n) break; j = 1 + R(26); if (q[j]) { q[j]--; q[0]++; } } if (q[0] == k) one(q); } } game_ready(); }
      if ((what & 2) && inbag && G.n % 4 == 1) { static Play pl[16]; int y, b = rk[0] > 2 ? 2 : rk[0]; for (y = 0; y < 2; y++) { game_goto(G.n); game_ready(); wanted = 10; generate(); n = ntop; memcpy(pl, top, n * sizeof(Play)); sim.plies = y ? 4 : 2; sim_start(0, G.score[G.turn] - G.score[1 - G.turn]); for (j = 0; j < n; j++) sim_add(&pl[j]); a = now_us(); for (j = 0; j < (y ? 20 : 60); j++) sim_step(); a = now_us() - a; add(&sm[0][sim.plies], (double)a / j); if (!y) add(&sb[b], (double)a / j); fprintf(o, "sim %d:", sim.plies); for (j = 0; j < sim.arms; j++) fprintf(o, " %d/%lu/%ld", sim.cnt[j], (unsigned long)sim.win[j], (long)sim.eq[j]); fprintf(o, "\n"); } game_goto(G.n); game_ready(); }
      if ((what & 4) && !inbag) { a = now_us(); endgame(0, ENDPLAY); a = now_us() - a; add(&en, (double)a); fprintf(o, "used %d ", endused); plays("end"); game_goto(G.n); game_ready(); }
      if ((what & 8) && inbag == 1) { a = now_us(); k = onebag(BAGPLAYS, G.turn, G.score[G.turn] - G.score[1 - G.turn], 0, 0); add(&bg, (u32)(now_us() - a)); fprintf(o, "bag %d ", k); plays("peg"); game_goto(G.n); game_ready(); }
      wanted = 1; generate(); p = top[0]; game_commit(&p); } fprintf(o, "over %d %d\n", G.score[0], G.score[1]); fflush(o); }
  MARK;
  { static const char *const bl[3] = {"no blank", "one blank", "two blanks"}; char b[40]; tell("rack and leaves", &rs); for (k = 0; k < 3; k++) { sprintf(b, "best play, %s", bl[k]); tell(b, &se[k]); } for (k = 0; k < 3; k++) { sprintf(b, "15 or 48 plays, %s", bl[k]); tell(b, &ls[k]); } tell("a sample, 2 plies", &sm[0][2]); for (k = 0; k < 3; k++) { sprintf(b, " of which rack with %s", bl[k]); tell(b, &sb[k]); } tell("a sample, 4 plies", &sm[0][4]); tell("endgame, the whole turn", &en); tell("one in the bag, the whole turn", &bg); }
#ifndef OLDGRAPH
  fprintf(t, "pieces read from the cartridge: %u\n", (unsigned)ng_loads);
#endif
  fprintf(o, "END\n"); fprintf(t, "END\n"); fclose(o); fclose(t);
#ifdef PROFILE
  { FILE *f = fopen(getenv("PROF"), "w"); u32 q; for (q = 0; q < 4000000; q++) if (prof[q]) fprintf(f, "%u %u\n", q, prof[q]); fclose(f); }
#endif
end:
#ifdef __PSP__
  sceKernelExitGame();
#endif
#ifndef N64
  return 0;
#endif
  }
