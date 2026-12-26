/* The buttons, as the game's program (shared/ui.c) and its panel know them. in_wii.c makes them into the events that the PC's keys are, whatever is held: a remote that points, a remote held sideways, a Classic Controller, a GameCube pad */
#ifndef PAD_H
#define PAD_H
#define KEY_SLOT 160                    /* and the six after it: the rack's tile of that place, laid or taken back; in an exchange, marked */
#define KEY_LAY 170                     /* the tile that is held, laid at the arrow; or the first one is held */
#define KEY_UNSEEN 171
#define KEY_CLEAR 172                   /* all tiles back */
#define KEY_PREV 173                    /* the turn before, after */
#define KEY_NEXT 174
#define KEY_HOUSE 175                   /* HOME */
#define KEY_LOST 176                    /* the remote that was used has gone */
#define KEY_GONE 177                    /* the power or the reset button of the console */
/* signs in the panel's texts, drawn by panel.c: the buttons as they look on what is held */
#define S_A "\x11"
#define S_B "\x12"
#define S_X "\x13"
#define S_Y "\x14"
#define S_CU "\x15"
#define S_CD "\x16"
#define S_CL "\x17"
#define S_CR "\x18"
#define S_Z "\x19"
#define S_L "\x1a"
#define S_R "\x1b"
#define S_1 "\x1c"
#define S_2 "\x1d"
#define S_PLUS "\x1e"
#define S_MINUS "\x1f"
#define S_START "\x10"                  /* only in what the hints are made of: + or the word START */
#define S_FIRST 0x11
#define S_LAST 0x1F
#define S_WIDE (vid.mode ? 18 : 17)     /* from a sign to what follows */
#define H_POINT 0                       /* what is held: a remote upright, sideways; a Classic Controller; a GameCube pad */
#define H_SIDE 1
#define H_CLASSIC 2
#define H_GC 3
#define H_KEYS 4
extern unsigned char in_kind, in_points;        /* what was used last; the pointer is on the screen */
unsigned char in_mean(unsigned char sign, unsigned char *mods);        /* what the button does now whose sign, one of the pad's, this is */
void in_tick(void);                     /* once a picture: the pointer goes on, however busy the program is */
void in_roam(void);                     /* the pointer's place looked up again: the panel under it has changed */
extern unsigned char chord;             /* 1: R is held. Seven buttons stand for the rack's seven tiles, from left to right about as they lie on the pad: the C stick to the left, up, down, right, then B, A, X */
extern unsigned char letterpick;        /* a blank's letter, the one that is marked: 0 A to 25 Z */
#endif
