/* The game on a desktop computer: keys, characters and mouse, by MAGPIEdx's rules (DESKTOP.md). play.c is what happens, ui.c what is seen of it. */
#ifndef PLAY_H
#define PLAY_H
#define GY u16
#define GROWS const u8
#include "engine.h"
#define mitem mitem10      /* app.h knows of ten lines; the options here are eleven */
#include "app.h"
#undef mitem
#define MITEMS 12
extern const char *mitem[MITEMS];
#include "sim.h"
#include "am.h"
#include "draw.h"
#include "big.h"
#include "grid.h"
#include "board.h"
/* events besides keys (am.h) */
#define EV_SQ 0x300             /* a square was clicked: evi, 0 to 224 */
#define EV_RACK 0x301           /* a place in the rack */
#define EV_DROP 0x302           /* a tile was dragged from evi to evto: 0 to 224 a square, 225 to 231 a place in the rack, 240 to 247 before that place; 255 nowhere */
#define EV_UNSEEN 0x304         /* the bag's line */
#define EV_ITEM 0x400           /* and more: a line of a menu or a list */
#define EV_LETTER 0x500         /* and more: a letter for the blank */
#define P_KEYS 6                /* more of app.h's side */
#define P_PICK 7
#define P_PAUSE 8
extern u8 arrow, held, boxn, npend, psq[7], ptile[7], pslot[7], pvr, pvok, evi, evto, page, simming, lex, have[2], upper, lace, planes, prog, probad; extern char box[32]; extern Play pv; extern u32 loaded, toload;
extern const char *msg; extern u8 msgcol; extern char msgbuf[64];
extern const char *const lexname[2];
/* MAGPIE against itself. WATCHED: this game is one; 1 + the level of MAGPIE 1, kept in a byte of the game that was always 0 (as the consoles do), so that a saved game says it. Player 0 is MAGPIE 1; level is that of MAGPIE 2 */
#define WATCHED G.j[0].spare
extern u8 watch, lev1, pace, halt, whom;        /* the title's choice and the level that goes with it; 0 normal, fast, step by step, slow; it waits; the side the summary is about */
#define ours(n) (WATCHED || mover(n) == you)    /* the turns that are reviewed */
extern u8 judging;                              /* 1 + the turn that is simulated in the summary */
const char *who_is(u8 p);
u8 mover(u8 n);
u8 sq_of(u8 i), n_of(u8 sq);    /* 0 to 224 and the engine's row << 4 | column */
/* ui.c */
#define U_BOARD 1
#define U_RACK 2
#define U_PANEL 4
#define U_ALL 7
void ui(u8 parts); void ui_full(void); void ui_clocks(void); void ui_msg(void); void say(const char *s, u8 color);
extern u8 sumtop;
extern u8 ord[NBEST]; void order(void);         /* the review's list as it is shown: the best by the simulation first. best and the arms go by a play's number, which stays */
void ui_part(void);             /* the summary's bar: how much of this round of simulations is done */
u8 play_text(char *b, const Play *p, u8 parens);        /* 8D TR(AY)NEs; returns the columns it takes: 10 to 15 are one character, two columns */
void num(char *b, s16 v); void eqs(char *b, s16 e);     /* as text; eighths of a point with one decimal */
#endif
