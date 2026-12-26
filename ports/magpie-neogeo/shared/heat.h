/* The heat map of a simulated play, as MAGPIEdx has it: how often the samples put a new tile on each square at each turn after the play. The other ports count by play, turn and square, which takes 21 KB for one turn of the game.
   Here the last few hundred samples are kept instead, as what they were: three bytes for each play in them. That is for the turn looked at only, and the counting is done when the map is shown */
#ifndef HEAT_H
#define HEAT_H
#include "sim.h"
#ifndef MAXPLIES
#define MAXPLIES 4
#endif
#define HEATLOG 4096            /* bytes: 585 samples of 2 plies */
void heat_begin(void); void heat_note(const Play *q); void heat_done(u8 a);     /* a sample begins; one play in it; it is whole, and play a's: to be called before sim.cnt[a] and sim.n are counted up */
void heat_drop(void);           /* the room has been used for something else */
u8 heat_of(u8 a);               /* 1 if play a of the simulation as it stands has samples here */
/* lv[240]: 0 a plain square, 1 to HEATS from the coolest to the hottest. Under 4% of the hottest a square stays plain. n: how many samples got as far as this turn. Returns how often the hottest was covered */
#define HEATS 11
u16 heat_levels(u8 a, u8 ply, u8 bingo, u8 *lv, u16 *n);
#ifdef HEATMAP
#define HEAT_BEGIN heat_begin();
#define HEAT_NOTE(q) heat_note(q);
#define HEAT_DONE(a) heat_done(a);
#else                           /* the tests on the desktop */
#define HEAT_BEGIN
#define HEAT_NOTE(q)
#define HEAT_DONE(a)
#endif
#endif
