/* the twin of the NES's engine (../../engine/src, as host/pos.c uses it) and the dictionary's files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
int hurry;
#define FEW 12
#define FIRSTFEW 4
#define HURRY hurry
#include "../build/engine_n.c"
u8 *lexmem, *wkmem; static u8 *lv8; const u8 *nw; u32 nwplane; u8 nwregions; s16 leaf_at(u32 i) { return (s16)((signed char)lv8[i] * 4); }
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); if (z) *z = y; return b; }
/* from magpie-nes/play */
void engine_load(const char *d) { char n[300]; long z; sprintf(n, "../engine/build/%s.nw", d); nw = rdf(n, &z); nwplane = z / 3; nwregions = (nwplane + 65535) >> 16; sprintf(n, "../engine/build/%s.lv8", d); lv8 = rdf(n, 0); sprintf(n, "../../common/build/%s.wk", d); wkmem = rdf(n, 0); sprintf(n, "../../common/build/%s.gen.lex", d); lexmem = rdf(n, 0); }
void think_tick(void) {} u16 v_ticks(void) { return 0; }
