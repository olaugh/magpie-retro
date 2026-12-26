/* The PC's keyboard through INT 16h and the mouse through INT 33h, for DJGPP and Open Watcom. No interrupt handler of our own: the BIOS keeps 15 keys, the mouse driver counts clicks. */
#include "input.h"
#if defined(__DJGPP__)
#include <dpmi.h>
#include <go32.h>
#include <string.h>
#include <sys/farptr.h>
#include <signal.h>
#include <sys/exceptn.h>
typedef struct { u16 ax, bx, cx, dx, fl; } Regs;
static void intr_(u8 n, Regs *r) { __dpmi_regs d; memset(&d, 0, sizeof d); d.x.ax = r->ax; d.x.bx = r->bx; d.x.cx = r->cx; d.x.dx = r->dx; __dpmi_int(n, &d); r->ax = d.x.ax; r->bx = d.x.bx; r->cx = d.x.cx; r->dx = d.x.dx; r->fl = d.x.flags; }
#define PEEKB(a) _farpeekb(_dos_ds, (a))
#define PEEKW(a) _farpeekw(_dos_ds, (a))
#elif defined(__WATCOMC__)
#include <dos.h>
typedef struct { u16 ax, bx, cx, dx, fl; } Regs;
#ifdef GAME                     /* the 5150: a call of our own, the library's take a KB (pc5150/src/crit86.asm) */
void __cdecl __far bios86(u8 n, void *r);
#define intr_ bios86
#else
static void intr_(u8 n, Regs *r) { union REGPACK p; p.w.ax = r->ax; p.w.bx = r->bx; p.w.cx = r->cx; p.w.dx = r->dx; p.w.si = p.w.di = p.w.bp = 0; p.w.ds = p.w.es = 0; p.w.flags = 0; intr(n, &p); r->ax = p.w.ax; r->bx = p.w.bx; r->cx = p.w.cx; r->dx = p.w.dx; r->fl = p.w.flags; }
#endif
#define PEEKB(a) (*(volatile u8 __far *)MK_FP(0x40, (a) - 0x400))
#define PEEKW(a) (*(volatile u16 __far *)MK_FP(0x40, (a) - 0x400))
#endif
u8 in_mouse; s16 mx, my; static s16 sw_ = 640, sh_ = 480; static Event ring[16]; static u8 rh, rt;
void in_push(const Event *e) { u8 n = (rt + 1) & 15; if (e->type == IN_MOVE && rt != rh && ring[(rt - 1) & 15].type == IN_MOVE) { ring[(rt - 1) & 15] = *e; return; } if (n == rh) return; ring[rt] = *e; rt = n; }
/* scan codes of the letters, a to z */
static const u8 scan[26] = {0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C};
u8 in_decode(u16 code, u8 sh, Event *e) { u8 c = (u8)code, s = (u8)(code >> 8), i; static const u8 ext[22][2] = {{0x48, KEY_UP}, {0x50, KEY_DOWN}, {0x4B, KEY_LEFT}, {0x4D, KEY_RIGHT}, {0x47, KEY_HOME}, {0x4F, KEY_END}, {0x49, KEY_PGUP}, {0x51, KEY_PGDN}, {0x3B, KEY_F1}, {0x44, KEY_F10}, {0x53, KEY_BACK},
    {0x73, KEY_LEFT}, {0x74, KEY_RIGHT}, {0x77, KEY_HOME}, {0x75, KEY_END}, {0x8D, KEY_UP}, {0x91, KEY_DOWN}, {0x84, KEY_PGUP}, {0x76, KEY_PGDN}, {0x94, KEY_TAB}, {0x95, '/'}, {0x0F, KEY_TAB}};
  e->type = IN_KEY; e->x = e->y = 0; e->mods = ((sh & 3) ? MOD_SHIFT : 0) | ((sh & 4) ? MOD_CTRL : 0) | ((sh & 8) ? MOD_ALT : 0); if (c == 0xE0 && s) c = 0;
  if (!c) { for (i = 0; i < 22; i++) if (ext[i][0] == s) { e->key = ext[i][1]; if (i > 10 && i < 21) e->mods |= MOD_CTRL; return 1; } if (e->mods & MOD_ALT) for (i = 0; i < 26; i++) if (scan[i] == s) { e->key = 'a' + i; return 1; } return 0; }
  /* Ctrl with J, M, I, H, [ gives the characters of line feed, Enter, Tab, Backspace, Escape: the scan code tells them apart */
  if (c < 32) { for (i = 0; i < 26; i++) if (scan[i] == s) { e->key = 'a' + i; e->mods |= MOD_CTRL; return 1; }
    if (c == 27 || c == 9 || c == 8 || c == 13) { e->key = c; return 1; } if (c == 10) { e->key = KEY_ENTER; e->mods |= MOD_CTRL; return 1; } if (c == 31) { e->key = '/'; e->mods |= MOD_CTRL; return 1; } return 0; }     /* 31: Ctrl+/ on some keyboards, Ctrl+- on most */
  if (c == 127) { e->key = KEY_BACK; e->mods |= MOD_CTRL; return 1; } if (c > 126) return 0; if (c >= 'A' && c <= 'Z') c += 32; e->key = c; return 1; }
