/* On the bare 68000 of tools/r68: games of the engine with itself, clocks for each turn. CONSOLE: the consoles' word graph and search, to compare.
   Every line: T game turn blanks bag racksize, clocks of setting up the rack, searching, playing it, equity */
#include "game.h"
#include "sim.h"
#define PORT(a) (*(volatile u32 *)(a))
#define CLK PORT(0xFF0008)
void put_c(char c) { *(volatile u8 *)0xFF0000 = c; } void put_s(const char *s) { while (*s) put_c(*s++); } void put_n(s32 v) { char b[12]; u8 i = 0; if (v < 0) { put_c('-'); v = -v; } do { b[i++] = '0' + v % 10; v /= 10; } while (v); while (i) put_c(b[--i]); put_c(' '); }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; } void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = c; return d; }
u16 v_ticks(void) { return CLK >> 17; } u32 nticks; void think_tick(void) { nticks++; }
#ifdef MAIN
#elif !defined(CONSOLE)
#include "magpie68.h"
extern s16 *leaves; extern u8 leaf5; static u32 room[M68_ROOM / 4];
static void load(void) { static Tables68 t; t.words = (void *)D68AT; t.leaves = (void *)LVSAT; t.leavesize = LEAF5 ? 402750UL : 62948UL; t.room = room;
#ifdef KIDSAT     /* the words in two blocks */
  t.children = (void *)KIDSAT;
#endif
  if (!m68_open(&t)) { put_s("tables?\n"); PORT(0xFF0004) = 9; } }
#else
static void load(void) {}
#endif
#if defined(CHECK68) && !defined(MAIN)
extern void ck_report(void), ck_leaves4(const u8 *r);
/* racks drawn from what is unseen, of 1 to 7 tiles */
static void racks(void) { static const u8 d[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; static u8 bag[100], r[27]; static u16 sd = 12345; u8 i, j, k, n, t, u = 0, un[27]; s16 *keep = leaves; u8 ob = inbag, five = leaf5; leaves = (s16 *)LV4AT + 10;
  for (t = 0; t < 27; t++) un[t] = d[t]; for (i = 0; i < 240; i++) if ((t = let[0][i]) != 0) un[t & BLANK ? 0 : t]--; for (t = 0; t < 27; t++) for (i = 0; i < un[t]; i++) bag[u++] = t; if (u > 15) for (k = 0; k < 8; k++) { for (t = 0; t < 27; t++) r[t] = 0; n = k % 4 == 3 ? 1 + sd % 7 : 7; for (i = 0; i < n; i++) { sd ^= sd << 7; sd ^= sd >> 9; sd ^= sd << 8; j = i + sd % (u - i); t = bag[j]; bag[j] = bag[i]; bag[i] = t; r[t]++; } inbag = u - 14; ck_leaves4(r); }
  inbag = ob; leaves = keep; leaf5 = five; }
#endif
#ifndef FIRSTG
#define FIRSTG 0
#endif
#ifndef GAMES
#define GAMES 6
#endif
#ifdef JOBS       /* a simulation of the 8 best plays, an endgame, one tile in the bag, at the first turn of each game where they fit. Line: J what game blanks clocks count */
static u8 *jobsof;
static void job(const char *w, u16 g, u8 k, u32 c, u32 n) { put_s("J "); put_s(w); put_n(g); put_n(k); put_n(c); put_n(n); put_c('\n'); }
extern u8 endused; void board_stash(u8 save);
static void jobs(u16 g, u8 *did) { u32 a; u8 i, k = rk[0], n = 0; static Play best[8]; for (i = 0; i < 27; i++) n += rk[i] + orack[i];
  if ((G.n == 4 && !(*did & 1)) || (G.n == 12 && !(*did & 2))) { *did |= G.n == 4 ? 1 : 2; wanted = 8; generate(); n = ntop; for (i = 0; i < n; i++) best[i] = top[i]; sim.plies = 2; sim_start(G.turn, G.score[G.turn] - G.score[1 - G.turn]); for (i = 0; i < n; i++) sim_add(&best[i]); if (n > 1) { a = CLK; for (i = 0; i < 24; i++) sim_step(); job("sim2 ", g, k, CLK - a, sim.n); } game_ready(); board_stash(0); }
  if (!G.nbag && !(*did & 4)) { *did |= 4; if (k) blanks = 4; a = CLK; endgame(0, 16); job("endgame ", g, k, CLK - a, endused); blanks = 0; game_ready(); }
  if (G.nbag == 1 && !(*did & 8)) { *did |= 8; a = CLK; i = onebag(5, G.turn, G.score[G.turn] - G.score[1 - G.turn], 0, 0); job("onebag ", g, k, CLK - a, i); game_ready(); } }
#endif
#ifndef MAIN
int main(void) { u16 g; load();
#ifdef STACK      /* how deep does it go */
  { u32 *q = (u32 *)&g - 64; u16 i; for (i = 0; i < 2000; i++) *q-- = 0x5A5A5A5AUL; }
#endif
  for (g = FIRSTG; g < FIRSTG + GAMES; g++) { game_new(g + 1, 0);
#ifdef JOBS
    { static u8 did; did = 0; jobsof = &did; }
#endif
    while (!G.over) { u32 a, b, c, d, r; u8 k, n = 0, i;
#ifdef CHECK68
    racks();
#endif
    
#ifdef JOBS
    game_ready(); jobs(g, jobsof);
#endif
    a = CLK; game_ready(); b = CLK; r = b - a; wanted = 1; k = rk[0]; for (i = 0; i < 27; i++) n += rk[i];
#ifdef FEW
    if (k) blanks = FEW;
#endif
    generate(); blanks = 0; c = CLK; put_s("T "); put_n(g); put_n(G.n); put_n(k); put_n(G.nbag); put_n(n); { s16 e = top[0].eq; static Play p; p = top[0]; d = CLK; game_commit(&p); d = CLK - d; put_n(r); put_n(c - b); put_n(d); put_n(e); } put_c('\n'); } }
#ifdef CHECK68
  ck_report();
#endif
#ifdef STACK
  { u32 *q = (u32 *)&g - 64; u16 i, m = 0; for (i = 0; i < 2000; i++) if (*q-- != 0x5A5A5A5AUL) m = i; put_s("S "); put_n((m + 64) * 4L); put_s("bytes of stack below main\n"); }
#endif
  return 0; }
#endif
