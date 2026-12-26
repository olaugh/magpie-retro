#include "../../common/game.h"
void letters_init(void); volatile u16 took[100]; volatile u8 nt, done; volatile u32 lost;
#define FRAMES (*(volatile u16 *)0x1E24)
int main(void) { u8 g; letters_init(); for (g = 0; g < 4; g++) { game_new(g + 1, 0); while (!G.over) { u16 f = FRAMES; game_ready(); wanted = 1; generate(); took[nt++] = FRAMES - f; game_commit(&top[0]); } lost += G.score[0] * 1000L + G.score[1]; done = g + 1; } for (;;) ; }
