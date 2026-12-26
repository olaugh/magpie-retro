/* the engine's own ROM plays a game against itself, as MAGPIE does in common/app.c. The harness (host/rom.c) sets the variables t_* and runs t_run(1) for a new game, t_run(2) for a turn, .. ; alone (main) it goes on for ever */
#include "game.h"
#include "sim.h"
#include "nes_engine.h"
u16 t_seed; u8 t_level[2], t_blanks, t_endlim, t_bag, t_plies; u16 t_limit, t_endticks, t_bagticks, t_n; s16 t_val; u8 t_done, t_how;
static void ready(void) { game_ready(); nseed = t_seed * 7 + G.n * 257; nerf = t_level[G.turn]; e_limit = t_limit; wanted = 1; blanks = t_blanks; }
u8 t_sq[7], t_tile[7], t_num, t_ret; Play t_play;
void t_run(u8 what) { u8 i; Play p;
  if (what == 1) { endticks = 0; e_short = 0; game_new(t_seed, 0); return; }
  if (what == 2) { ready(); t_how = 0; if (!nerf && !inbag && t_endlim) { t_how = 1; endticks = t_endticks; endgame(0, t_endlim); t_done = endused; } else if (!nerf && inbag == 1 && t_bag) { t_how = 2; t_done = onebag(t_bag, G.turn, G.score[G.turn] - G.score[1 - G.turn], t_bagticks, 0); } else generate(); nerf = 0; blanks = 0; p = top[0]; game_commit(&p); return; }
  if (what == 3) { ready(); wanted = 9; generate(); sim.plies = t_plies; sim_start(G.turn, G.score[G.turn] - G.score[1 - G.turn]); for (i = 0; i < ntop; i++) sim_add(&top[i]); return; }  /* a simulation of this turn .. */
  if (what == 4) { sim_step(); return; }        /* .. and one more sample */
  if (what == 6) { game_ready(); t_ret = check_play(t_sq, t_tile, t_num, &t_play); return; }     /* tiles that the player lays */
  if (what == 5) { board_stash(0); return; }
}
int main(void) { t_seed = 1; for (;;) { t_run(1); while (!G.over) t_run(2); t_seed++; } }
