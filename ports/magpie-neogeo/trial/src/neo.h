#include "engine.h"
/* sprites by zones: each draws from its first sprite on and hides what it no longer needs */
typedef struct { u16 first, max, next, used; } Zone;
extern Zone zpanel, zclock, zmsg, zhint, zrack, *zone; extern u16 zover;
Zone *z_begin(Zone *z); void z_end(Zone *was);
u16 n_text(u16 x, u8 y, const char *s, u8 c);            /* 5 pixels a letter; where it ended */
void n_packed(u16 x, u8 y, const char *s, u8 lv, u8 c);  /* lv 1 narrow, 2 thin */
