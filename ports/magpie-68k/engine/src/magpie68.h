/* MAGPIE's engine for a 68000 with 1 MB: what a port includes. The rest of the calls are common/'s own (engine.h, game.h, sim.h, review.c, app.h).

   The port supplies
     - three files read into memory, each at an even address (engine/Makefile builds them):
         LEX.d68   the words. NWL23 373,724 bytes, CSW24 531,350
         LEX.lv4   the leaves, 62,948 bytes; or, with 400 KB to spare, LEX.lvs, 402,750 bytes, exact
         LEX.wk    for the rated players only: NWL23 131,072 bytes, CSW24 262,144. Without it keep nerf at 0
     - M68_ROOM bytes of work space, even; fast RAM is best
     - u16 v_ticks(void)         a counter of frames; sim.c reads it
     - void think_tick(void)     called some hundred times a second while the engine thinks: poll the keys, set simcut to stop it. app.c has one
     - memcpy and memset
     - m68k-elf-gcc's helpers (libgcc) for 32 bit multiplying and dividing
   The engine leaves the machine alone: no traps, no interrupts masked, no supervisor mode, no address below 1 KB. It is not reentrant, and goes 820 bytes deep in the stack below main: give it 2 KB with what your interrupts take
   Compile common/'s files with -DDICT_NWL23 or -DDICT_CSW24: that picks the rated players' numbers, and is the only thing in the code that depends on it */
#ifndef MAGPIE68_H
#define MAGPIE68_H
#include "engine.h"
#include "game.h"
#include "sim.h"
#define M68_ROOM 64800UL
typedef struct {
  const void *words;      /* LEX.d68, whole */
  const void *children;   /* 0; or where its second part was put, if the file is in two blocks: the 2 * arcs bytes from m68_split() on */
  const void *leaves;     /* LEX.lv4 or LEX.lvs */
  u32 leavesize;          /* its length, which tells the two apart */
  const void *know;       /* LEX.wk, or 0 */
  void *room;             /* M68_ROOM bytes */
} Tables68;
u8 m68_open(const Tables68 *t);         /* once, and again after another lexicon is read in. 0 if a file is not what it should be */
u32 m68_split(const void *head);        /* from the first 4 bytes of LEX.d68: where in the file the children start. The first part takes a third of it */
#endif
