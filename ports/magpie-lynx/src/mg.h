/* MAGPIE for the Atari Lynx: what all parts know of each other. The game's state and everything else that must outlive a search is in the resident part (res.c);
   the search's C (prep: eng.c, think.c), the sweep (sweep.s) and the screens (ui: app.c, view.c) come from the card when they are wanted. The Mac's tests compile the same C */
#ifndef MG_H
#define MG_H
#include "mem.h"
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16;
#ifdef HOST
typedef unsigned int u32; typedef int s32;
#define SCR
#define TAB
#define HID
#define LO
#define ABS(t, a) (*(t *)(ram_ + (a)))
extern u8 ram_[65536];
extern u8 *card; extern u32 cardat; void cart_block(u8 b); void cart_skip(u16 n); static inline u8 rc_(void) { return card[cardat++]; }
#define RC rc_()
#else
typedef unsigned long u32; typedef long s32;
#define TAB __attribute__((section(".rodata.tab")))     /* a table that is not to go to zero page, where nothing sets it */
#define SCR __attribute__((section(".scratch")))
#define LO __attribute__((noinline, section(".lo")))
#define HID __attribute__((section(".hid")))
#define ABS(t, a) (*(t *)(a))
#define RC (*(volatile u8 *)0xFCB2)
void cart_block(u8 b), cart_skip(u16 n);
#endif
#define ACROSS 0
#define DOWN 1
#define EXCHANGE 2
#define PASS 3
#define BLANK 0x80              /* a blank played as a letter: 0x80 | letter */
typedef struct { s16 eq, score; u8 sq, dir, len, n; u8 t[16]; } Play;   /* as in the other consoles' common/: eq eighths of a point; sq row << 4 | col; len of the main word, n tiles laid; t the word, 0 where a tile
   was already there. EXCHANGE: t holds the n tiles */
/* ---- the resident part ---- */
#define NLINES 30               /* 0-14 the rows, 15-29 the columns */
extern u8 let[256];             /* the board: a wall of zeros in the 16th column and row */
extern u8 crs[4][480];          /* by line << 4 | place: the letters that make a word across, a byte each of the set. Only where a tile stands beside the square, across the line */
extern u8 onboard, rk[27], orack[27], inbag;   /* rk: the rack to move with; orack: the other, read only with an empty bag */
extern const u8 points[27], dist[27], bon[256];
#define NTOP 8
extern Play top[NTOP]; extern u8 ntop, want;
extern u8 nerf; extern u16 nseed;       /* a rated player, 1 to 4 (0 the best play), and the seed of its luck */
extern u8 blim;                 /* a blank is tried as so many of the likeliest letters and the rack's; 0 all */
extern u16 limit, began;        /* frames a job may take, 0 any, from began on */
#ifdef HOST
extern volatile u8 stopf, taps, held; extern volatile u16 ticks;
#else
#define stopf (*(volatile u8 *)ZP_STOP)
#define ticks (*(volatile u16 *)ZP_TICKS)
#define taps (*(volatile u8 *)ZP_TAPS)
#define held (*(volatile u8 *)ZP_HELD)
#endif
#define ST_TIME 1               /* stopf: the time is up */
#define ST_KEY 2                /* a button */
extern u8 cutkeys;              /* the buttons that stop a job */
typedef struct { u16 eq; u8 ln, f, end, used, l[7], pad[3]; } Hit;      /* what the sweep finds: eq + 0x8000; the line, first and last place, the tiles used by their place in the rack, the letters laid. ln 255: an exchange */
extern Hit hits[NTOP]; extern u8 nh;
u16 now(void);
/* ---- game ---- */
#define MAXTURNS 60
typedef struct { u8 sq, dl; u16 m; u8 t[7]; s16 score, eq; u8 bag, rank; s16 lost, w, p; u16 nh; } Turn;   /* dl: dir << 6 | len; m: which places of the word are laid; t: the tiles laid, then the rest of the rack, 255 none. eq: of the play as it was chosen
   rank: 0 not rated, else the play's place among the best, NOTTOP; lost: eighths given up by equity; w, p: what the judgement says, 10ths of a percent and eighths; nh: samples << 3 | how */
