/* What outlives a search, packed into the video RAM that the picture and the search leave free (map.inc: from the picture's end to VSTASH; and the map's places that no screen shows). Not during a search: it has the VDC's pointers */
#ifndef STORE_H
#define STORE_H
#include "game.h"
#include "sim.h"
/* the turns played: 13 words each in the unseen part of a map of 64 x 32: 24 places beside each of 28 rows, then its last 4 rows: 928 words, 60 turns need 780 */
#define ST_TURNW 13
/* the simulations: 1024 words of the board put aside lie above them (VSTASH = $7300 - 4 * PRES - 1024) */
#ifndef ST_SIMS
#define ST_SIMS 0x4F00
#endif
#ifndef ST_ARMS
#define ST_ARMS 6       /* the five best and the play made, as common/review.c has them */
#endif
#define ST_SIMW (3 + 14 * ST_ARMS)
void st_turn_put(u8 i, const Turn *t, const Judge *j), st_turn_get(u8 i, Turn *t, Judge *j);
void st_sim_put(u8 slot), st_sim_clear(u8 slot);     /* sim and arm[], as they stand between two samples */
u8 st_sim_get(u8 slot); /* after sim_start for the same turn: 1 if plays and sums were there, and it goes on from the next sample */
u16 v_peek(u16 at); void v_word(u16 at, u16 v);
#endif
