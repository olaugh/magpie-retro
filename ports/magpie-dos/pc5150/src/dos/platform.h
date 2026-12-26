/* the 5150's side of engine86.c: leaves of 1 to 4 tiles in a segment of their own, half points in a byte */
#include <i86.h>
typedef u32 addr; extern signed char __far *lvt; extern u16 preseg, prelim, lseg;
#define LEAF(i) ((s16)lvt[(u16)(i)] << 2)
