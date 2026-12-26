/* what common/'s engine.c, nerf.c and app.c want to know of the machine. The words are in the bank at $200000 at 4 bytes an arc, ready for the search; the whole leaves are in the fixed ROM */
typedef u32 addr;
extern s16 *leaves; extern u8 *wknow, leaf5;
#define WK_AT(i) wknow[i]
#define LIKEN 4
#ifdef HOST
#include "../engine/src/platform.h"
#else
#define LEAF(i) leaves[i]
extern void leaves68(u32 pool);
#define LEAVES(p) leaves68(p)
#endif
