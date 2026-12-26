/* bestplay LEXICON: for each CGP line the engine's best play as tools/checkgame.py wants it: square, direction, tiles, score */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "data.h"
#include "sim.h"
#include "heat.h"
void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 n) { return 0; } u16 v_ticks(void) { return 0; } void think_tick(void) { } u8 data_stop;
#include "cgp.h"
int main(int c, char **v) { char b[400]; data_dir = getenv("DATA"); if (c < 2 || !data_load(v[1], 0, 0)) return 1; while (fgets(b, sizeof b, stdin)) { int r0, r1, i; const Play *p = &top[0]; if (!cgp_read(b, &r0, &r1)) { puts("0 9 bad 0"); continue; } wanted = 1; generate(); printf("%02x %d ", p->sq, p->dir); for (i = 0; i < (p->dir == EXCHANGE ? p->n : p->len); i++) putchar(!p->t[i] ? p->dir == EXCHANGE ? '?' : '.' : (p->t[i] & BLANK ? 96 : 64) + (p->t[i] & 31)); if (!i) putchar('-'); printf(" %d\n", p->score); } return 0; }
