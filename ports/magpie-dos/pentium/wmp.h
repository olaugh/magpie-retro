/* MAGPIE's word map, the full-size file NWL23.wmp or CSW24.wmp as native MAGPIE makes it (its src/ent/wmp.h describes it), read by a 32-bit machine.
   For each word length three tables: words by their letters; for letters and one blank, what the blank can be; for letters and two blanks, what the first
   can be. An entry is 32 bytes: 16 of what is found, 16 of the letters, 4 bits for how many of each. The file is kept as it is, but every table of entries starts on a line of the cache.
   Ours beside it: a small filter for each length, by a sum of random numbers for the letters, which says of most sets of letters that they make nothing. It is
   one read where the map is a hash of six multiplications and two or three reads. */
#ifndef WMP_H
#define WMP_H
#include "engine.h"
typedef struct { u32 a, b, c, d; } Bits;                /* 4 bits a letter, the blank lowest */
typedef struct { u32 v[4]; Bits k; } WEnt;
typedef struct { u32 mask; const u32 *st; const WEnt *e; } WTab;        /* mask: buckets - 1 */
typedef struct { WTab t[3]; const u8 *words; u32 *f[2]; u8 fs[2]; } WLen;   /* t: no blank, one, two; f: filters for the first two */
extern WLen wl[16]; extern u8 wmp_on; extern u32 R27[27];
/* read: gives the next n bytes of the file, 0 if it cannot. mem: where the tables go, wmp_need(size) bytes; NULL is returned, or what went wrong */
u32 wmp_need(u32 size);
const char *wmp_load(u8 *mem, u32 room, int (*read)(void *to, u32 n), void (*progress)(u32 done));
extern u32 wmp_used;
void generate_g(void); void generate_w(void);           /* the word graph's search, and the word map's */
extern u8 wmp_force;            /* tests: 1 the graph only, 2 the map if there is one, rated players aside */
extern u32 w_looks, w_hits, w_slots, w_done;            /* counted by the search: entries looked for and found, slots made and looked into */
#endif
