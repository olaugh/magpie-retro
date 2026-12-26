/* A game: the bag, the racks, the scores. Its turns are packed into the video RAM (src/store.c); one at a time is in RAM, turn_of's. After common/game.h, whose Turn and Judge these are */
#ifndef GAME_H
#define GAME_H
#include "engine.h"
#define MAXTURNS 60
typedef struct { Play p; u8 rack[7]; u8 bag; u8 rank; s16 lost; } Turn;  /* rack: before the play, 255 where empty; bag: tiles in it then */
/* rank: 0 not analyzed, else the play's place among the best, NOTTOP if not among them; lost: eighths of a point given up */
#define NOTTOP 99
/* what a turn gave up as judge.c sees it: w 10ths of a percent of winning chances, p eighths of a point, n samples of the simulation in it */
typedef struct { s16 w, p; u16 n; u8 how, spare; } Judge;
#define J_MIX 1         /* static equity and simulation */
#define J_SOLVED 2      /* the endgame search, or there was only one play */
#define J_DECIDED 4     /* and the game all but won or lost: the points count */
typedef struct { u8 bag[100], nbag; u8 rack[2][27]; s16 score[2]; u8 turn, zeros, over, n; s16 last[2]; s16 left[2]; u8 frac[2], timed, watched; } Game;  /* timed: minutes each, 0 none; left: seconds, below 0 when over; watched: MAGPIE against itself */
extern Game G; extern u16 seed;
extern Turn tc; extern Judge jc;
Turn *turn_of(u8 i);            /* turn i in tc and jc, until the next is asked for */
void turn_keep(void);           /* what is in tc and jc has changed */
void turn_none(void);           /* tc is nobody's */
u16 rnd(u16 n);                 /* 0..n-1 */
void game_new(u16 s, u8 first);
void game_commit(const Play *p);        /* plays it for whoever's turn it is */
void game_ready(void);                  /* sets the engine up for the player to move */
extern s16 shown[2];                    /* the scores before the turn that game_goto went to */
void game_goto(u8 n);                   /* the board, rack and engine as they were before turn n */
u8 whose(u8 n);
u8 same_play(const Play *a, const Play *b);
u8 unpack_rack(const Turn *t, u8 *r);
void letters_back(void);                /* the finished game's letters on the board: only those, for the lists read them */
#endif
