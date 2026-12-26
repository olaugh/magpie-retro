/* What the Workbench does when MAGPIE's icon is opened, as the AROS ROM has no Workbench: loads games/MAGPIE, makes a process of it, sends it the message with the drawer's lock, waits for the answer, unloads it */
#include "types.h"
extern void *am_exec, *am_dos; s32 lib(void *, s32, const s32 *);
#define L(b, o, ...) lib(b, o, (const s32[8]){__VA_ARGS__})
#define P(x) ((s32)(x))
static u32 port[10], msg[12], args[4];
int main(void) { s32 lock = L(am_dos, -84, 0, P("games"), -2), old, seg, proc; u8 *me = (u8 *)L(am_exec, -294, 0); old = L(am_dos, -126, 0, lock); seg = L(am_dos, -150, 0, P("MAGPIE")); L(am_dos, -126, 0, old); if (!lock || !seg) return 20;
  proc = L(am_dos, -138, 0, P("MAGPIE"), 0, seg);         /* CreateProc(name, pri, seg, stack): d1 to d4 */
  { u8 *p = (u8 *)port; p[8] = 4; p[14] = 0; p[15] = (u8)L(am_exec, -330, -1); *(void **)(p + 16) = me; *(u32 *)(p + 20) = P(p + 24); *(u32 *)(p + 24) = 0; *(u32 *)(p + 28) = P(p + 20); }
  { u8 *m = (u8 *)msg; m[8] = 5; *(u32 *)(m + 14) = P(port); *(u16 *)(m + 18) = 40; *(u32 *)(m + 20) = proc; *(u32 *)(m + 24) = seg; *(u32 *)(m + 28) = 1; *(u32 *)(m + 36) = P(args); args[0] = lock; args[1] = P("MAGPIE"); L(am_exec, -366, 0, 0, 0, 0, proc, P(m)); }
  L(am_exec, -384, 0, 0, 0, 0, P(port)); L(am_exec, -372, 0, 0, 0, 0, P(port)); L(am_dos, -156, 0, seg); L(am_dos, -90, 0, lock); return 0; }
