/* Memory timing of an 8 MHz ARM2 with MEMC1a, in ticks of 125 ns. Used by the patched armemu.c and fastmap.c;
 * see arcem-timing.diff. ArcEm itself counts one tick for every memory access.
 *   RAM: sequential 1 tick, any other 2; a run starts afresh at each 16-byte boundary
 *   ROM: 450, 325 or 200 ns by the MEMC control register, taken as 4, 3 or 2 ticks, never sequential
 *   I/O: 4 ticks, a guess (it depends on the device)
 * The share of the memory that the screen takes is added in headless.c. */
#ifndef ARC_TIMING_H
#define ARC_TIMING_H
#include <stdint.h>
extern uint32_t arc_next, arc_lowrom, arc_highrom;

struct ARMul_State;
extern void arcem_tap_swi(struct ARMul_State *state, uint32_t instr);     /* headless.c: looks at an SWI */

static inline uint32_t arc_slow(uint32_t a)
{
  return a >= 0x3800000 ? arc_highrom : a >= 0x3400000 ? arc_lowrom : a >= 0x3000000 ? 4 : 2;
}

static inline uint32_t arc_fetch(uint32_t a)            /* one instruction word */
{
  uint32_t t;
  a &= 0x3fffffc;
  t = a >= 0x3000000 ? arc_slow(a) : a == arc_next && (a & 15) ? 1 : 2;
  arc_next = a + 4;
  return t;
}

static inline uint32_t arc_load(uint32_t a) { return arc_slow(a & 0x3ffffff); }

static inline uint32_t arc_store(uint32_t a)            /* the fetch after a store is not sequential */
{
  arc_next = ~0u;
  return arc_slow(a & 0x3ffffff);
}

static inline uint32_t arc_run(uint32_t a, uint32_t n, int store)       /* LDM or STM of n words */
{
  uint32_t t;
  a &= 0x3fffffc;
  if (store) arc_next = ~0u;
  if (a >= 0x3000000) return n * arc_slow(a);
  t = n + 1;
  t += ((a + 4 * n - 4) >> 4) - (a >> 4);
  return t;
}
#endif
