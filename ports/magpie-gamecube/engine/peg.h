/* The pre-endgame: one or a few tiles in the bag. Every play is tried against every way the tiles could lie, and the endgame after it solved deeper and deeper; the play that wins most often is taken, among equals the one that gains most.
   The method is native MAGPIE's (src/impl/peg.c, GPL-3, jvc56/MAGPIE): greedy playouts first, then ever fewer plays ever deeper, with windows that ask only who wins. The code is this port's own */
#ifndef PEG_H
#define PEG_H
#include "engine.h"
#define PEGMAX 2                /* tiles in the bag, at most */
#define PEGC 300
typedef struct { Play p; s16 key; u16 win;      /* of 2 * peg.cases: twice the wins, a draw counts one */
  s32 gain;                     /* points at the end, over all cases */ u8 depth, open; } PegCand;      /* open: cases not yet proven */
typedef struct { u16 n, cases; u8 stage, proven, scen; } Peg;
extern Peg peg; extern PegCand pegc[PEGC];      /* best first */
/* rk to move, lead points ahead. In eg_memory()'s room; eg_stop says when time is up. 1: top[0] is the play; 0: not a position for it */
u8 peg_run(s16 lead);
extern void (*peg_news)(void);  /* after each stage and each case: pegc[] is in order */
extern u32 (*peg_clock)(void); extern u32 peg_time;    /* milliseconds, and how many there are: the first stage takes no more than a third. 0: any */
#endif
