/* Saves on a console whose battery RAM is not its working memory (Genesis, Super NES): keep.c says what is kept, the console's sv() moves it. The Game Boy
   does not need this: its game lives in the battery RAM. How it is laid out: SAVES.md beside each console's code */
#ifndef KEEP_H
#define KEEP_H
#include "app.h"
/* Every record starts with this. sum: of all that follows, its kind and number, the version and the dictionary; written last, and zero while the rest is being written.
   gid: the game it belongs to; seq: later is newer; seed and set (the settings) count in the state only */
typedef struct { u16 sum[2]; u16 gid, seq, seed; u8 set[8]; } KeepHead; extern KeepHead hd;
typedef struct { s16 left[2]; u8 frac[2]; u8 n, spare; } KeepClock;
#define KV 1            /* the version: another one, or a change of a record's length, and old saves are not read. hw.s has it too */
#define K_STATE 0       /* two in turn: the settings and the game */
#define K_CLOCK 1       /* two in turn: the clocks, every second */
#define K_BEST 2        /* a turn's best plays */
#define K_KEPT 3        /* a turn's simulation, two in turn: number 2 * turn / 2 + which. Of a game of MAGPIE against itself every turn has one, the turn its number: cut while it is written, it is done again */
#define SV_TEST 0
#define SV_GET 1
#define SV_PUT 2
__attribute__((noinline)) u8 sv(u8 kind, u8 i, void *ram, u8 what);      /* a record and hd: 1 if it was good. What is not good is not copied to ram */
void sv_wipe(void);
void keep_load(void);   /* at the start, before anything is shown */
__attribute__((noinline)) void keep_clock(void);  /* now and then: writes the clocks if they have changed */
u8 keep_known(u8 turn);
#endif
