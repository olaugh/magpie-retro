/* MAGPIE's engine for a 68000 with 1 MB and more: what a port includes. The rest of the calls are common/'s own (engine.h, game.h, sim.h, review.c, app.h).

   The port supplies
     - three files (engine/Makefile builds them; the same as before):
         LEX.d68   the words. NWL23 373,724 bytes, CSW24 531,350
         LEX.lv4   the leaves, 62,948 bytes; or, with 400 KB to spare, LEX.lvs, 402,750 bytes, exact
         LEX.wk    for the rated players only: NWL23 131,072 bytes, CSW24 262,144. Without it keep nerf at 0
       Memory for each at an even address
     - work space: M68_ROOM bytes at least, and what is left over up to M68_ROOM_MAX, which makes turns with blanks faster
     - u16 v_ticks(void)         a counter of frames; sim.c reads it
     - void think_tick(void)     called some hundred times a second while the engine thinks: poll the keys, set simcut to stop it. app.c has one
     - memcpy and memset
     - m68k-elf-gcc's helpers (libgcc) for 32 bit multiplying and dividing
   The engine leaves the machine alone: no traps, no interrupts masked, no supervisor mode, no address below 1 KB. It is not reentrant. Its stack: DESIGN.md
   Compile common/'s files with -DDICT_NWL23 or -DDICT_CSW24: that picks the rated players' numbers, and is the only thing in the code that depends on it */
#ifndef MAGPIE68_H
#define MAGPIE68_H
#include "engine.h"
#include "game.h"
#include "sim.h"
#define M68_ROOM 64800UL
#define M68_ROOM_MIN 20000UL            /* the search still works with this little, more slowly with blanks; m68_plan goes so low only where the words would not fit otherwise */
#define M68_ROOM_MAX 432000UL           /* 21600 entries: a rack with two blanks seldom has more */
#define M68_ROOM_WHOLE 120000UL         /* the whole leaves are taken if this much is left for the work space */
#define M68_FAST(n) (4 * (u32)(n) + 128)        /* memory for the words of a file that begins with the long n, at 4 bytes an arc, in one block or two; the first of at least n + 2 bytes */
#define M68_SMALL(n) (4 + 3 * (u32)(n) + ((n) & 1))     /* and at 3: the file's length. In two blocks: M68_SPLIT and 2 * n, whichever way round */
#define M68_SPLIT(n) (4 + (u32)(n) + ((n) & 1))
typedef struct {
  const void *words;      /* LEX.d68, whole, for m68_open alone. m68_load sets it */
  const void *children;   /* 0; or where its second part was put, if the file is in two blocks: the 2 * arcs bytes from m68_split() on. m68_load sets it */
  const void *leaves;     /* LEX.lv4 or LEX.lvs */
  u32 leavesize;          /* its length, which tells the two apart */
  const void *know;       /* LEX.wk, or 0 */
  void *room;             /* the work space */
  u32 roomsize;           /* its size; 0: M68_ROOM */
  void *mem[2]; u32 memsize[2];   /* for m68_load: memory for the words, one block or two (the second 0), the one of n + 2 bytes or more first */
  u8 only24;              /* 1: the port knows that this 68020 or later has 24 address lines (68EC020). 0: on those the form of 3 bytes is used. A 68000 or 68010 needs nothing here */
  u8 form;                /* 3 or 4: how the words are in memory. m68_load sets it. Must be 0 or 3 when m68_open is given a file */
} Tables68;
/* reads the words with the port's rd, which gets the next bytes of LEX.d68 (even numbers, to even addresses) and returns how many; the port has read the first 4, the long n, itself. 4 bytes an arc if
   mem has M68_FAST(n) and the processor allows it, or else 3. room must be there; what was in it is lost. 0 if the file is not what it should be or mem is too small. Then m68_open */
u8 m68_load(Tables68 *t, u32 n, s32 (*rd)(void *to, u32 bytes));
u8 m68_open(const Tables68 *t);         /* once all are there, and again after any of them has changed. 0 if a file is not what it should be */
u32 m68_split(const void *head);        /* from the first 4 bytes of LEX.d68: where in the file the children start. The first part takes a third of it */
/* what to do with free memory of a and b bytes, two blocks or one (b 0), before anything of the engine's is taken from it. whole: LEX.lvs can be had. know: the bytes of LEX.wk to be kept free for, 0 if it cannot be
   had; the port adds what more it wants to see free beside it. keep: bytes to leave alone. only24: as in Tables68. form 0: too little memory. Otherwise everything fits where it says, and it says where:
   each ..b is 0 for block a, 1 for block b; the second part of the words goes to the block that the first is not in. Of two layouts as good, the one with more in a: let a be the faster memory */
typedef struct { u8 form, know; u32 leaves, room, mem[2]; u8 wordsb, leavesb, knowb, roomb; } Plan68;     /* mem: for Tables68.memsize; know: 1 if the table has its place, in one piece; leaves, room: bytes */
void m68_plan(Plan68 *p, u32 n, u32 a, u32 b, u8 whole, u32 know, u32 keep, u8 only24);
u8 m68_020(void);                       /* 1: a 68020 or later */
#endif
