/* The words, leaves and rated players: reading them in, and where they lie (main.c) */
#ifndef TABLES_H
#define TABLES_H
u8 tables(u8 l);                /* reads lexicon l, giving up the other. 0 if it does not fit or is not there */
u8 words_in(u8 l);              /* tables(), and if memory is short once more without the Workbench's screen, and then in 4 colors on the normal screen */
u8 knows(void);                 /* the rated players' table is there */
u8 want_know(void);             /* gets it, or says why not */
u8 room_for(u8 la, u8 pl);      /* would the words fit beside that screen, if they were read again? */
void tables_out(void);          /* gives up what tables() took */
u8 ask_disk(u8 second);         /* asks for the disk MAGPIE2, or for MAGPIE again. 0: the person gives up */
u8 need_home(void);             /* the program's own disk, asked for if another one is in the drive */
 void run(void), selftest(void); u8 play_room(void); void sets_first(void);
#endif
