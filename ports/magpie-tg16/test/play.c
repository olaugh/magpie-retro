/* the engine's own ROM plays a game against itself, as MAGPIE does in common/app.c. host/rom.c sets the variables t_* and runs t_run(1) for a new game, t_run(2) for a turn, ..
   Alone (main) it plays games 1 .. T_GAMES and puts every turn into the video RAM at word 0x1000: kind, seconds * 6992 (it comes round after 9.37), a sum over the play, frames; 0xFFFF at the end. So any emulator, or a real machine, can be asked */
#include "game.h"
#include "sim.h"
#include "tg_engine.h"
#include "store.h"
u16 t_seed; u8 t_level[2], t_blanks, t_endlim, t_bag, t_plies, t_arms; u16 t_limit, t_endticks, t_bagticks, t_n; s16 t_val; u8 t_done, t_how;
Turn t_turn; Judge t_judge;
u16 t_now(void);
static void ready(void) { game_ready(); nseed = t_seed * 7 + G.n * 257; nerf = t_level[G.turn]; e_limit = t_limit; wanted = 1; blanks = t_blanks; }
void t_run(u8 what) { u8 i; Play p;
  if (what == 1) { endticks = 0; e_short = 0; game_new(t_seed, 0); return; }
  if (what == 2) { ready(); t_how = 0; if (!nerf && !inbag && t_endlim) { t_how = 1; endticks = t_endticks; endgame(0, t_endlim); t_done = endused; } else if (!nerf && inbag == 1 && t_bag) { t_how = 2; t_done = onebag(t_bag, G.turn, G.score[G.turn] - G.score[1 - G.turn], t_bagticks, 0); } else generate(); nerf = 0; blanks = 0; p = top[0]; game_commit(&p); return; }
  if (what == 3) { ready(); wanted = t_arms ? t_arms : 9; generate(); sim.plies = t_plies; sim_start(G.turn, G.score[G.turn] - G.score[1 - G.turn]); for (i = 0; i < ntop; i++) sim_add(&top[i]); return; }  /* a simulation of this turn .. */
  if (what == 4) { sim_step(); return; }        /* .. and one more sample */
  if (what == 5) { board_stash(0); return; }
  if (what == 6) { st_sim_put(t_n); return; }   /* it is broken off, .. */
  if (what == 7) { ready(); wanted = 1; sim.plies = 2; sim_start(G.turn, G.score[G.turn] - G.score[1 - G.turn]); t_done = st_sim_get(t_n); return; }   /* .. and goes on */
  if (what == 8) { st_turn_put(G.n - 1, &G.t[G.n - 1], &G.j[G.n - 1]); return; }
  if (what == 9) { st_turn_get(t_n, &t_turn, &t_judge); return; }
}
/* C cannot name $0000-$0003: the compiler takes them for zero page, which is RAM here */
static u16 vat, vf; static void put(u16 v) { v_word(vat, v); vat++; }
int main(void) { u8 k, i; u16 s, t; vat = 0x1000; t_endlim = 24; t_bag = 4; for (t_seed = 1; t_seed <= T_GAMES; t_seed++) { t_run(1); while (!G.over) { game_ready(); k = !inbag ? 4 : inbag == 1 ? 3 : rk[0]; vf = v_ticks(); s = t_now(); t_run(2); t = t_now() - s; vf = v_ticks() - vf; put(k); put(t); { const Play *p = &G.t[G.n - 1].p; s = p->eq; for (i = 0; i < p->len; i++) s = s * 31 + p->t[i]; s = s * 31 + p->sq; } put(s); put(vf); } }
  /* simulations: 2 plies of the positions of game 1 */
  t_seed = 1; t_plies = 2; t_run(1); while (!G.over && G.nbag) { if (inbag > 1 || !G.n) { t_run(3); for (i = 0; i < 2; i++) { k = 5 + (rk[0] > 0); vf = v_ticks(); s = t_now(); t_run(4); s = t_now() - s; vf = v_ticks() - vf; put(k); put(s); put((u16)sim.n); put(vf); } } board_stash(0); t_run(2); }
  put(0xFFFF); for (;;) ; }
