/* On tools/r68: the positions of genpos (r68 -d: words, leaves, rated players, positions), clocks for each; the port's memory as disk.h has it. BASE: engine/ instead, to compare.
   Out: L what m68_plan chose; P phase kind blanks bag, clocks of setting up the rack, of the search, equity, equity expected, play; M clocks of putting a play on the board (the cross checks); S see SIMS. FEW: a blank is only so many letters */
#include "game.h"
#include "sim.h"
#define PORT(a) (*(volatile u32 *)(a))
#define CLK PORT(0xFF0008)
void put_c(char c) { *(volatile u8 *)0xFF0000 = c; } void put_s(const char *s) { while (*s) put_c(*s++); } void put_n(s32 v) { char b[12]; u8 i = 0; if (v < 0) { put_c('-'); v = -v; } do { b[i++] = '0' + v % 10; v /= 10; } while (v); while (i) put_c(b[--i]); put_c(' '); }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; } void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = c; return d; }
u16 v_ticks(void) { return CLK >> 17; }
void think_tick(void) {}
#ifndef BASE
#include "disk.h"
#else           /* engine/, for comparison: the tables put into memory by r68, the words in one block */
#include "magpie68.h"
#ifndef LV
#define LV 0
#endif
static u32 dpos; static u8 dnum; static s32 rd(void *to, u32 n) { PORT(0xFF0010) = (u32)to; PORT(0xFF0014) = (u32)dnum << 24 | dpos; PORT(0xFF0018) = n; n = PORT(0xFF0018); dpos += n; return n; }
static void dopen(u8 f) { dnum = f; dpos = 0; }
static u8 *fr = (u8 *)MEMA; static void *get(u32 n) { u8 *p = fr; fr += (n + 1) & ~1UL; return p; }
static void load(void) { static Tables68 t; u32 n; dopen(0); rd(&n, 4); dpos = 0; n = n * 3 + 4 + (n & 1); t.words = get(n); rd((void *)t.words, n); t.leavesize = LV ? LV : 62948; t.leaves = get(t.leavesize); dopen(1); rd((void *)t.leaves, t.leavesize); t.room = get(M68_ROOM); if (!m68_open(&t)) { put_s("tables?\n"); PORT(0xFF0004) = 9; } }
#endif
#ifdef CHECK68
extern void ck_report(void);
#endif
#ifndef WANTED
#define WANTED 1
#endif
static u8 posb[40000]; static u8 *p; static void rack7(u8 *r) { u8 i; for (i = 0; i < 27; i++) r[i] = 0; for (i = 0; i < 7; i++, p++) if (*p < 27) r[*p]++; }
int main(void) { u32 a, b, c, d; u8 i; static u8 r[27]; load();
#ifdef STACK      /* how deep does it go */
  { u32 *q = (u32 *)&a - 40; u16 i; for (i = 0; i < 1500; i++) *q-- = 0x5A5A5A5AUL; }
#endif
  dopen(3); rd(posb, 40000); p = posb; for (;;) switch (*p++) { case 0:
#ifdef CHECK68
    ck_report();
#endif
#ifdef STACK
    { u32 *q = (u32 *)&a - 40; u16 i, m = 0; for (i = 0; i < 1500; i++) if (*q-- != 0x5A5A5A5AUL) m = i; put_s("STACK "); put_n((m + 40) * 4L); put_s("bytes below main\n"); }
#endif
    return 0; case 'N': board_clear(); break;
    case 'M': { static Play q; q.eq = p[0] << 8 | p[1]; q.score = p[2] << 8 | p[3]; q.sq = p[4]; q.dir = p[5]; q.len = p[6]; q.n = p[7]; for (i = 0; i < 16; i++) q.t[i] = p[8 + i]; p += 24; a = CLK; board_play(&q); b = CLK; put_s("M "); put_n(b - a); put_c('\n'); break; }
#ifdef SIMS     /* every SIMS-th position with 15 or more in the bag: a simulation of its 8 best plays, 24 iterations. S blanks, clocks of an iteration, wins of the plays */
    case 'P': { static u16 np; static Play best[8]; u8 n, k; p += 2; inbag = *p++; rack7(r); rack7(orack); p += 2; if (inbag < 15 || np++ % SIMS) break; rack_set(r); k = rk[0]; wanted = 8; generate(); n = ntop; if (n < 2) break; for (i = 0; i < n; i++) best[i] = top[i]; sim.plies = SIMPLIES; sim_start(0, 0); for (i = 0; i < n; i++) sim_add(&best[i]); a = CLK; for (i = 0; i < 24; i++) sim_step(); b = CLK; board_stash(0);
      put_s("S "); put_n(k); put_n((b - a) / sim.n); put_n(sim.n); { u32 w = 0; for (i = 0; i < n; i++) w += sim.win[i]; put_n(w); } put_c('\n'); break; }
#else
    case 'P': { u8 ph = *p++, k = *p++; s16 e; inbag = *p++; rack7(r); rack7(orack); e = p[0] << 8 | p[1]; p += 2; a = CLK; rack_set(r); b = CLK; wanted = WANTED;
#ifdef FEW
    if (rk[0]) blanks = FEW;
#endif
    generate(); blanks = 0; c = CLK; put_s("P "); put_n(ph); put_n(k); put_n(rk[0]); put_n(inbag); put_n(b - a); put_n(c - b); put_n(top[0].eq); put_n(e); put_n(top[0].sq | top[0].dir << 8); put_c('\n'); break; }
#endif
    default: put_s("bad file\n"); return 1; } }
