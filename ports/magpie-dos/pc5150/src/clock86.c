/* A limit on the time of a search: the timer's interrupt ends it, with the best play so far. The search loses nothing by it, there is nothing in its loops that looks at a clock */
#include <dos.h>
#include "engine.h"
void halt86(void); static void (__interrupt __far *old)(); static volatile u16 left;
#ifdef GAME     /* the whole game: the interrupt also ends a search when a key waits (cutkeys: 255 any key, 1 only Esc), and asks twice a second for the clocks on the screen */
volatile u8 beat; static u8 beats;
#define B40(t, o) (*(volatile t __far *)MK_FP(0x40, (o)))
static void __interrupt __far tock(void) { if (left && !--left) { left = 1; halt86(); } if (cutkeys) { u16 h = B40(u16, 0x1A); if (h != B40(u16, 0x1C) && (cutkeys == 255 || B40(u8, h) == 27)) halt86(); } if (++beats > 8) { beats = 0; beat = 1; } _chain_intr(old); }
/* Ctrl-Break and Ctrl-C do nothing: DOS would write ^C over the picture before it asks INT 23h. So the BIOS's key goes nowhere, and DOS looks for Ctrl-C only when it reads keys, which this program never lets it do */
void __interrupt __far brk86(void); static void (__interrupt __far *old1b)(); static u8 brkwas; static u8 dosbreak(u8 al, u8 dl) { union REGS r; r.h.ah = 0x33; r.h.al = al; r.h.dl = dl; intdos(&r, &r); return r.h.dl; }
void clock_start(void) { brkwas = dosbreak(0, 0); dosbreak(1, 0); old1b = _dos_getvect(0x1B); _dos_setvect(0x1B, brk86); old = _dos_getvect(0x1C); _dos_setvect(0x1C, tock); }
void limit_on(u16 t) { t = t < 660 ? t * 10 / 33 : t / 33 * 10; simcut = 0; _disable(); left = t ? t : 1; _enable(); }      /* 60ths of a second, as the game counts */
#else
#include "clock86.h"
u16 v_ticks(void) { return *(volatile u16 __far *)MK_FP(0x40, 0x6C); }
static void __interrupt __far tock(void) { if (left && !--left) { left = 1; halt86(); } _chain_intr(old); }      /* again at every tick, until the search is over */
void limit_on(u16 ticks) { simcut = 0; if (!old) { old = _dos_getvect(0x1C); _dos_setvect(0x1C, tock); } _disable(); left = ticks; _enable(); }
#endif
u8 limit_off(void) { u8 cut; _disable(); left = 0; _enable(); cut = simcut; simcut = 0; return cut; }
void limit_end(void) { if (old) { _dos_setvect(0x1C, old); old = 0;
#ifdef GAME
    _dos_setvect(0x1B, old1b); dosbreak(1, brkwas);
#endif
  } }
