/* The engine all three consoles share. C89, no 64-bit, no division, no recursion on data the 8-bit compilers cannot hold in registers. */
#ifndef ENGINE_H
#define ENGINE_H
#ifdef CONSOLE_GB
#include <gb/gb.h>
#define FAR BANKED
#define FASTGEN "fastgb.h"
#define GAME_AT __at(0xA000)     /* in the cartridge's battery RAM */
#define CRS_AT __at(0xB000)
#endif
#ifdef CONSOLE_SNES
#define FASTGEN "fastsn.h"
#endif
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16;
#ifdef HOST
typedef unsigned int u32; typedef int s32;
#else
typedef unsigned long u32; typedef long s32;
#endif
#ifndef CRS_AT
#define CRS_AT
#define GAME_AT
#endif
#ifndef FAR
#define FAR                     /* the Game Boy calls these across ROM banks */
#endif
#define ACROSS 0
#define DOWN 1
#define EXCHANGE 2
#define PASS 3
#define BLANK 0x80              /* a blank played as a letter: 0x80 | letter */
#define NOCROSS 255
#define ALL_LETTERS 0x07FFFFFEUL
/* Squares are line<<4 | place. The 16th place of every line and the 16th line stay empty: walls. For ACROSS the line is the row,
   for DOWN the column, so the same code reads both ways; SWAP turns one into the other. */
#define SWAP(i) ((u8)((u8)((i) << 4) | (u8)((i) >> 4)))
typedef struct { s16 eq; s16 score; u8 sq; u8 dir; u8 len; u8 n; u8 t[16]; } Play;
/* eq: eighths of a point; score: points; sq: row<<4|col; len: length of the main word, n: tiles laid. t: the word, 0 where a tile was
   already there. EXCHANGE: t holds the n tiles */
extern u8 let[2][256];          /* the tiles, in both views */
extern u8 csc[2][256];          /* points of the word crossing a square, NOCROSS if none */
extern u32 CRS_AT crs[2][256];         /* letters that make a word across, bit = letter */
extern u8 bon[256];             /* 0, 1 DL, 2 TL, 3 DW, 4 TW: the same both ways */
extern const u8 points[27];
extern u8 onboard;              /* tiles on the board */
extern u8 rk[27], nrack;        /* the rack to move with */
extern u8 orack[27];            /* the other rack: read only when the bag is empty */
extern u8 inbag;
#ifndef MAXTOP         /* plays an endgame can look at in the review */
#ifdef CONSOLE_GB
#define MAXTOP 16
#else
#define MAXTOP 32
#endif
#endif
extern volatile u8 simcut, cutkeys;     /* buttons that stop a search short, and that one has */
extern Play top[MAXTOP]; extern u8 ntop, wanted;     /* the best plays found, best first; how many to look for */
extern u8 nerf; extern u16 nseed;       /* a player of 2200, 1800, 1400, 1000 (1 to 4) instead of the best play (0), and the seed of its luck */
void nerf_start(void) FAR; s16 nerf_place(const Play *q) FAR; void nerf_finish(void) FAR;
extern u32 plays_seen, steps;
extern u8 blanks;               /* 0: a blank may be any letter. Else, for want of time, only this many letters are tried, those the leaves like best with the rack */
void board_clear(void) FAR;
void board_play(const Play *p) FAR;         /* lays a play and brings the cross sets up to date */
void rack_set(const u8 *r) FAR;             /* copies 27 counts and values every leave */
void generate(void) FAR;                    /* fills top[] from the board, rk, orack and inbag */
s16 peg_value(u8 n) FAR;                    /* what laying n tiles is worth for the bag it leaves, near its end */
s16 leave_after(const Play *p) FAR;         /* eighths: what the tiles left are worth, or the endgame's adjustment */
#define OK 0
#define E_LINE 1        /* not in one line */
#define E_GAP 2         /* a gap */
#define E_TOUCH 3       /* touches nothing, or misses the centre */
#define E_WORD 4        /* not a word: badword holds it */
u8 check_play(const u8 *sq, const u8 *tile, u8 n, Play *p) FAR;   /* the tiles laid, as a scored play with its equity */
extern u8 badword[16];
u8 word_ok(const u8 *w, u8 n) FAR;
#endif
