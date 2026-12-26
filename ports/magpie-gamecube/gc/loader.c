/* The disc's own loader, at 81200000: the console (or the emulator, or a loader program) reads it from the disc and calls it, and it says which pieces of the disc go where: the program's header, then its parts. Our own code; it does the least that is asked of one */
typedef unsigned u32; typedef unsigned char u8;
static u32 step, dol; static u32 head[64] __attribute__((aligned(32)));
static void init(void (*report)(const char *, ...)) { (void)report; step = 0; }
static int next(void **to, u32 *size, u32 *at) { u32 i;
  if (!step) { *to = head; *size = 32 * ((0x440 + 31) / 32 - 0x420 / 32); *at = 0x420; step = 1; return 1; }        /* where the program is */
  if (step == 1) { __asm__ volatile("sync"); dol = head[0]; *to = head; *size = 256; *at = dol; step = 2; return 1; }
  for (i = step - 2; i < 18; i++) if (head[36 + i]) { *to = (void *)head[18 + i]; *size = (head[36 + i] + 31) & ~31u; *at = dol + head[i]; step = i + 3; return 1; }
  return 0; }
static void *done(void) { u32 i, a, e; for (i = 0; i < 18; i++) for (a = head[18 + i], e = a + head[36 + i]; a < e; a += 32) __asm__ volatile("dcbst 0,%0\n\tsync\n\ticbi 0,%0" : : "r"(a)); __asm__ volatile("sync\n\tisync"); return (void *)head[56]; }
__attribute__((section(".init"))) void entry(void (**a)(void (*)(const char *, ...)), int (**b)(void **, u32 *, u32 *), void *(**c)(void)) { *a = init; *b = next; *c = done; }
