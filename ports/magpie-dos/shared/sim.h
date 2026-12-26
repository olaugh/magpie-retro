/* Monte Carlo for looking back: every candidate against the same shuffled tiles, sim.plies best plays after it (0 is taken as 2), and who wins from there */
#ifndef SIM_H
#define SIM_H
#include "engine.h"
#ifndef COUNT             /* a number of searches for an endgame, and a product of samples: wider where the machine has the time for more (-DCOUNT=u16 -DWIDE="unsigned long long") */
#define COUNT u8
#endif
#ifndef WIDE
#define WIDE u32
#endif
#define ENDARMS (ARMS > MAXTOP ? ARMS : MAXTOP)      /* plays an endgame looks at: more than a simulation (host/deep.c and tools/deep.py: what they gain) */
#ifndef ARMS
#define ARMS 9
#endif
extern u16 endticks; extern COUNT endused;
#define ENDBUDGET 24      /* searches for an endgame, at most, where nothing else is said */
extern volatile u8 endtry; extern volatile COUNT endrev;       /* plays an endgame looks at, and the searches the review allows it: app.c sets them */
typedef struct { u32 win[ARMS]; s32 eq[ARMS]; u32 util[ARMS]; u16 cnt[ARMS], n, seed; s16 lead; u8 turn, arms, plies, judged; } Sim;     /* win: 250ths, eq: eighths, util: what plays are compared by (sim.c, squash), all summed over cnt samples; n: samples in all.
   judged: the play to be compared with the best, 255 none (sim_start sets that): it is looked at as often as the best is, however bad */
extern Sim sim; extern Play arm[ENDARMS];
void sim_start(u8 turn, s16 lead) FAR;  /* from the engine's position and rack; lead: points ahead */
void sim_add(const Play *p) FAR;
u8 sim_step(void) FAR;                  /* one sample of one play; 0 if it was interrupted (then it does not count) or there is nothing left to learn */
u8 sim_static(const Play *p, s16 lead) FAR;       /* 250ths: the chance of winning after p, by its equity */
u8 sim_next(void) FAR;                  /* which play sim_step will look at */
u8 sim_best(void) FAR;                  /* the one that looks best so far */
/* The bag is empty: plays the eight best out to the end, greedily, then tries the replies to the best until it stands or budget
   searches are used up. top[] gets them in order, eq now the points still to be won. own (or 0) is judged too: returns what it loses,
   in eighths, and its place in ownat, 255 if not among the best */
s16 endgame(Play *own, COUNT budget) FAR; extern u8 ownat;
/* One tile in the bag: the k best plays, each played out for every tile it may be, the opponent holding the rest; the one that wins most
   often is top[0]. lead: points ahead. It stops after so many frames (ticks) or so many plays (cases), 0 any
   number, and judges by the tiles that every play has had. Returns how many; with none top[0] is the usual play */
u8 onebag(u8 k, u8 turn, s16 lead, u16 ticks, u8 cases) FAR;
/* A target that shows the plays of a simulation on its board as they are made is built with SIMSHOW and has simshow(). It is told of each play once, right after the play was found: n 0 is the
   play looked at, with which a sample begins and those of the last one are over; the others are the replies. It must not wait, nor touch the engine. Without SIMSHOW nothing is there */
#ifdef SIMSHOW
void simshow(u8 n, const Play *q) FAR;
#define SHOWS(n, q) simshow(n, q);
#else
#define SHOWS(n, q)
#endif
void board_stash(u8 save) FAR;          /* keeps the board, or brings it back */
#endif
