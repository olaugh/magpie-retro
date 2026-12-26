/* The game around the engine: everything but the drawing and the pad, which each console does itself (the v_ functions). */
#ifndef APP_H
#define APP_H
#include "game.h"
#define K_U 1
#define K_D 2
#define K_L 4
#define K_R 8
#define K_B 16                  /* back */
#define K_C 32                  /* the third button: C, X, SELECT */
#define K_A 64                  /* do it */
#define K_S 128                 /* start: the menu */
/* what a square shows */
#define Q_EMPTY 0
#define Q_TILE 1
#define Q_LAST 2                /* the last play, or the play looked at */
#define Q_PEND 3                /* laid but not yet played */
extern u8 kind; u8 look(u8 i) FAR;  /* returns the tile, sets kind */
extern u8 cur, down, focus;     /* the cursor, whether it runs down, what it is on */
#define F_NONE 0
#define F_BOARD 1
#define F_RACK 2
#define F_SWAP 3                /* choosing tiles to exchange */
#define F_BAG 4                 /* the bag's line in the panel, right of the board */
extern u8 slot[7], slotused[7], sel;            /* the rack shown: 255 no tile */
/* the side panel */
#define P_TITLE 0
#define P_HIST 1
#define P_MENU 2
#define P_UNSEEN 3
#define P_SUM 4
#define P_MOVES 5
extern u8 side, phase; extern const char *mitem[10]; extern u8 mn, msel; extern const char *mtitle;
extern u8 plies;     /* the simulation: best plays after the one looked at, 1 to 4 */
extern u8 nolabels, light, nopoints, vowels, clk;    /* options: premium squares without their letters, light colors, tiles without their points, the rack's vowels first */
enum { you = 0 }; extern u8 level, first;    /* the person is player 0 */
/* MAGPIE against itself: player 0 is MAGPIE 1, of level lev1, player 1 MAGPIE 2, of level level, as against a person. watch: the choice in the title; WATCHED: of the game
   there is, kept in a byte of it that was always 0; pace: 0 slow, normal, fast, 3 step by step; halt: it waits; whom: the side the summary is about */
extern u8 watch, lev1, pace, halt, whom; void s_name(u8 p);
#define WATCHED G.j[0].spare
#define KEPTS 46        /* simulations put aside: one turn in two, or, watched, every turn, but for those after this many */
extern u8 at, best; extern Play shownplay; extern const Play *hl;   /* review: the turn, the line of the list, the play on the board */
#define NBEST 5
typedef struct { u8 n; Play p[NBEST]; } Best; 
extern Best *best_of(u8 turn) FAR;          /* the console finds the room: one for each turn */
/* a turn's simulation, put aside: the console finds the room, for KEPTS */
typedef struct { u32 win[NBEST + 1]; s32 eq[NBEST + 1]; u32 util[NBEST + 1]; u16 cnt[NBEST + 1], n; u8 plies, spare; } Kept; void v_kept(Kept *k, u8 at, u8 save) FAR;
void judge_clear(void) FAR; void judge_static(u8 i) FAR; void judge_load(u8 i) FAR; void judge_save(void) FAR; u8 judge_next(void) FAR; void judge_run(u8 i) FAR; void letters_back(void) FAR; void tally(void) FAR; extern volatile u16 goal;       /* review.c */
void best_keep(u8 turn) FAR;                /* that one has been filled in */
u8 v_saved(void) FAR; void v_keep(void) FAR;    /* a console with battery RAM: is there a game to go on with; it has changed */
extern u8 done, todo;                   /* turns analyzed so far, and in all */
typedef struct { u8 count[5], turns, nworst, worst[5]; s16 lost, w; } Summary; extern Summary sum;
#define LINEN 40        /* the longest: a square, a play of 15 letters with every bracket it can have, its score; MAGPIE WINS and what follows. The NES has no byte to spare */
extern char line[LINEN]; extern u8 ln;     /* text being put together */
/* on the Game Boy in the bank that is always there: the app's bank is full. They must only read what the caller's bank holds */
#ifdef CONSOLE_GB
#define FIXED NONBANKED
#else
#define FIXED
#endif
void s_start(void) FIXED; void s_str(const char *s) FIXED; void s_ch(char c) FIXED; void s_num(s16 v, u8 w) FIXED; void s_eq(s16 e, u8 w) FIXED; void s_to(u8 col) FIXED; void s_play(const Play *p, u8 max); void s_word(const Play *p, u8 max);
extern const char *const gradename[5]; extern const char *const gradesign[5];
/* the characters [ \\ ] ^ _ ` are drawn as 10 to 15, a little wider than a letter: the extra pixels, unless a space follows */
#define EXTRA(s) ((u8)(*(s) - '[') < 6 && (s)[1] != ' ' ? 6 - ADV : 0)
/* words.c: letters set close */
u8 w_fit(const char *t, u8 lv, u8 room) FAR; void w_draw(u16 x, u8 y, const char *t, u8 n, u8 lv, u8 c) FAR; u8 w_name(u16 x, u8 y, char *t, u8 beside, u8 full, u8 c) FAR;
extern u16 tick; extern u8 hidden;
u8 unseen(u8 *c);               /* what the person has not seen, by letter: the bag and the other rack */
/* the console */
u8 v_pad(void) FAR;                 /* waits for the next frame, returns the buttons held */
void v_all(void) FAR;               /* everything */
void v_sq(u8 i) FAR; void v_board(void) FAR; void v_rack(void) FAR; void v_side(void) FAR;
extern u8 hintstale, msgend, inopt; void v_hint(void) FAR;   /* what the buttons do, under the message. msgend: on the Game Boy, is the message long; else where it ends */
void v_msg(const char *s, u8 color);    /* 0 plain, 1 good, 2 bad, 3 quiet */
u8 v_held(void) FAR;                /* the buttons down at any moment since v_busy(1): without waiting */
void v_busy(u8 on) FAR;             /* the engine is thinking: keep something moving from the interrupt */
void v_theme(void) FAR;             /* the colors, by light */
u16 v_ticks(void) FAR;              /* frames, always counting */
extern u8 hz;                        /* of them a second */
void v_clocks(void) FAR;             /* the clocks, if there are any on the screen */
void think_tick(void) FAR;           /* called by the engine between pieces of its search */
void v_work(void) FAR;              /* called between pieces of a long job */
void app(void) FAR;
#endif
