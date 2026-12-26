/* the demo: the game as it is, with the stand-in engine, and four games to go on with: SELECT on the title goes from one to the next */
#include "../nes.h"
#include "platform.h"
void rom_copy(u8 rombank, const void *from, u8 rambank, void *to, u16 n);
extern const u8 bank_scenes; u8 scene = 255;
static void load(u8 n) { scene = n; rom_copy(bank_scenes + n, (void *)0xC000, 0, &G, sizeof(Game)); if (n == 3) { rom_copy(bank_scenes + 4, (void *)0xC000, RB_BEST, (void *)0x6000, MAXTURNS * sizeof(Best)); rom_copy(bank_scenes + 5, (void *)0xC000, RB_KEPT, (void *)0x6000, MAXTURNS / 2 * sizeof(Kept)); } }
addr lex_kid(addr a, u16 w) { if (w & 0x8000u) return (u32)(u8)w << 16 | lex_rd(a + 2); return 0; }
s16 lex_leaf(u32 i) { u16 x = (u16)i; x ^= x << 3; x += x >> 5; return ((s16)(x & 255) - 128) / 16; }
/* called by v_pad at every frame */
void demo_pad(u8 k) { static u8 was; u8 n = k & ~was; was = k; if (side != P_TITLE) return; if (n & K_C) { load(scene >= 3 ? 0 : scene + 1); { static const char *const w[4] = {"POSITION 1: YOUR TURN 16", "POSITION 2: YOUR TURN 23", "POSITION 3: YOUR TURN 5", "THE WHOLE GAME, REVIEWED"}; v_msg(w[scene], 0); } } }
int main(void) { light = nolabels = 0; keep_start(); if (!v_saved()) load(0); v_theme(); app(); return 0; }
