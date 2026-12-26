/* The word search on the machine: every position of a file made on the desktop by the consoles' frozen engine (engine/test/genpos.c), with its best equity. tools/ng -mark prints the clocks between marks;
   timing.py puts them together. Mark after: a play put on the board (res 'M'), the rack set up ('R'), the search ('P', and whether the equity is the desktop's) */
#include "engine.h"
#include "game.h"
#include "sim.h"
#include "../src/words.h"
extern const u8 posfile[]; volatile u16 mark; volatile s32 res; volatile u32 frames; volatile u8 alldone; volatile u16 wrong, searches; u8 bram[BRAMSIZE + 4]; static const u8 *p;
static u32 room[ROOM / 4];
void vframe(void) {} void think_tick(void) {} u16 v_ticks(void) { return (u16)frames; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; } void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = c; return d; }
static void say(s32 r) { res = r; mark++; }
static void rack7(u8 *r) { u8 i; for (i = 0; i < 27; i++) r[i] = 0; for (i = 0; i < 7; i++, p++) if (*p < 27) r[*p]++; }
int main(void) { static u8 r[27]; u8 i; words_open(LEX, room, ROOM); p = posfile; for (;;) switch (*p++) { case 0: say(-1); alldone = 1; for (;;) ;
    case 'N': board_clear(); break;
    case 'M': { static Play q; q.eq = p[0] << 8 | p[1]; q.score = p[2] << 8 | p[3]; q.sq = p[4]; q.dir = p[5]; q.len = p[6]; q.n = p[7]; for (i = 0; i < 16; i++) q.t[i] = p[8 + i]; p += 24; say(0); board_play(&q); say('M' << 24); break; }
    case 'P': { u8 ph = *p++, k = *p++; s16 e; (void)k; inbag = *p++; rack7(r); rack7(orack); e = p[0] << 8 | p[1]; p += 2;
#ifdef SIMS     /* a simulation of the best 8 plays, 2 plies, in every SIMS-th position with 15 or more in the bag; the mark says how many samples */
      { static u16 np; static Play best[8]; u8 n, j; if (inbag < 15 || np++ % SIMS) break; rack_set(r); k = rk[0]; wanted = 8; generate(); n = ntop; if (n < 2) break; for (j = 0; j < n; j++) best[j] = top[j]; sim.plies = 2; sim_start(0, 0); for (j = 0; j < n; j++) sim_add(&best[j]); say(0); for (j = 0; j < 24; j++) sim_step(); { u32 w = 0; for (j = 0; j < n; j++) w += sim.win[j]; say((u32)'S' << 24 | (u32)k << 16 | (u16)w); } board_stash(0); break; }
#endif
      say(0); rack_set(r); say((u32)'R' << 24); wanted = 1; generate(); searches++; if (top[0].eq != e) wrong++; say((u32)'P' << 24 | (u32)rk[0] << 20 | (u32)ph << 16 | (u32)(top[0].eq != e) << 15 | inbag); break; }
    default: wrong = 9999; for (;;) ; } }
