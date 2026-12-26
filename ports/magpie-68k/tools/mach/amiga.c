/* The Amiga: a screen and a window of Intuition's (Kickstart 1.2 has every call), drawn on directly; the pointer is the system's sprite */
#include "mach.h"
s32 lib(void *base, s32 off, const s32 *r); extern void *am_exec, *am_dos;
/* registers by name: LIB(base, offset, .d0 = ..., .a1 = ...) */
typedef struct { s32 d0, d1, d2, d3, a0, a1, a2, a3; } Regs;
#define LIB(b, o, ...) ({ Regs r_ = {__VA_ARGS__}; lib(b, o, (const s32 *)&r_); })
#define P(x) (s32)(x)
#define W16(p, o) (*(volatile u16 *)((u8 *)(p) + (o)))
#define W32(p, o) (*(volatile u32 *)((u8 *)(p) + (o)))
Surf scr; u8 m_hz, m_amiga = 1; u32 m_tick; static void *gfx, *itu, *console; static void *screen, *window; static u32 ioreq[12]; static u8 ntsc, inited; static u16 rows; u8 am_chipplanes;
static struct { void *p; u32 n; } got[16];
typedef struct { s16 x, y, w, h, depth; u8 dpen, bpen; u16 view, type; void *font; const char *title; void *gad, *bm; } __attribute__((packed)) NewScreen;     /* 32 bytes */
typedef struct { s16 x, y, w, h; u8 dpen, bpen; u32 idcmp, flags; void *gad, *check; const char *title; void *screen, *bm; u16 minw, minh, maxw, maxh, type; } __attribute__((packed)) NewWindow;  /* 48 */
u8 m_init(void) { if (inited) return 1; gfx = (void *)LIB(am_exec, -552, .a1 = P("graphics.library"), .d0 = 33); itu = (void *)LIB(am_exec, -552, .a1 = P("intuition.library"), .d0 = 33); if (!gfx || !itu) { m_exit(); return 0; }
  ntsc = W16(gfx, 206) & 1; m_hz = ntsc ? 60 : 50; m_tick = ntsc ? 15734 : 15625; rows = ntsc ? 200 : 256;
  if (!LIB(am_exec, -444, .a0 = P("console.device"), .d0 = -1, .a1 = P(ioreq), .d1 = 0)) console = (void *)W32(ioreq, 20);      /* only its RawKeyConvert: the keyboard the user chose */
  inited = 1; return 1; }
u8 m_modes(void) { return 1 << S_HIRES | 1 << S_LACE; }
u8 m_open(u8 mode, u8 planes) { NewScreen ns = {0}; NewWindow nw = {0}; u8 i; if (mode != S_HIRES && mode != S_LACE) return 0; if (!planes) planes = 4; m_close();
  ns.w = 640; ns.h = mode == S_LACE ? 2 * rows : rows; ns.depth = planes; ns.dpen = 0; ns.bpen = 0; ns.view = 0x8000 | (mode == S_LACE ? 4 : 0); ns.type = 0x10F; /* CUSTOMSCREEN, SCREENQUIET */
  screen = (void *)LIB(itu, -198, .a0 = P(&ns)); if (!screen) return 0; LIB(itu, -282, .a0 = P(screen), .d0 = 0); /* ShowTitle */
  nw.w = 640; nw.h = ns.h; nw.idcmp = 0x8 | 0x10 | 0x400; /* MOUSEBUTTONS, MOUSEMOVE, RAWKEY */ nw.flags = 0x100 | 0x200 | 0x800 | 0x1000 | 0x10000 | 0x20000; /* BACKDROP, REPORTMOUSE, BORDERLESS, ACTIVATE, RMBTRAP, NOCAREREFRESH */ nw.screen = screen; nw.type = 0xF; nw.minw = nw.maxw = 640; nw.minh = nw.maxh = ns.h;
  window = (void *)LIB(itu, -204, .a0 = P(&nw)); if (!window) { m_close(); return 0; }
  scr.w = 640; scr.h = ns.h; scr.planes = planes; scr.inter = 0; scr.line = W16(screen, 184); scr.step = 2; for (i = 0; i < 4; i++) scr.pl[i] = i < planes ? (u8 *)W32(screen, 192 + 4 * i) : 0;
  for (i = 0; i < planes; i++) { u32 *z = (u32 *)scr.pl[i]; u32 k = (u32)scr.line * scr.h / 4; while (k--) *z++ = 0; } return 1; }
