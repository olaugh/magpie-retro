/* Times the engine on the console over fixed games: every turn's setting up and search, and, with a blank, the shorter searches too.
   tools/timing.sh builds and reads it. Results are words from tm_out on: blanks, bag, setting up, all letters, 8, 4, 1 */
#include "game.h"
#ifndef GAMES
#define GAMES 6
#endif
#define TMAX 170
#ifdef CONSOLE_GB
#include <gb/cgb.h>
#define NOW sys_time
void timing(void) BANKED;
u8 v_pad(void) BANKED { return 0; }
void board_stash(u8 s) BANKED { s; }
u16 __at(0xBC00) tm_out[TMAX * 3];
#elif defined(CONSOLE_SNES)
void letters_init(void); u8 v_pad(void) { return 0; }
#define NOW (*(volatile u16 *)0x1E24)
volatile u16 tm_out[TMAX * 3];
#else
volatile u32 frames; volatile u8 pad, taps; u8 v_pad(void) { return 0; } void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = c; return d; }
#define NOW ((u16)frames)
volatile u16 tm_out[TMAX * 3];
#endif
#ifdef CHECK
extern volatile u16 ck_searches, ck_wrong, ck_first[]; extern volatile u32 ck_plays;
#endif
#ifdef CHECKL
/* racks drawn from what is unseen, of 1 to 7 tiles: rack_set tests the assembly's leaves against the C's */
#ifndef RACKS
#define RACKS 8
#endif
static void racks(void) { static const u8 d[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; static u8 un[27], bag[100], r[27]; static u16 sd = 12345; u8 i, j, k, n, t, u; u8 ob = inbag;
  for (t = 0; t < 27; t++) un[t] = d[t]; for (i = 0; i < 240; i++) if ((t = let[0][i]) != 0) un[t & BLANK ? 0 : t]--; u = 0; for (t = 0; t < 27; t++) for (i = 0; i < un[t]; i++) bag[u++] = t;
  if (u < 15) return; for (k = 0; k < RACKS; k++) { for (t = 0; t < 27; t++) r[t] = 0; n = k % 4 == 3 ? 1 + k % 7 : 7; for (i = 0; i < n; i++) { sd ^= sd << 7; sd ^= sd >> 9; sd ^= sd << 8; j = i + sd % (u - i); t = bag[j]; bag[j] = bag[i]; bag[i] = t; r[t]++; } inbag = u - 14; rack_set(r); } inbag = ob; }
#endif
#ifdef CONSOLE_GB
u16 v_ticks(void) BANKED { return NOW; }
#else
u16 v_ticks(void) { return NOW; }
#endif
volatile u8 tm_done; volatile u16 tm_n; volatile u32 tm_sum;
static void one(u8 k, u8 b) { u16 f; blanks = b; f = NOW; generate(); f = NOW - f; blanks = 0; tm_out[tm_n++] = (u16)k << 12 | f; }
#ifdef CONSOLE_GB
void timing(void) BANKED
#else
static void timing(void)
#endif
{ u8 g; u16 f; for (g = 0; g < GAMES; g++) { game_new(g + 1, 0); while (!G.over) { if (tm_n > TMAX * 3 - 6) break; f = NOW; 
#ifdef CHECKL
      racks();
#endif
      f = NOW; game_ready(); wanted = 1; f = NOW - f; tm_out[tm_n++] = f;
      if (rk[0]) { one(4, 1); one(3, 4); one(2, 8); } one(rk[0] ? 5 : 1, 0); tm_sum = tm_sum * 31 + (u16)top[0].eq; game_commit(&top[0]); } } tm_done = 1; }
#ifndef CONSOLE_GB
int main(void) {
#ifdef CONSOLE_SNES
  letters_init();
#else
  __asm__ volatile("move.w #0x8164, 0xC00004\n\tmove.w #0x8004, 0xC00004\n\tmove.w #0x2000, %sr");
#endif
  timing(); for (;;) ; }
#endif
