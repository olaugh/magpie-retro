/* The one header that knows how video memory, ports and the BIOS are reached. Three ways:
   16-bit real mode (Open Watcom, gcc-ia16): far pointers. 32-bit DJGPP: a selector in FS, so no wild pointer can hit DOS.
   Anything else: a pretend card in an array (vsim.c), planes and latches included, for tests on the host. */
#ifndef VMEM_H
#define VMEM_H
#include "engine.h"
#if defined(__WATCOMC__) && defined(__I86__) || defined(__ia16__)
#define VID16
#define VDATA __far             /* fonts live outside the small data segment */
#include <dos.h>
#include <conio.h>
#include <string.h>
typedef u16 voff; typedef volatile u8 __far *vptr;
extern u16 vseg;
#define VBEGIN()
#define VAT(o) ((vptr)MK_FP(vseg, (o)))
#define VR(p) (*(p))
#define VW(p, v) (*(p) = (u8)(v))
#define VSET(p, v, n) _fmemset((void __far *)(p), (v), (n))
/* VXW: write v after a read that fills the EGA's latches. One XCHG does both; Open Watcom would leave the read out, volatile or not */
#ifdef __WATCOMC__
void vxw_(vptr p, u8 v);
#pragma aux vxw_ = "xchg al, es:[di]" __parm [__es __di] [__al] __modify [__al]
#define VXW(p, v) vxw_((p), (v))
#else
#define VXW(p, v) { u8 v_ = (v); __asm__ __volatile__("xchgb %0, %1" : "+q"(v_), "+m"(*(p))); }
#endif
#define OUTB(p, v) outp((p), (v))
#define OUTW(p, v) outpw((p), (v))
#define INB(p) ((u8)inp(p))
#elif defined(__DJGPP__)
#define VDATA
#include <pc.h>
#include <go32.h>
#include <sys/farptr.h>
typedef u32 voff; typedef u32 vptr;
extern u16 vsel; extern u32 vbase;
#define VBEGIN() _farsetsel(vsel)
#define VAT(o) (vbase + (o))
#define VR(p) _farnspeekb(p)
#define VW(p, v) _farnspokeb((p), (u8)(v))
#define VXW(p, v) { (void)_farnspeekb(p); _farnspokeb((p), (u8)(v)); }
static __inline__ void vset_(u32 p, u8 v, u32 n) { u32 w = v * 0x01010101UL; int d0, d1; if (n < 8) { while (n--) _farnspokeb(p++, v); return; } while (p & 3) { _farnspokeb(p++, v); n--; }
  __asm__ __volatile__("pushw %%es\n pushw %%fs\n popw %%es\n cld\n rep\n stosl\n movl %5,%%ecx\n rep\n stosb\n popw %%es" : "=&D"(d0), "=&c"(d1) : "0"(p), "1"(n >> 2), "a"(w), "d"(n & 3) : "memory", "cc"); }
#define VSET(p, v, n) vset_((p), (v), (n))
#define OUTB(p, v) outportb((p), (v))
#define OUTW(p, v) outportw((p), (v))
#define INB(p) inportb(p)
#else
#define VSIM
#define VDATA
typedef u32 voff; typedef u32 vptr;
void sim_w(u32 p, u8 v); u8 sim_r(u32 p); void sim_out(u16 port, u8 v); void sim_set(u32 p, u8 v, u32 n); void sim_mode(u8 fmt);
#define VBEGIN()
#define VAT(o) (o)
#define VR(p) sim_r(p)
#define VW(p, v) sim_w((p), (u8)(v))
#define VXW(p, v) { (void)sim_r(p); sim_w((p), (u8)(v)); }
#define VSET(p, v, n) sim_set((p), (v), (n))
#define OUTB(p, v) sim_out((p), (u8)(v))
#define OUTW(p, v) (sim_out((p), (u8)(v)), sim_out((p) + 1, (u8)((v) >> 8)))
#define INB(p) 0
#endif
typedef struct { u16 ax, bx, cx, dx, fl; } BRegs; void bios10(BRegs *r);        /* INT 10h */
#endif
