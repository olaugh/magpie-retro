/* The files of the program: words, leaves, the rated players' words, the word map. See data.c */
#ifndef DATA_H
#define DATA_H
#include "engine.h"
extern const char *data_dir;            /* where they are: the program's own directory */
extern char map_note[64];               /* why the word map is not there, or "" */
u8 data_load(const char *lexicon, u8 want_map, void (*progress)(u32 done, u32 all));       /* 1 if there are words; wmp_on tells of the map */
u32 free_ram(void);                     /* bytes of real memory, not of the DOS extender's paging file */
u8 data_there(const char *lexicon, const char *ext);
void now_init(void); u32 now_us(void), now_ms(void);  /* microseconds, for measuring and for the clocks: turns over after 71 minutes */
#endif
