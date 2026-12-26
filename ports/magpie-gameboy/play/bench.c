#include "../../common/game.h"
#include <gb/gb.h>
#include <gb/cgb.h>
u16 took[100]; u8 nt, done; u32 lost; extern volatile u16 vbls; static u16 mark; u16 track[100];
void bench(void) BANKED { u8 g; u16 f; for (g = 0; g < 4; g++) { game_new(g + 1, 0); while (!G.over) { f = sys_time; game_ready(); wanted = 1; f = sys_time - f; track[nt] = f; f = sys_time - f; generate(); took[nt++] = sys_time - f; game_commit(&top[0]); } lost += G.score[0] * 1000L + G.score[1]; done = g + 1; } }
