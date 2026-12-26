/* The robot's own engine is engine2 too (its C half): of equal plays it takes the same one as the machine, which common/'s does not always */
#include <stdio.h>
#include <stdlib.h>
#include "magpie68.h"
#include "platform.h"
u8 leaf5 = 1, *wknow; s16 *leaves; extern u8 *lvsmem, *wkmem, *host4; static FILE *wf; s16 leafv(u32 i) { return (s16)(lvsmem[i * 2] << 8 | lvsmem[i * 2 + 1]); }
static s32 rd(void *to, u32 n) { return fread(to, 1, n, wf); }
void robopen(const char *lex) { char w[300]; u8 b[4]; u32 n; static Tables68 t; sprintf(w, "snap/words/%s.d68", strstr(lex, "CSW24") ? "CSW24" : "NWL23"); wf = fopen(w, "rb"); if (!wf) { perror(w); exit(1); } fread(b, 1, 4, wf); n = (u32)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3];
  host4 = malloc(2 << 20); t.mem[0] = host4 + 70000; t.memsize[0] = M68_FAST(n); t.room = malloc(65000); t.roomsize = 65000; if (!m68_load(&t, n, rd) || t.form != 4) { puts("m68_load"); exit(1); } fclose(wf); { extern void *pre68; extern u32 pres68; pres68 = 21600; pre68 = malloc(20 * 21600 + 64); } wknow = wkmem; }
u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_span, n_prearcs, n_crarcs;
unsigned short v_ticks(void) { return 0; }      /* review.c asks; the robot sets no limit of time */
