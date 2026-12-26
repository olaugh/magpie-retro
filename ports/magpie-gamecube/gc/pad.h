/* The buttons, as the game's program (shared/ui.c) and its panel know them. in_gc.c makes them into the events that the PC's keys are */
#ifndef PAD_H
#define PAD_H
#define KEY_SLOT 160                    /* and the six after it: the rack's tile of that place, laid or taken back; in an exchange, marked */
#define KEY_LAY 170                     /* the tile that is held, laid at the arrow; or the first one is held */
#define KEY_UNSEEN 171
#define KEY_CLEAR 172                   /* all tiles back */
#define KEY_PREV 173                    /* the turn before, after */
#define KEY_NEXT 174
/* signs in the panel's texts, drawn by panel.c: the buttons as they look on the pad */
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
#define S_FIRST 0x11
#define S_LAST 0x1B
#define S_WIDE 17                       /* from a sign to what follows */
#define S_OK S_A
#define S_NO S_B
extern unsigned char chord;             /* 1: R is held. Seven buttons stand for the rack's seven tiles, from left to right about as they lie on the pad: the C stick to the left, up, down, right, then B, A, X */
extern unsigned char letterpick;        /* a blank's letter, the one that is marked: 0 A to 25 Z */
#endif
