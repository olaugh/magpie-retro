/* The opponent: which of its methods a turn gets, and how much of its clock. See DESIGN.md, The opponent */
#ifndef BRAIN_H
#define BRAIN_H
#include "engine.h"
#define B_SIM 1                 /* simulation of the best static plays while there is more than one tile in the bag (with two it does as well as the solver: DESIGN.md) */
#define B_PEG 2                 /* the pre-endgame solver */
#define B_END 4                 /* the endgame solver */
#define B_FULL 7
typedef struct { u8 how, plies, arms;           /* B_ bits; the simulation's plies; plays it looks at */
  s32 left;                                     /* milliseconds on the clock, -1: no clocks */
  s16 lead; } Ask;
/* what it is at, for the screen: read at any time */
typedef struct { u8 what; Play best; u8 sure; u32 n; s16 value; u8 depth; u32 budget, used; } Thought;
#define T_NONE 0
#define T_STATIC 1
#define T_SIM 2                 /* n: iterations; value: tenths of a percent of winning chances */
#define T_PEG 3                 /* value: tenths of a percent of the cases; depth: the stage */
#define T_END 4                 /* value: points at the end; depth: plies; sure: solved */
extern Thought thought; extern u32 brain_free;
void brain_memory(void *tt, u32 ttbytes, void *lists, u32 listbytes);
void brain(const Ask *a);       /* from game_ready(): the play is top[0] */
u32 brain_share(s32 left, u8 bag, u8 what);     /* milliseconds a turn may take: the plan */
extern void (*brain_tick)(void);        /* called many times a second while it thinks: may set brain_halt */
void brain_lost(u32 ms);         /* from brain_tick: so long the person was in a menu, and the clocks stood still */
extern volatile u8 brain_halt;  /* 1: stop as soon as there is a play */
#endif
