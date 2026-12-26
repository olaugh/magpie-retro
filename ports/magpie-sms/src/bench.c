/* Games of the engine with itself on the machine. Every turn a record in the mailbox at $C000, which tools/run.cpp's m empties: game, turn, blanks, bag, tiles on the rack, the play,
   and frame and line at four points: before the rack is set up, before the search, after it, after the play is laid; cstarts, cpre and one more point inside the search */
#include "game.h"
#include <string.h>
extern u16 cstarts, cpre; extern u8 blanks; extern u8 *markat; void mark(void); u8 *phase;
typedef struct { u8 flag, len, game, turn, blanks, bag, n; Play p; u8 at[12]; u16 starts, pre; u8 ph[3]; } Box; volatile Box __at(0xC000) box;
u8 ownat; volatile u8 endrev; s16 endgame(Play *p, u8 n) FAR { p; n; return 0; } u8 wk_at(u32 i) { i; return 0; }
u8 nerf; u16 nseed; void nerf_start(void) {} void nerf_finish(void) {} s16 nerf_place(const Play *q) { q; return 0; }
void inphase(void) { u8 *o = markat; markat = phase; mark(); markat = o; }
void main(void) { u8 g, i, n; for (g = FIRSTG; g < FIRSTG + GAMES; g++) { game_new((u16)g + 1, 0); while (!G.over) { static Play p; cstarts = cpre = 0; phase = (u8 *)box.ph; markat = (u8 *)box.at; 
      mark(); game_ready(); wanted = 1; n = 0; for (i = 0; i < 27; i++) n += rk[i]; box.blanks = rk[0];
#ifdef FEW
      if (rk[0]) blanks = FEW;
#endif
      box.ph[0] = box.ph[1] = box.ph[2] = 0; mark(); generate(); mark(); p = top[0]; box.game = g; box.turn = G.n; box.bag = G.nbag; box.n = n; game_commit(&p); mark(); box.p = p; box.starts = cstarts; box.pre = cpre; box.len = sizeof(Box) - 2; box.flag = 1; while (box.flag) ; } } box.flag = 2; for (;;) ; }
