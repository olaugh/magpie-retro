/* The buttons as the game (shared/ui.c) and its panel know them. in_neo.c makes them into the events that the PC's keys are */
#ifndef PAD_H
#define PAD_H
#define B_UP 1
#define B_DOWN 2
#define B_LEFT 4
#define B_RIGHT 8
#define B_A 0x10
#define B_B 0x20
#define B_C 0x40
#define B_D 0x80
#define B_START 0x100
#define B_SELECT 0x200                  /* a home console only: in a cabinet the system ROM has it */
#define KEY_SLOT 160                    /* and the six after it: the rack's tile of that place; no button here gives it */
#define KEY_LAY 170                     /* the tile that is held, laid at the arrow; or the first one is held */
#define KEY_UNSEEN 171
#define KEY_CLEAR 172                   /* all tiles back */
#define KEY_PREV 173                    /* the turn before, after */
#define KEY_NEXT 174
/* signs in the panel's texts, drawn by neo.c: the buttons as they look on the pad (tools/mkgfx.py, SIGN) */
#define S_A "\x11"
#define S_B "\x12"
#define S_C "\x13"
#define S_D "\x14"
#define S_LR "\x15"
#define S_UD "\x16"
#define S_FIRST 0x11
#define S_LAST 0x16
#define SIGNW 9
extern unsigned char letterpick;        /* a blank's letter, the one that is marked: 0 A to 25 Z */
u16 pad_next(u16 *b);                   /* the next change of the buttons: 1, and how they are since then in b; 0 none */
#endif
