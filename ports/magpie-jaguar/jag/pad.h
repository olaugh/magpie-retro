/* The buttons as the game (shared/ui.c) and its panel know them. in_jag.c makes them into the events that the PC's keys are */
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
#define S_C "\x13"
#define S_0 "\x14"
#define S_STAR "\x15"
#define S_HASH "\x16"
#define S_8 "\x17"
#define S_9 "\x18"
#define S_FIRST 0x11
#define S_LAST 0x18
#define RAWC 0x80                       /* a color for g_glyph that is the pad's own: 0 the red plate, 1 its letter, 2 a key's plate, 3 its sign */
extern unsigned char chord;             /* the PlayStation's: not used */
extern unsigned char letterpick;        /* a blank's letter, the one that is marked: 0 A to 25 Z */
#endif
