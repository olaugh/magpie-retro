/* On the bare 68000 of tools/r68: the positions of genpos, clocks for each. One source for every method, chosen when compiled: TWO this directory's search (one graph if the table has no other),
   BASE the 1 MB version's, else the consoles'. Out: P phase kind blanks bag, clocks of setting up the rack, of the search, equity, play; M clocks of putting a play on the board (the cross checks) */
#include "game.h"
#include "sim.h"
#define PORT(a) (*(volatile u32 *)(a))
#define CLK PORT(0xFF0008)
void put_c(char c) { *(volatile u8 *)0xFF0000 = c; } void put_s(const char *s) { while (*s) put_c(*s++); } void put_n(s32 v) { char b[12]; u8 i = 0; if (v < 0) { put_c('-'); v = -v; } do { b[i++] = '0' + v % 10; v /= 10; } while (v); while (i) put_c(b[--i]); put_c(' '); }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; } void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = c; return d; }
u16 v_ticks(void) { return CLK >> 17; }
#ifdef SIMS
void think_tick(void) {}
#endif
#ifndef LVOFF
#define LVOFF 0
#endif
#ifdef TWO
u8 *g2; u32 rootF, rootB; extern u32 *sets2; extern void *rest2; s16 *leaves; u8 *wknow, leaf5; 
#ifdef ONEWAY
#define SIDES 1
#else
#define SIDES 2
#endif
static u32 room[PRES * 5 * SIDES];
extern void relocate(u32 *from, u32 *to, u32 by);
static void load(void) { u32 *t = (u32 *)GRAPHAT, n = t[0]; relocate(t + 3, t + n / 4, GRAPHAT); rootF = GRAPHAT + t[1]; rootB = t[2] ? GRAPHAT + t[2] : 0; sets2 = room; rest2 = room + PRES * SIDES; leaves = (s16 *)LVSAT + LVOFF; leaf5 = LEAF5; }
#elif defined(BASE)
extern u8 *d68; extern u16 *k68; extern u32 wrap68; extern void *pre68; s16 *leaves; u8 *wknow, leaf5; static u32 room[16300];
static void load(void) { u32 n = *(u32 *)GRAPHAT; d68 = (u8 *)GRAPHAT + 4; k68 = (u16 *)(d68 + n + (n & 1)); wrap68 = (n + 65535) & 0xFFFF0000UL; pre68 = room; leaves = (s16 *)LVSAT + LVOFF; leaf5 = LEAF5; }
#else
static void load(void) {}
#endif
#ifdef CHECK68
extern void ck_report(void);
#endif
#ifndef WANTED
#define WANTED 1
#endif
static u8 *p; static void rack7(u8 *r) { u8 i; for (i = 0; i < 27; i++) r[i] = 0; for (i = 0; i < 7; i++, p++) if (*p < 27) r[*p]++; }
int main(void) { u32 a, b, c, d; u8 i; static u8 r[27]; a = CLK; load(); b = CLK; put_s("L "); put_n(b - a); put_c('\n'); p = (u8 *)POSAT; for (;;) switch (*p++) { case 0:
#ifdef CHECK68
    ck_report();
#endif
    return 0; case 'N': board_clear(); break;
    case 'M': { static Play q; q.eq = p[0] << 8 | p[1]; q.score = p[2] << 8 | p[3]; q.sq = p[4]; q.dir = p[5]; q.len = p[6]; q.n = p[7]; for (i = 0; i < 16; i++) q.t[i] = p[8 + i]; p += 24; a = CLK; board_play(&q); b = CLK; put_s("M "); put_n(b - a); put_c('\n'); break; }
#ifdef SIMS     /* every SIMS-th position with 15 or more in the bag: a simulation of its 8 best plays, 24 iterations. S blanks, clocks of an iteration, wins of the plays */
    case 'P': { static u16 np; static Play best[8]; u8 n, k; p += 2; inbag = *p++; rack7(r); rack7(orack); p += 2; if (inbag < 15 || np++ % SIMS) break; rack_set(r); k = rk[0]; wanted = 8; generate(); n = ntop; if (n < 2) break; for (i = 0; i < n; i++) best[i] = top[i]; sim.plies = SIMPLIES; sim_start(0, 0); for (i = 0; i < n; i++) sim_add(&best[i]); a = CLK; for (i = 0; i < 24; i++) sim_step(); b = CLK; board_stash(0);
      put_s("S "); put_n(k); put_n((b - a) / sim.n); put_n(sim.n); { u32 w = 0; for (i = 0; i < n; i++) w += sim.win[i]; put_n(w); } put_c('\n'); break; }
#else
    case 'P': { u8 ph = *p++, k = *p++; s16 e; inbag = *p++; rack7(r); rack7(orack); e = p[0] << 8 | p[1]; p += 2; a = CLK; rack_set(r); b = CLK; wanted = WANTED; generate(); c = CLK; put_s("P "); put_n(ph); put_n(k); put_n(rk[0]); put_n(inbag); put_n(b - a); put_n(c - b); put_n(top[0].eq); put_n(e); put_n(top[0].sq | top[0].dir << 8); put_c('\n'); break; }
#endif
    default: put_s("bad file\n"); return 1; } }
