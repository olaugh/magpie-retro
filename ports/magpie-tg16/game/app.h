/* The game's state, and who does what: app.c the title, the turns, the review; judge.c the grades; view.c the picture; text.c words */
#ifndef APP_H
#define APP_H
#include "game.h"
#include "tg_engine.h"
/* the pad, as start.s reads it */
#define K_A 1                   /* I: do it */
#define K_B 2                   /* II: back */
#define K_C 4                   /* SELECT: turns the arrow, mixes, more */
#define K_S 8                   /* RUN: menu, play */
#define K_U 16
#define K_R 32
#define K_D 64
#define K_L 128
u8 pad_taps(void);              /* what has gone down since the last call */
extern volatile u8 taps;
#define held (*(volatile u8 *)0x2097)
/* what a square shows */
#define Q_PLAIN 0
#define Q_LAST 1                /* the last play, or the play looked at */
#define Q_PEND 2                /* laid but not yet played */
#define Q_SIM 3                 /* a simulation tries it */
extern u8 cur, down, focus;     /* the cursor, whether it runs down, what it is on */
#define F_NONE 0
#define F_BOARD 1
#define F_RACK 2
#define F_SWAP 3                /* choosing tiles to exchange */
extern u8 slot[7], used[7], sel;        /* the rack shown: 255 no tile */
extern u8 np, psq[7], ptile[7];         /* the tiles laid */
extern const Play *hl;                  /* the play that is lit; its tiles need not be on the board */
/* the side panel */
#define P_TITLE 0
#define P_HIST 1
#define P_MENU 2
#define P_UNSEEN 3
#define P_SUM 4
#define P_MOVES 5
extern u8 side, phase, mn, msel; extern const char *mitem[10], *mtitle;    /* phase: 0 the game, 1 the review is being made, 2 it is there */
typedef struct { u8 light, nolabels, nopoints, vowels, lower, styled, noshow, plies; } Opts; extern Opts opt;     /* the options; lower: blanks in small letters; noshow: the plays of a simulation are not shown */
#ifdef MINE                     /* the owner's version: a red frame around a blank */
#define OUTLINE 1
#else
#define OUTLINE 0
#endif
enum { you = 0 }; extern u8 level, lev1, first, clk, watch, pace, halt;   /* choices of the title; pace: 0 slow, normal, fast, 3 step by step; halt: it waits */
extern u8 whom;                 /* whose the summary is */
extern u8 at, best;             /* review: the turn; the play looked at: 255 the one made, else its number in arm[] */
extern u8 busy;                 /* the interrupt lets the message glow */
extern u16 goal;                /* samples at which a simulation stops */
extern u8 simming, summing;     /* a simulation runs; the turn of the summary it is for + 1, 0 none */
extern u8 more;                 /* summary: every turn has had its samples */
extern u8 rounds;               /* and how many times ten a play they are */
typedef struct { u8 count[5], nworst, worst[5]; s16 lost, w; } Summary; extern Summary sum;
extern u8 done, todo;
extern volatile u8 asking;      /* the letter shown while a blank's is asked for */
/* judge.c */
#define NBEST 5                 /* and the play made: six in arm[] */
void judge_clear(void);
u8 judge_make(u8 i);            /* the best plays of turn i and its grade; 0 if a button stopped it */
u8 judge_load(u8 i);            /* turn i on the board, its plays and their simulation in arm[] and sim; 0: there are none */
void judge_look(void);          /* the grade of the turn in jc from the sums as they stand */
void judge_save(void);          /* the simulation has gone further */
u8 judge_next(void);            /* the turn to simulate next for the summary, 255 none */
u16 judge_goal(u8 arms);        /* so many samples has a turn with so many plays then */
void tally(void);
u8 grade(void);                 /* of the turn in jc */
#define G_BEST 0
#define G_GOOD 1
#define G_INACC 2
#define G_MISTAKE 3
#define G_BLUNDER 4
u8 ours(u8 i);                  /* the turns that are judged */
extern u8 ord[6]; void order(void);     /* the plays, best first */
s16 eq10(u8 a), win10(u8 a);    /* what the table shows of a play: tenths */
/* text.c */
#define LINEN 44
extern char line[LINEN]; extern u8 ln;
void s_start(void), s_ch(char c), s_str(const char *s), s_num(s16 v), s_tenth(s16 v, u8 sign);
extern char word[34]; void s_word(const Play *p, u8 hide);       /* the word with its brackets; an exchange's tiles, or how many if hide */
extern char coor[5]; void s_coord(const Play *p);
u8 unseen(u8 *c);
/* view.c */
void v_init(u8 study), v_theme(void), v_board(void), v_fresh(void), v_rack(void), v_side(void), v_hint(void), v_clocks(void);
#define MS_PLAIN 0
#define MS_GOOD 1
#define MS_BAD 2
#define MS_QUIET 3
void v_msg(const char *s, u8 color), v_play_msg(const Play *p);
void simshow_off(void);
extern volatile u8 ckon, ckfr, ckd[4], ckdirty; extern u16 ckcol[3];
extern u8 cuts;                 /* texts that did not fit: there must be none (the robot looks) */
void app(void);
#endif