void m_close(void) { if (window) LIB(itu, -72, .a0 = P(window)); window = 0; if (screen) LIB(itu, -66, .a0 = P(screen)); screen = 0; }
void m_exit(void) { u8 i; m_close(); for (i = 0; i < 16; i++) if (got[i].p) { LIB(am_exec, -210, .a1 = P(got[i].p), .d0 = got[i].n); got[i].p = 0; } if (console) LIB(am_exec, -450, .a1 = P(ioreq)); console = 0; if (itu) LIB(am_exec, -414, .a1 = P(itu)); if (gfx) LIB(am_exec, -414, .a1 = P(gfx)); itu = gfx = 0; inited = 0; }
void m_palette(const u16 *rgb, u8 n) { if (screen) LIB(gfx, -192, .a0 = P(screen) + 44, .a1 = P(rgb), .d0 = n); }      /* LoadRGB4 */
/* a US keyboard, if console.device cannot be asked */
static const char us[] = "`1234567890-=\\\0" "0qwertyuiop[]\0" "123asdfghjkl;'\0\0" "456\0zxcvbnm,./\0" ".789";
static u16 convert(u8 *m) { u16 code = W16(m, 24), q = W16(m, 26); u16 evw[11]; u8 *ev = (u8 *)evw, buf[8]; u8 i; s32 n;
  switch (code) { case 0x4C: return K68_UP; case 0x4D: return K68_DOWN; case 0x4E: return K68_RIGHT; case 0x4F: return K68_LEFT; case 0x5F: return K68_HELP; } if (code >= 0x50 && code <= 0x59) return K68_F1 + code - 0x50; if (code >= 0x60) return 0;
  if (console) { for (i = 0; i < 22; i++) ev[i] = 0; ev[4] = 1; W16(ev, 6) = code; W16(ev, 8) = q; if (W32(m, 28)) W32(ev, 10) = *(u32 *)W32(m, 28); n = LIB(console, -48, .a0 = P(ev), .a1 = P(buf), .d1 = 8, .a2 = 0); return n == 1 ? buf[0] : 0; }
  if (code == 0x40) return ' '; if (code == 0x41) return 8; if (code == 0x44 || code == 0x43) return 13; if (code == 0x45) return 27; if (code == 0x46) return 127; if (code < sizeof us) { u8 c = us[code]; if ((q & 7) && c >= 'a' && c <= 'z') c -= 32; return c; } return 0; }
static u8 again; static s16 mx, my;
u8 m_event(Event *e) { u8 *m; u32 cls; u16 code; if (!window) return 0; for (;;) { m = (u8 *)LIB(am_exec, -372, .a0 = W32(window, 86)); if (!m) { if (!again) return 0; again = 0; e->type = E_MOVE; e->x = mx; e->y = my; t_pointer(mx, my); return E_MOVE; }
    cls = W32(m, 20); code = W16(m, 24); mx = e->x = W16(m, 32); my = e->y = W16(m, 34); e->type = 0; e->ch = 0; if (cls == 0x400) { e->ch = convert(m); if (e->ch) e->type = E_KEY; } else if (cls == 8) { e->type = code & 0x80 ? E_UP : E_DOWN; e->b = (code & 0x7F) == 0x69; } else if (cls == 0x10) again = 1; /* many moves become one */
    LIB(am_exec, -378, .a1 = P(m)); if (e->type) { t_pointer(mx, my); return e->type; } } }
void m_vsync(void) { LIB(gfx, -270, 0); }
/* CIA B counts the picture's lines, 24 bits; reading the high byte holds the others until the low one is read */
u32 m_time(void) { static u32 last, high; u32 t = (u32)*(volatile u8 *)0xBFDA00 << 16; t |= (u32)*(volatile u8 *)0xBFD900 << 8; t |= *(volatile u8 *)0xBFD800; if (t < last) high += 0x1000000; last = t; return high + t; }
u32 m_ms(u32 t) { return t * 8 / (m_tick / 125); }
s32 m_load(const char *name, void *to, u32 max) { s32 h = LIB(am_dos, -30, .d1 = P(name), .d2 = 1005), n; if (!h) return -1; n = LIB(am_dos, -42, .d1 = h, .d2 = P(to), .d3 = max); LIB(am_dos, -36, .d1 = h); return n; }
s32 m_save(const char *name, const void *from, u32 n) { s32 h = LIB(am_dos, -30, .d1 = P(name), .d2 = 1006), r; if (!h) return -1; r = LIB(am_dos, -48, .d1 = h, .d2 = P(from), .d3 = n); LIB(am_dos, -36, .d1 = h); return r; }
void *m_alloc(u32 n, u8 chip) { u8 i; void *p; for (i = 0; i < 16 && got[i].p; i++) ; if (i == 16) return 0; p = (void *)LIB(am_exec, -198, .d0 = n, .d1 = chip ? 2 : 0); got[i].p = p; got[i].n = n; return p; }
u32 m_free(void) { return LIB(am_exec, -216, .d1 = 0x20000); }
