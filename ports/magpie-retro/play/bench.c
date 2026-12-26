/* the engine plays itself: frames for every turn, and the plays, for the host to compare */
#include "../../common/game.h"
volatile u32 frames; volatile u8 pad; u16 took[4][MAXTURNS]; Game old[1]; volatile u8 done; u32 lost;
int main(void) { u8 g; __asm__ volatile("move.w #0x8164, 0xC00004\n\tmove.w #0x8004, 0xC00004\n\tmove.w #0x2000, %sr");
  for (g = 0; g < 4; g++) { game_new(g + 1, 0); while (!G.over) { u32 f = frames; game_ready(); wanted = 1; generate(); took[g][G.n] = frames - f; game_commit(&top[0]); } lost += G.score[0] * 1000L + G.score[1]; done = g + 1; }
  for (;;) ; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = c; return d; }
