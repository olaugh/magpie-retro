/* The heat map of a simulated play, as MAGPIEdx has it: how often the samples put a new tile on each square at each turn after the play. Counted by sim.c through the four macros
   below, kept by the target (heat_room), drawn by show.c. All of it only with -DHEATMAP; without, sim.c is what it was. See ../SHARED.md */
#ifndef HEAT_H
#define HEAT_H
#ifdef HEATMAP
#include "sim.h"
#ifndef MAXPLIES
#define MAXPLIES 4
#endif
typedef struct { u8 turn, plies, arms, spare; u16 cnt[ARMS], from[ARMS]; u16 turns[ARMS][MAXPLIES]; Play p[ARMS];
#ifdef HEAT8      /* counts of a byte, so that twice as many turns keep their map: when one is full its play's at this turn are all halved, sh times by now */
  u8 sh[ARMS][MAXPLIES]; u8 c[ARMS][MAXPLIES][2][240]; } Heat; extern u8 heat_only;   /* heat_only: heat_room only looks, and gives 0 if there is no map of the turn */
#else
  u16 c[ARMS][MAXPLIES][2][240]; } Heat;
#endif
/* cnt: samples of each play that are counted here; from: those the simulation had before, which nobody counted (its sums were kept and the map was not: then the map begins with the next
   sample). Together they must be the simulation's own count, or it is not that simulation's map; turns: how many of them got as far as this turn (a game may end before);
   p: the plays, for the same reason; c: by play, turn after it (0 the reply), 1 for plays of seven tiles only, square */
Heat *heat_room(u8 turn) FAR;           /* the target: where the map of this turn of the game is kept, 0 if there is no room. What is in it stays until the turn is simulated anew */
void heat_begin(void); void heat_note(const Play *q); void heat_done(u8 a);     /* a sample begins; one play in it; it is whole, and play a's: to be called before sim.cnt[a] and sim.n are counted up */
const Heat *heat_of(u8 a);              /* the map, if play a of the simulation as it stands has one, else 0 */
/* lv[240]: 0 a plain square, 1 to HEATS from the coolest to the hottest. Under 4% of the hottest a square stays plain. Returns how often the hottest was covered */
#define HEATS 11
u16 heat_levels(const Heat *h, u8 a, u8 ply, u8 bingo, u8 *lv);
#define HEAT_BEGIN heat_begin();
#define HEAT_NOTE(q) heat_note(q);
#define HEAT_DONE(a) heat_done(a);
#else
#define HEAT_BEGIN
#define HEAT_NOTE(q)
#define HEAT_DONE(a)
#endif
#endif
