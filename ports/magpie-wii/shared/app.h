/* The game on a PC: what its parts know of each other. It stands in for the consoles' app.h (same guard), so that common/review.c and sim.c compile unchanged. See ../SHARED.md */
#ifndef APP_H
#define APP_H
#include "game.h"
/* what a square shows */
#define Q_EMPTY 0
#define Q_TILE 1
#define Q_LAST 2                /* the last play, or the play looked at */
#define Q_PEND 3                /* laid but not yet played */
#ifdef SIMSHOW
#define Q_SIM 4                 /* of a play that the simulation has just made */
#define SIMSQ 0x40              /* in view[]: a tile of such a play, or none any more: a square to look at */
#define O_NOSHOW 0x80           /* bit 7 of Opt's byte 12, sharp: these plays are not shown */
#define SHARP (opt.sharp & 1)
extern u16 simlook;             /* not 0: a line of the list was chosen while a turn is simulated, then: its play stands on the board for 5 seconds, until the next sample begins */
#define SIM_SHOWN (simming && side == P_MOVES && !simlook && !(opt.sharp & O_NOSHOW))
#else
#define SHARP opt.sharp
#endif
/* the panel */
#define P_TITLE 0
#define P_HIST 1
#define P_MENU 2
#define P_UNSEEN 3
#define P_SUM 4
#define P_MOVES 5
#define P_KEYS 6
#define P_LETTERS 7             /* a blank's letter is asked for */
#define P_PAUSE 8
extern u8 side, phase;          /* phase of P_SUM: 0 the game is over, 1 it is being analyzed, 2 the summary */
/* what is kept in the settings file */
typedef struct { u8 nolabels, light, nopoints, vowels, clk, level, first, plies, mode, lex;
  u8 lower;                     /* bitmap tiles: a blank's letter in lower case */
  u8 upper, sharp, raised, mark, line, plain;           /* 256 colors: dxtiles' looks; all 0 is MAGPIEdx's */
#ifdef HEATMAP
  u8 noheat, heatply, heatseven;                        /* the heat map: off; which turn after the play, 0 the reply; only plays of seven tiles. 0 in files from before it */
  u8 styled;                    /* byte 20. Plays by weight and color, without brackets, in the modes that can (vid.l->placed) */
  u8 watch, level2;             /* bytes 21, 22. watch: bit 0 MAGPIE VS MAGPIE, bits 1 and 2 the pace; level2: MAGPIE 2's, level is MAGPIE 1's then */
  u8 simtime;      /* byte 23, how long a turn is simulated: 0 a minute, or 10 samples for each play on a slow machine; the others: simnames in ui.c */
#ifdef N64UI
  u8 flat, steady;              /* bytes 24, 25: tiles and rack drawn flat, not as models; neighbouring lines mixed, against flicker */
  u8 still, think;              /* the camera does not move; what MAGPIE is thinking of is shown */
  u8 held;                      /* how the remote is held: 0 as it says itself, 1 pointing, 2 sideways. (mode: the television, 0 as the console's menu says, 1 16:9, 2 4:3) */
#endif
  } Opt;
#else
  u8 spare[3];                  /* bytes 17 to 19: the heat map's */
  u8 styled;                    /* byte 20. Plays by weight and color, without brackets, in the modes that can (vid.l->placed) */
  u8 watch, level2;             /* bytes 21, 22. watch: bit 0 MAGPIE VS MAGPIE, bits 1 and 2 the pace; level2: MAGPIE 2's, level is MAGPIE 1's then */
  u8 simtime;      /* byte 23, how long a turn is simulated: 0 a minute, or 10 samples for each play on a slow machine; the others: simnames in ui.c */ } Opt;