#define NOTTOP 99
#define J_MIX 1
#define J_SOLVED 2
#define J_DECIDED 4
typedef struct { u8 bag[100], nbag, rack[2][27]; s16 score[2]; u8 turn, zeros, over, n; s16 last[2]; s16 left[2]; u8 frac[2], timed, watched; } Game;
extern Game G; extern u16 seed; extern Turn tl[MAXTURNS];
u8 mc(void);
/* ---- simulation ---- */
#define NBEST 5
#define ARMS 6
typedef struct { u32 win[ARMS], util[ARMS]; s32 eq[ARMS]; u16 cnt[ARMS], n; s16 lead; u8 turn, arms, plies, judged; } Sim;     /* win: 250ths; eq: eighths; util: what plays are compared by, 0 to 750; all summed over cnt samples. judged: the arm that is the play made */
extern Sim sim; extern Play arm[NTOP + 1];
typedef struct { u8 sq, dl; u16 m; u8 t[7]; s16 score, eq; u8 win[3], util[3], esum[3]; u8 cnt[2]; } Arm;       /* a play packed, and its sums */
typedef struct { u8 turn, arms, plies, judged; Arm a[ARMS]; } Slot;    /* turn 255: free */
#ifndef SLOTS
#define SLOTS 20
#endif
extern Slot slots[SLOTS];
extern u8 bdat, crsok;          /* the board stands before turn bdat; its crs[] too, or only the letters */
extern u8 showing;              /* the plays of a simulation are drawn (vsq) */
/* colours: the ground, the free squares, DL TL DW TW, a tile, one of the last play, one laid but not played, the ink, a blank's, text, quiet text, good, a line of a list that is lit, and what a simulation tries */
enum { C_BG, C_SQ, C_DL, C_TL, C_DW, C_TW, C_TILE, C_LAST, C_PEND, C_INK, C_BLANK, C_TEXT, C_DIM, C_GOOD, C_LIT, C_SIM };
#define BX 8                    /* the small board: squares of 6, so that each begins with a byte */
#define BY 7
extern const u8 font5[91][7]; extern u8 bupper;        /* blanks in upper case */
void vsq(u8 sq, u8 t, u8 c);    /* a tile on the small board; in the resident part, for the simulation draws while the screens are away */
/* ---- packing: the same for turns and arms ---- */
void pack(const Play *p, u8 *sq), unpack(const u8 *sq, Play *p);       /* sq: the first of the six fields sq, dl, m, t, score, eq */
u16 rnd(u16 n); void draw_up(u8 p);
/* ---- jobs of the search's C, asked for by job(): their operands and answers ---- */
enum { F_PLAY,                  /* pv is played, by whoever's turn it is: 0, or 1 if a word is none (badword) */
  F_THINK,                      /* MAGPIE's turn, by think_: the play is made and stands in pv; 1 if a button stopped it, and nothing is made */
  F_JUDGE,                      /* turn arg is rated: sim and arm[] set up, 1; 0 if stopped */
  F_STEP,                       /* one sample of sim; 0 if stopped or there is nothing to learn */
  F_VALUE,                      /* pv.eq */
  F_TEST };
u8 job(u8 f);
extern Play pv;                 /* F_COMMIT: the play; F_CHECK: the play to look at */
extern u8 arg, badword[16];
typedef struct { u8 how, tries, done, cut, blim, nerf; u16 seed, limit; } Think; extern Think think_;       /* how: 0 a search, 1 the end, 2 one in the bag; tries, done: searches or plays it may and did; what a test needs to make the same again */
extern s16 lostby; extern u8 ownat;
void run_sweep(void);
#endif
