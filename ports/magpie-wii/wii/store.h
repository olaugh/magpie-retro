/* The game's file on the SD card in the console's front: sd.c */
#ifndef STORE_H
#define STORE_H
#include "engine.h"
#define CARD_NONE 1             /* no card */
#define CARD_BAD 2              /* it does not answer as it should, or what it holds makes no sense */
#define CARD_NOFILE 3           /* a good card, but nothing of this game on it */
#define CARD_FULL 4             /* and no room for it */
#define CARD_BLANK 5            /* not formatted as FAT16 or FAT32: left alone */
#define CARD_LOCKED 6           /* its little switch says that nothing may be written */
#define SECTOR 8192
#define SECTORS 5               /* the file: one that is spare, then two pairs */
extern u8 store_state; extern u16 store_card;   /* 0 ready, or why not; store_card: another number whenever the card is looked over anew */
u8 store_open(u8 make);         /* finds the file; make: writes one if there is none. 1 if it is there */
u8 store_read(void *to, u8 sector, u16 n), store_write(const void *from, u8 sector);            /* a piece of the file, 1 to 4: its first n bytes; all of it, and read back */
const char *store_text(void);   /* what is wrong, for the title, or 0 */
#endif
