/* A game: the bag, two racks, the turns played. Kept small and flat so that it can live in battery RAM. */
#ifndef GAME_H
#define GAME_H
#include "engine.h"
#define MAXTURNS 60
typedef struct { Play p; u8 rack[7]; u8 bag; u8 rank; s16 lost; } Turn;  /* rack: before the play, 255 where empty; bag: tiles in it then */
/* rank: 0 not analyzed, else the play's place among the best, NOTTOP if not among them; lost: eighths of a point given up */
#define NOTTOP 99
/* what a turn gave up as review.c sees it: w 10ths of a percent of winning chances, p eighths of a point, n samples of the simulation in it */
typedef struct { s16 w, p; u16 n; u8 how, spare; } Judge;
#define J_MIX 1         /* static equity and simulation */
#define J_SOLVED 2      /* the endgame search, or there was only one play */
#define J_DECIDED 4     /* and the game all but won or lost: the points count */
typedef struct { u8 bag[100], nbag; u8 rack[2][27]; s16 score[2]; u8 turn, zeros, over, n; s16 last[2]; Turn t[MAXTURNS]; s16 left[2]; u8 frac[2], timed; Judge j[MAXTURNS]; } Game;     /* timed: minutes each, 0 none; left: seconds, below 0 when over */
extern Game GAME_AT G;
extern u16 seed;
u16 rnd(u16 n) FAR;                 /* 0..n-1 */
void game_new(u16 s, u8 first) FAR;
void game_commit(const Play *p) FAR;        /* plays it for whoever's turn it is */
void game_ready(void) FAR;                  /* sets the engine up for the player to move */
extern s16 shown[2];                    /* the scores before the turn that game_goto went to */
void game_goto(u8 n) FAR;                   /* the board, rack and engine as they were before turn n */
void game_analyze(u8 n, u8 want) FAR;       /* goes to turn n, fills top[], grades the play made */
u8 grade(u8 turn) FAR;                /* 0 best .. ; in review.c */
#define G_BEST 0
#define G_GOOD 1        /* within a point or so */
#define G_INACC 2       /* ?! */
#define G_MISTAKE 3     /* ? */
#define G_BLUNDER 4     /* ?? */
u8 same_play(const Play *a, const Play *b) FAR;
u8 unpack_rack(const Turn *t, u8 *r) FAR;
#endif