static u8 enh;
static void poll(void) { Regs r; Event e; s16 dx, dy; u8 k;
  for (;;) { r.ax = enh ? 0x1100 : 0x0100; r.bx = r.cx = r.dx = 0; if (PEEKW(0x41A) == PEEKW(0x41C)) break; intr_(0x16, &r); if (r.fl & 0x40) break; r.ax = enh ? 0x1000 : 0; intr_(0x16, &r); if (in_decode(r.ax, PEEKB(0x417), &e)) in_push(&e); }
  if (!in_mouse) return; r.ax = 11; r.bx = r.cx = r.dx = 0; intr_(0x33, &r); dx = (s16)r.cx; dy = (s16)r.dx;
  if (dx || dy) { static s16 fx, fy; s16 ox = mx, oy = my; long a = (long)dx * sw_ + fx, b = (long)dy * sh_ + fy; mx += (s16)(a / 640); fx = (s16)(a % 640); my += (s16)(b / 480); fy = (s16)(b % 480); if (mx < 0) mx = 0; if (my < 0) my = 0; if (mx >= sw_) mx = sw_ - 1; if (my >= sh_) my = sh_ - 1; if (mx != ox || my != oy) { e.type = IN_MOVE; e.key = e.mods = 0; e.x = mx; e.y = my; in_push(&e); } }
  for (k = 5; k < 7; k++) { r.ax = k; r.bx = 0; r.cx = r.dx = 0; intr_(0x33, &r); if (r.bx) { static u8 is; if (k == 6 && !is) continue; is = k == 5; e.type = k == 5 ? IN_DOWN : IN_UP; e.key = 0; e.mods = 0; e.x = mx; e.y = my; in_push(&e); } } }    /* the left button's presses and releases since the last look */
void in_start(u8 mouse) { Regs r; enh = (PEEKB(0x496) & 0x10) != 0;
#ifdef __DJGPP__
  __djgpp_set_ctrl_c(0); _go32_want_ctrl_break(1);
#endif
  in_mouse = 0; if (!mouse) return; { u32 v = (u32)PEEKW(0xCC - 0) | (u32)PEEKW(0xCE) << 16;
#ifdef __WATCOMC__
    v = (u32)*(u16 __far *)MK_FP(0, 0xCC) | (u32)*(u16 __far *)MK_FP(0, 0xCE) << 16; if (!v || *(u8 __far *)MK_FP((u16)(v >> 16), (u16)v) == 0xCF) return;
#else
    if (!v || PEEKB(((v >> 16) << 4) + (v & 0xFFFF)) == 0xCF) return;
#endif
  } r.ax = 0; r.bx = r.cx = r.dx = 0; intr_(0x33, &r); in_mouse = r.ax == 0xFFFF; }
void in_screen(u16 w, u16 h) { Regs r; if (sw_) { mx = (s16)((long)mx * w / sw_); my = (s16)((long)my * h / sh_); } sw_ = w; sh_ = h; if (!mx && !my) { mx = w / 2; my = h / 2; } if (in_mouse) { u8 k; for (k = 11; k; k = k == 11 ? 5 : k == 5 ? 6 : 0) { r.ax = k; r.bx = r.cx = r.dx = 0; intr_(0x33, &r); } } }
void in_end(void) { Regs r; if (in_mouse) { r.ax = 0; r.bx = r.cx = r.dx = 0; intr_(0x33, &r); } }
#ifndef ROBOT
u8 in_ready(void) { poll(); return rh != rt; }
u8 in_get(Event *e) { poll(); if (rh == rt) return 0; *e = ring[rh]; rh = (rh + 1) & 15; return 1; }
#else           /* the test's events come first through the same queue; robot.c */
u8 in_real(Event *e) { poll(); if (rh == rt) return 0; *e = ring[rh]; rh = (rh + 1) & 15; return 1; }
#endif
