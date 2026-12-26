/* A picture in memory: one bit a plane and pixel, in words. ST: a word of each plane in turn. Amiga: each plane on its own. */
#ifndef SURF_H
#define SURF_H
#include "types.h"
typedef struct { u16 w, h; u8 planes, inter;    /* inter: 1 where the planes' words take turns */
  u16 line;             /* bytes from a plane's line to its next */
  u16 step;             /* bytes from a plane's word to its next: 2 * planes where they take turns, else 2 */
  u8 *pl[4]; } Surf;    /* each plane's first word */
#endif
