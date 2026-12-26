/* The endgame, bag empty, both racks known: negamax with alpha-beta, deeper and deeper, until nothing is left open or the time is up. The methods follow native MAGPIE's src/impl/endgame.c (GPL-3, jvc56/MAGPIE):
   greedy playouts at the leaves, a transposition table with values that hold for good, plays kept from node to node; the code is this port's own, made for one processor with a small cache */
#ifndef EG_H
#define EG_H
#include "engine.h"
typedef struct { s16 value;     /* points still to be won by the side to move, against the other's */
  u8 depth, solved;             /* plies looked at in full; 1: to the very end, nothing better exists */
  u32 nodes, leaves; } EgInfo;
extern EgInfo eg;
/* room for the solver: tt bytes of table (a power of two), lists bytes for the plays of lines */
void eg_memory(void *tt, u32 ttbytes, void *lists, u32 listbytes);
/* a new endgame from the engine's board, rk (to move) and orack. passed: the play before was a pass */
void eg_begin(u8 passed);
/* solves it as far as eg_stop() lets it: 1 with the play in best (a real play or PASS). It can be asked again and goes on where it was. maxdepth: 0 any */
u8 eg_run(Play *best, u8 maxdepth);
/* only whether the value is over a: the search with the window a, a + 1. Returns a value on the right side, or EG_NONE if there was no time */
#define EG_NONE (-32000)
s16 eg_window(s16 a, s16 b, u8 maxdepth);
s16 eg_greedy(void);            /* the value when both take the play with the most points */
void eg_end(void);              /* the engine's board as it was */
extern u8 (*eg_stop)(void);     /* asked every so many nodes: 1 ends the search */
extern void (*eg_news)(const Play *best, s16 value, u8 depth);  /* a new best play at the root; may be 0 */
/* for the pre-endgame: see eg.c */
void eg_racks(const u8 *me, const u8 *other); s16 eg_play(const Play *q, int depth, int a, int b, u8 *exact); void eg_board(void); int eg_plays(Play *to, s16 *key, int n, const u8 *k, const s16 *worth);
/* the work done, for the clock's model of the console (host/fit): arcs read, plays looked at, boards changed, lines generated, playouts */
extern u32 wk_arcs, wk_moves, wk_makes, wk_lines, wk_nodes;
#endif
