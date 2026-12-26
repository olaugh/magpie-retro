/* The game for a computer with keyboard and mouse: what desk.c (the game), side.c (the panel, the move box, the hints) and store.c (files) want of each other.
   Nothing here is the Atari's: a machine supplies mach.h, a layout table and draw.h's calls. The rules are DESKTOP.md's */
#ifndef DESK_H
#define DESK_H
#define GY u16
#define GROWS const u8
#include "app.h"
#include "sim.h"
#include "big.h"
#include "mach.h"
#include "draw.h"
/* keys as the game sees them: a character, one of mach.h's K68_, or */
#define K_ENTER 13
#define K_ESC 27
#define K_BS 8
#define K_TAB 9
#define CTRL(c) (0x400 | (c))   /* c a letter */
#define C_LEFT 0x481
#define C_RIGHT 0x482
#define C_HOME 0x483
#define C_END 0x484
#define K_OPTIONS 0x486
#define M_PRESS 0x501           /* the mouse, where nothing on the panel answers: mx, my */
#define M_LIFT 0x502
#define M_MOVE 0x503
#define ITEM 0x600              /* + n: a line of the list on the panel was clicked */
#define LETTER 0x680            /* + n: a letter of the alphabet shown */
extern s16 mx, my; extern u8 shifted;   /* with the last key */
/* more pages of the panel (app.h has P_TITLE to P_MOVES) */
#define P_KEYS 6
#define P_LETTERS 7
#define P_LOAD 8
extern const char *item[14]; extern u8 page;    /* the help's page */
#define PAGES 3
/* what can be clicked: the panel's places, and the hints' */
void zone(u8 hints, u16 x, u16 y, u16 w, u16 h, u16 code); void zones_off(u8 hints);
/* the move box */
extern char box[30]; extern u8 boxn, boxed, caret; void v_box(void);
extern u8 thinking, histsel, smallblanks, screenmode; extern u16 loaded, toload;
void v_gap(u8 i, u8 on);         /* the caret between two tiles of the rack */
extern u8 arrow, np, ingame; u8 aim(void); u8 is_simming(void); extern volatile u8 asking; void desk(u8 l);
void v_item(u8 i);              /* one line of the menu again */
/* MAGPIE against itself. The game says itself whether it is one, in a byte that was always 0. In such a game `you` is the side to move, in the review the side that is judged (common/review.c
   goes by it), else 0; the panel's first line is always player 0 */
#define WATCHED G.j[0].spare
extern u8 watch, pace, level2, hold, whom;      /* settings: such a game is wanted; how long a play stands; MAGPIE 2's level (level is MAGPIE 1's then). hold: it is paused. whom: the summary's side */
#define PACE_NORMAL 0
#define PACE_FAST 1
#define PACE_STEP 2
#define PACE_SLOW 3
void s_name(u8 p); u8 mover(u8 n);
/* the review's simulations: so many samples for each play, then the hint says MORE */
extern u8 simeach, passed; extern u16 simto;     /* a setting, 0 to 4; the summary: every turn has had its share; how many samples the turn gets, 0 without end */
u8 ours(u8 i), simper(void); u16 simwant(u8 i), simhas(u8 i);
extern u8 ord[NBEST]; void order(void);         /* the list's plays, by their numbers from 1, as they stand in it */
void v_sims(void);              /* the review's page again, only what has changed */
void v_bar(void);               /* the summary's bar */
/* store.c */
u16 kept_n(u8 i);               /* samples put aside for turn i, at so many plies as now */
#define NLEX 2
extern u8 lex; extern const char *const lexname[NLEX];
u8 lex_load(u8 l);              /* 1 done, 0 its files are not there or do not fit (then the one before may be gone too: words_ok says whether there are any; lexbad, why) */
extern u8 words_ok, lexbad;
#define LEX_BAD 1              /* not there, or not whole */
#define LEX_ROOM 2             /* no memory for it */
u8 lex_there(u8 l); u8 rated_ready(void); u8 rated_load(void);   /* the rated players' table: 0 no file, 2 no room */
u8 save_read(void); u8 save_write(void); void save_auto(void);   /* the game, the review and the settings */
u8 set_write(u8 first);         /* the settings alone */
extern u8 havegame, exact;      /* a game to go on with; the whole table of leaves */
extern u8 gamelex, savedn;      /* the lexicon of that game; how many turns of it are on a disk, 255 none */
/* main.c */
u8 scr_open(u8 mode);
#endif