#endif
extern Opt opt; extern u8 thinking;     /* thinking: MAGPIE is at work on its play, and the buttons do what can be done meanwhile */
#define NLEVEL 7
#define PACE (opt.watch >> 1)    /* 0 normal, 1 fast, 2 step by step, 3 slow */
extern u8 watching, hold;       /* this game is MAGPIE against itself: you is the side to move, in the review the side looked at; hold: it is paused */
#define ONE (watching ? 0 : you)        /* the player in the panel's first line */
const char *who_is(u8 p);       /* YOU, MAGPIE, MAGPIE 1, MAGPIE 2 */
extern u8 plies, you;           /* review.c reads these: opt.plies, and which player is the person */
#ifndef MAXPLIES
#define MAXPLIES 4
#endif
#ifndef SIMMAX
#define SIMMAX 9999
#endif
#ifndef NBEST
#define NBEST 5                 /* plays kept for each turn of the review */
#endif
typedef struct { u8 n; Play p[NBEST]; } Best;
extern Best *best_of(u8 turn) FAR;          /* the target finds the room: one for each turn */
typedef struct { u32 win[NBEST + 1]; s32 eq[NBEST + 1]; u32 util[NBEST + 1]; u16 cnt[NBEST + 1], n; u8 plies, spare; } Kept; void v_kept(Kept *k, u8 at, u8 save) FAR;
void judge_clear(void) FAR; void judge_static(u8 i) FAR; void judge_load(u8 i) FAR; void judge_save(void) FAR; void judge_other(void) FAR; u8 judge_next(void) FAR; void judge_run(u8 i) FAR; void tally(void) FAR; extern volatile u16 goal;       /* review.c */
void best_keep(u8 turn) FAR;
typedef struct { u8 count[5], turns, nworst, worst[5]; s16 lost, w; } Summary; extern Summary sum;
void think_tick(void) FAR;      /* called by the engine between pieces of its search */
extern u16 simto; u16 simnext(u16 n, u8 a); u16 simwant(u8 i);
extern u16 simticks; extern u8 simdone; extern u16 had[(MAXTURNS + 1) / 2]; extern u8 hadplies, passed; u16 simroom(void); u16 simgone(void); extern u16 simat;      /* ui.c: 60ths each of the person's turns has been simulated since more was last asked for (0xFFFF: nothing more to learn), at how many plies, all of them done; 60ths a turn gets, 0 any; since this one began */
u16 v_ticks(void) FAR;          /* 60ths of a second, always counting */
extern u8 hz;
/* ---- text being put together (text.c) ---- */
extern char line[40]; extern u8 ln, hidden;     /* hidden: an exchange as its number of tiles */
void s_start(void); void s_str(const char *s); void s_ch(char c); void s_num(s16 v, u8 w); void s_count(u16 a); void s_eq(s16 e, u8 w); void s_to(u8 col); void s_play(const Play *p);
/* ---- the state that show() draws ---- */
extern u8 view[240];            /* the tiles on the board as shown: not the engine's, which moves in a simulation */
extern u8 whole[240];           /* the same, of the game as far as it has come: the letters of its words */
void see(void);                 /* takes them from the engine */
extern const Play *hl;          /* the play marked on the board, or 0 */
extern u8 np, psq[7], ptile[7], pslot[7];       /* the tiles laid: square, tile, place in the rack */
extern u8 cur, tarrow;          /* the typing arrow: its square; 0 none, 1 across, 2 down */
extern u8 slot[7], used[7], rmark;              /* the rack: tiles (255 none), laid on the board, marked for exchange (bits) */
extern u8 held;                 /* the rack tile picked by a click, 255 none */
typedef struct { u8 on, slot, sq, tile, target, caret; s16 x, y; } Drag; extern Drag drag;      /* slot or sq: where from, the other 255; target: a square, 255 none; caret: a place in the rack 0 to 7, 255 none; x, y: the tile's corner */
extern char box[28]; extern u8 bn;              /* the move box */
extern const char *msg; extern u8 msgc; void say(const char *s, u8 color);
extern const char *mtitle, *mitem[14]; extern u8 mn, msel;              /* a menu */
extern u8 ord[NBEST]; void order(void);                                    /* the list's plays as they stand in it, by their numbers from 1: by winning chances once there is a simulation */
extern u8 at, best, simming, viewn, done, todo, top_row, keypage;             /* the review: turn, line of the list; viewn: an earlier turn looked at during the game, 255 none */
extern Play pv; extern u8 pvr;  /* the play laid, if check_play took it (pvr == OK) */
extern const char *lexname, *notice;            /* notice: a line for the title, or 0 */
u8 unseen(u8 *c);
u8 whose(u8 n);
#ifdef HEATMAP                  /* ---- the heat map of the play marked: heat.h, show.c ---- */
extern u8 heat_look;            /* a review is on: show it if there is one */
extern u8 heat_state;           /* what show() found: 0 nothing to show, 1 a map, 2 a simulated play without one: there is no memory for it, or its samples are from another day */
extern u8 heat_ply, heat_plies; extern u16 heat_n, heat_hot;     /* the turn shown, from 0, and how many there are; the play's samples that got so far; the share of them that put a tile on the hottest square, in tenths of a percent */
extern const char heat_title[]; /* its menu: the panel puts the scale under it */
void heat_scale(u16 x, u16 y, u16 w, u16 h);    /* the colors from the coolest to the hottest */
#endif
/* ---- drawing (show.c, panel.c) ---- */
void show(void);                /* brings the screen up to date with all of the above; cheap if nothing has changed */
void show_all(void);            /* the next show() draws everything: after a change of mode or look */
void panel(void);               /* panel.c's part of it */
void panel_all(void);
extern u8 screen_wide;          /* the panel has 24 letters a line, not 19 */
void clock_show(void);
u8 hit_square(s16 x, s16 y);    /* what is at a place: a square, a place in the rack; 255 none */
u8 hit_slot(s16 x, s16 y);
u8 rack_gap(s16 center, u8 from);       /* where in the rack a tile dragged by its middle would go: the place it goes before, 255 where it was */
/* what a click on the panel does */
#define REG_KEY 1               /* as if val were pressed, with mods */
#define REG_ITEM 2              /* line val of a menu or a list */
typedef struct { s16 x, y, w, h; u8 kind, val, mods; } Region; extern Region regs[48]; extern u8 nregs; void reg(s16 x, s16 y, s16 w, s16 h, u8 kind, u8 val, u8 mods);
extern u16 cut;                 /* texts that did not fit, for the tests: must stay 0 */
/* ---- files (files.c) ---- */
void files_dir(const char *argv0); extern char dir[72];
extern u8 slow_disk;            /* the target sets it: the program is on a floppy, so settings and game are written at the end, or with Ctrl+S */
u8 opt_load(void); void opt_save(void); u8 game_load(void); u8 game_save(void); u8 sims_load(void); u8 sims_save(void);         /* 1 if done */
void args_read(int c, char **v); extern u8 arg_mode, arg_banked, arg_nomap, arg_nomouse, arg_help;
extern const char *const modeword[8]; extern const char *const arg_text;
/* ---- the program ---- */
extern u8 leave;                /* 1 a new game is wanted, 2 the program is left, 3 this game ends here and is reviewed */
void app(void);
u8 mode_try(u8 mode);         /* sets it and tells the mouse; 0 if the card refuses */
u8 load_words(u8 lex);          /* the target: reads a lexicon's files; 0 if they are not there. Sets lexname and notice */
extern const char *const lexlist[]; extern const u8 nlex; u8 lex_there(u8 i);
/* for a slow machine: LAZY (show() only after an event), LIMITS (searches ended by the clock's interrupt), FEWBEST (best_of() keeps the person's turns and one other), FONTLOAD (fonts are read for the mode) */
void show_float(void);          /* the pointer or the dragged tile only */
void sim_bar(void);             /* the bar of a simulation alone, after a panel() */
void panel_msg(void);           /* the message's line only, and the bar over it */
extern u16 read_at, read_of;    /* the words being read: how much of how much; read_of 0: no bar */
extern u8 redraw;
void limit_on(u16 ticks); u8 limit_off(void); extern volatile u8 cutplay;
void best_claim(u8 turn); u8 fonts_for(u8 mode);
void working(void);             /* the target: called while a long job is done */
#endif
