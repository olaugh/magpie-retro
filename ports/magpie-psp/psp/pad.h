/* The buttons, as the game's program (shared/ui.c) and its panel know them. in_psp.c makes them into the events that the PC's keys are */
#ifndef PAD_H
#define PAD_H
#define KEY_SLOT 160                    /* and the six after it: the rack's tile of that place, laid or taken back; in an exchange, marked */
#define KEY_LAY 170                     /* the tile that is held, laid at the arrow; or the first one is held */
#define KEY_UNSEEN 171
#define KEY_CLEAR 172                   /* all tiles back */
#define KEY_PREV 173                    /* the turn before, after */
#define KEY_NEXT 174
/* signs in the panel's texts, drawn by panel.c */
#define S_X "\x11"
#define S_O "\x12"
#define S_T "\x13"
#define S_S "\x14"
#define S_OK (opt.spare2[0] ? S_O : S_X)        /* the buttons that say yes and no: changed over in Japan, by the options here */
#define S_NO (opt.spare2[0] ? S_X : S_O)
extern unsigned char chord;             /* R is held: seven buttons stand for the rack's seven tiles */
extern unsigned char letterpick;        /* a blank's letter, the one that is marked: 0 A to 25 Z */
extern void psp_slept(void);
#endif
