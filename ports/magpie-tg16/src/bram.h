/* The 2 KB of backup RAM that a CD unit, a Duo, a TurboBooster Plus, a Backup Booster, a Ten no Koe or some flash cards put at bank $F7, shared by all games as files. See bram.c; what is kept in our file: saves.c */
#ifndef BRAM_H
#define BRAM_H
#include "engine.h"
#define B_NONE 0        /* nothing there */
#define B_RAW 1         /* RAM, but not set up: only ever touched if the person says so */
#define B_OK 2
u8 bram_state(void); u16 bram_free(void);       /* bytes that a new file's contents may have */
u16 bram_open(void);    /* finds our file: how long its contents are, 0 if it is not there */
u8 bram_make(u16 n);    /* a new file, contents 0. 0 if there is no room or already one. Others' files are never moved or changed */
void bram_format(void); /* only when bram_state() is B_RAW and the person has said yes */
void bram_undo(void);   /* takes ours away again if it is the last and holds nothing but 0: the power went while it was made */
void bram_read(u16 off, void *to, u16 n), bram_write(u16 off, const void *from, u16 n);  /* within the contents */
void bram_seal(void);   /* the sum at the file's head, for others that look at it (the system card's file list): ours do not rely on it */
void br_get(u16 at, void *to, u16 n), br_put(u16 at, const void *from, u16 n);  /* bram.s */
#endif
