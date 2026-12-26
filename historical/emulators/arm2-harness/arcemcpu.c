/* The second processor for the test harness: ArcEm's ARM interpreter in place of the one in arm2run.c.
 *
 * ArcEm's armemu.c, armsupp.c, eventq.c and the processor part of arminit.c are compiled as they are, from
 * the clone in emulators/src/ArcEm (GPL). This file gives them flat memory from &8000 and sends each SWI to
 * the host's OS calls. No ROM, MEMC, VIDC, IOC or disc is emulated: like arm2run, THIS IS NOT RISC OS. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "armdefs.h"
#include "armemu.h"
#include "armcopro.h"
#include "arch/archio.h"
#include "arch/fastmap.h"
#include "eventq.h"

/* in arcemrun.c */
extern void host_swi(uint32_t number, uint32_t *regs, uint32_t *flags);
extern void host_stop(const char *why, uint32_t value, const uint32_t *regs);

ARMul_State statestr;
static FastMapEntry fastmap[FASTMAP_SIZE];


/* named by the parts of arminit.c and armemu.c that are not used here: no timers, no machine to set up */
struct IOCStruct ioc;
void UpdateTimerRegisters(ARMul_State *state) { (void) state; }
bool ARMul_MemoryInit(ARMul_State *state) { (void) state; return false; }
void ARMul_MemoryExit(ARMul_State *state) { (void) state; }
bool ARMul_CoProInit(ARMul_State *state) { (void) state; return false; }
void ARMul_CoProExit(ARMul_State *state) { (void) state; }
void log_msgv(int level, const char *format, va_list ap) { (void) level; vfprintf(stderr, format, ap); }

/* every coprocessor instruction is undefined, as on an ARM2 with nothing fitted */
static void no_copro(ARMul_State *state, ARMword instr) { host_stop("coprocessor instruction", instr, state->Reg); }
void ARMul_LDC(ARMul_State *state, ARMword instr, ARMword address) { (void) address; no_copro(state, instr); }
void ARMul_STC(ARMul_State *state, ARMword instr, ARMword address) { (void) address; no_copro(state, instr); }
void ARMul_MCR(ARMul_State *state, ARMword instr, ARMword source) { (void) source; no_copro(state, instr); }
bool ARMul_MRC(ARMul_State *state, ARMword instr, ARMword *result) { (void) result; no_copro(state, instr); return false; }
void ARMul_CDP(ARMul_State *state, ARMword instr) { no_copro(state, instr); }

/* arminit.c's own one goes to the vectors at 0 to 28; there is nothing there here */
void ARMul_Abort(ARMul_State *state, ARMword vector)
{
  uint32_t pc = (state->Reg[15] - 8) & R15PCBITS, instr, flags;
  if (vector != ARMul_SWIV)
    host_stop(vector == ARMul_UndefinedInstrV ? "undefined instruction" : vector == ARMul_PrefetchAbortV ? "prefetch abort"
              : vector == ARMul_DataAbortV ? "data abort" : "exception", vector, state->Reg);
  instr = *FastMap_Log2Phy(FastMap_GetEntryNoWrap(state, pc), pc);
  flags = state->Reg[15] & CCBITS;
  host_swi(instr & 0xffffff, state->Reg, &flags);
  state->Reg[15] = (state->Reg[15] & ~CCBITS) | (flags & CCBITS);
}

void run_arcem(uint32_t *mem, uint32_t base, uint32_t size)
{
  ARMul_State *state = &statestr;
  FastMapUInt all = FASTMAP_R_USR | FASTMAP_W_USR | FASTMAP_R_OS | FASTMAP_W_OS | FASTMAP_R_SVC | FASTMAP_W_SVC;
  void *funcs = calloc(sizeof(FastMapUInt) / 4, size + 256);
  uint32_t a;
  ARMul_EmulateInit();
  state->FastMap = fastmap;
  state->HasSWP = state->HasCP15 = false;       /* an ARM2 */
  state->FastMapInstrFuncOfs = (FastMapUInt) funcs - ((FastMapUInt) mem << 1);
  for (a = 0; a < size; a += 4096)
    FastMap_GetEntryNoWrap(state, base + a)->FlagsAndData = (((FastMapUInt) mem - base) >> 8) | all;
  state->Reg[15] = R15INTBITS | SVC26MODE;
  state->Bank = SVCBANK;
  state->AbortAddr = 1;
  EventQ_Init(state);
  state->Reg[15] = base | USER26MODE;
  ARMul_R15Altered(state);
  FastMap_RebuildMapMode(state);
  state->Reg[14] = base;
  state->NextInstr = PRIMEPIPE;
  ARMul_Emulate26(state);
}
