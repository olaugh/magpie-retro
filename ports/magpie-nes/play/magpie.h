/* MAGPIE's turn on the NES, in place of common/app.c's: every search has a time limit, which shrinks with the clock, and the interrupt shows the clock running down.
   A search that the limit ends plays the best it has found. An eighth of what is left for one search: the clock then only ever nears its end */
#include "nes_engine.h"
u8 clocked(void);               /* view: are the clocks shown */
extern volatile u8 ckon, ckfr; extern volatile s16 cks;         /* hw.s, ck_tick */
u8 wascut; u16 lastlim;         /* the last turn: searches the limit ended; the limit. The robot reads them */
#define LONGEST 1800            /* half a minute, where there is no clock */
static u16 turn_limit(void) { s16 l = G.left[G.turn]; if (!running || l >= 240) return LONGEST; if (l < 4) return 30; return (u16)(l << 3) - (l >> 1); }
static void magpie(void) { static Play p; s16 l = running ? G.left[G.turn] : 999; u8 was; v_msg("MAGPIE IS THINKING", 3); v_busy(1); before = v_ticks();     /* the drawing is not on its account, as it is not on the person's */
  nseed = rnd(256); nseed |= rnd(256) << 8; nerf = level; wanted = 1; blanks = blanktry = blank_letters(); endlim = bagtry = bagdone = 0; was = e_short;
  e_limit = lastlim = turn_limit(); if (running && clocked()) { cks = l; ckfr = hz - G.frac[G.turn]; ckon = 1; }
  if (!nerf && !inbag && l >= 20) { endtry = 16; endticks = l > 360 ? 3600 : l * 10; if (running) e_limit = lastlim >> 1; endgame(0, ENDPLAY); endlim = endused; endticks = 0; }
  else if (!nerf && inbag == 1 && l >= PEGTIME) { bagtry = BAGPLAYS; bagdone = onebag(bagtry, G.turn, G.score[G.turn] - G.score[1 - G.turn], (u16)(l < 3 * BAGTIME ? l / 3 : BAGTIME) * 60, 0); }
  else generate();
  ckon = 0; e_limit = 0; wascut = e_short - was; nerf = 0; blanks = 0; v_busy(0); p = top[0]; clock_run(); running = 0; game_commit(&p); }

