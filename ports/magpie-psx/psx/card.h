/* The game's file on a memory card: card.c */
#ifndef CARD_H
#define CARD_H
#include "engine.h"
#define CARD_NOFILE 3           /* a good card, but nothing of this game on it */
#define CARD_FULL 4             /* and no three blocks free */
#define CARD_BLANK 5            /* not formatted: left alone */
extern u8 store_state; extern u16 store_card;   /* 0 ready, or why not; store_card: another number whenever the card is looked over anew */
u8 store_open(u8 make);         /* finds the file, in slot 1 or else in slot 2; make: writes one if there is none. 1 if it is there */
u8 store_read(void *to, u16 at, u16 n), store_write(const void *from, u16 at, u16 n);           /* at: a multiple of 128 */
const char *store_text(void);   /* what is wrong, for the title, or 0 */
#endif
