/* The buttons, as the game's program (shared/ui.c) and its panel know them. in_psx.c makes them into the events that the PC's keys are */
#ifndef PAD_H
#define PAD_H
#define KEY_SLOT 160                    /* and the six after it: the rack's tile of that place, laid or taken back; in an exchange, marked */
#define KEY_LAY 170                     /* the tile that is held, laid at the arrow; or the first one is held */
#define KEY_UNSEEN 171
#define KEY_CLEAR 172                   /* all tiles back */
#define KEY_PREV 173                    /* the turn before, after */
#define KEY_NEXT 174
/* signs in the panel's texts, drawn by panel.c: the buttons as they look on the pad */
#define S_X "\x11"
#define S_O "\x12"
#define S_SQ "\x13"
#define S_TRI "\x14"
#define S_L1 "\x15"
#define S_R1 "\x16"
#define S_L2 "\x17"
#define S_R2 "\x18"
#define S_START "\x19"
#define S_SEL "\x1A"
#define S_UP "\x1B"
#define S_DN "\x1C"
#define S_LT "\x1D"
#define S_RT "\x1E"
#define S_FIRST 0x11
#define S_LAST 0x1E
typedef struct { unsigned char w, c; unsigned plate[13], sign[13]; } Sign; extern const Sign signs[S_LAST - S_FIRST + 1];       /* 13 high; c: the sign's color in video_psx.c's palette, SIGNP the plate's */
#define SIGNP 2
#define RAWC 0x80                       /* a color for g_glyph that is the palette's own number, in the panel too */
extern unsigned char chord;             /* 1: R1 or R2 is held. Seven buttons stand for the rack's seven tiles, from left to right as they lie on the pad: left, up, down, right, square, cross, circle */
extern unsigned char letterpick;        /* a blank's letter, the one that is marked: 0 A to 25 Z */
#endif
