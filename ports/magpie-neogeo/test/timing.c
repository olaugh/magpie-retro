/* The word search on the machine: every position of a file made on the desktop by the consoles' frozen engine (engine/test/genpos.c), with its best equity. tools/ng -mark prints the clocks between marks;
   timing.py puts them together. Mark after: a play put on the board (res 'M'), the rack set up ('R'), the search ('P', and whether the equity is the desktop's) */
#include "engine.h"
#include "game.h"
#include "app.h"
#include "sim.h"
#include "../src/words.h"
extern const u8 posfile[]; volatile u16 mark; volatile s32 res; volatile u32 frames; volatile u8 alldone; volatile u16 wrong, searches; u8 bram[BRAMSIZE + 4] __attribute__((aligned(2))); static const u8 *p;
static u32 room[ROOM / 4];
void vframe(void) {} void think_tick(void) FAR {} u16 v_ticks(void) { return (u16)frames; } u8 v_pad(void) { return 0; } u8 you, plies; Best *best_of(u8 n) { static Best b; return &b; } void v_kept(Kept *k, u8 i, u8 save) {} void simshow(u8 n, const Play *q) FAR {} void heat_begin(void) {} void heat_note(const Play *q) {} void heat_done(u8 a) {}
static void tell(s32 r) { res = r; mark++; }
static void rack7(u8 *r) { u8 i; for (i = 0; i < 27; i++) r[i] = 0; for (i = 0; i < 7; i++, p++) if (*p < 27) r[*p]++; }
int main(void) { static u8 r[27]; u8 i; words_open(LEX); words_room(room, ROOM); p = posfile; for (;;) switch (*p++) { case 0: tell(-1); alldone = 1; for (;;) ;
    case 'N': board_clear(); break;
    case 'M': { static Play q; q.eq = p[0] << 8 | p[1]; q.score = p[2] << 8 | p[3]; q.sq = p[4]; q.dir = p[5]; q.len = p[6]; q.n = p[7]; for (i = 0; i < 16; i++) q.t[i] = p[8 + i]; p += 24; tell(0); board_play(&q); tell('M' << 24); break; }
    case 'P': { u8 ph = *p++, k = *p++; s16 e; (void)k; inbag = *p++; rack7(r); rack7(orack); e = p[0] << 8 | p[1]; p += 2;
#ifdef SIMS     /* a simulation of the best 8 plays, 2 plies, in every SIMS-th position with 15 or more in the bag; the mark says how many samples */
      { static u16 np; static Play best[8]; u8 n, j; if (inbag < 15 || np++ % SIMS) break; rack_set(r); k = rk[0]; wanted = 8; generate(); n = ntop; if (n < 2) break; for (j = 0; j < n; j++) best[j] = top[j]; sim.plies = 2; sim_start(0, 0); for (j = 0; j < n; j++) sim_add(&best[j]); tell(0); for (j = 0; j < 24; j++) sim_step(); { u32 w = 0; for (j = 0; j < n; j++) w += sim.win[j]; tell((u32)'S' << 24 | (u32)k << 16 | (u16)w); } board_stash(0); break; }
#endif
      tell(0); rack_set(r); tell((u32)'R' << 24); wanted = 1; generate(); searches++; if (top[0].eq != e) wrong++; tell((u32)'P' << 24 | (u32)rk[0] << 20 | (u32)ph << 16 | (u32)(top[0].eq != e) << 15 | inbag); break; }
    default: wrong = 9999; for (;;) ; } }
