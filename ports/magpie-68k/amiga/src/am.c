/* The Amiga: a screen and a window of Intuition's (Kickstart 1.2 has every call), drawn on directly; the pointer is the system's sprite.
   From tools/mach/amiga.c. New: a clock from the vertical blank interrupt, keys with Ctrl and Shift, the program's drawer, files in pieces, quiet disk errors, the dragged tile */
#include "am.h"
s32 lib(void *base, s32 off, const s32 *r); extern void *am_exec, *am_dos; extern u8 *wbmsg; void am_vbl(void);
typedef struct { s32 d0, d1, d2, d3, a0, a1, a2, a3; } Regs;
#define LIB(b, o, ...) ({ Regs r_ = {__VA_ARGS__}; lib(b, o, (const s32 *)&r_); })
#define P(x) (s32)(x)
#define W16(p, o) (*(volatile u16 *)((u8 *)(p) + (o)))
#define W32(p, o) (*(volatile u32 *)((u8 *)(p) + (o)))
Surf scr; u8 m_hz, m_amiga = 1, m_wb; u32 m_tick; volatile u32 m_frames; void (*m_piece)(u32 done);
static void *gfx, *itu, *console; static void *screen, *window; static u32 ioreq[12]; static u8 ntsc, inited; static u16 rows; static u32 server[6]; static u16 *sprite;
#define NGOT 24
#define GH 15                   /* the dragged tile's lines */
static struct { void *p; u32 n; } got[NGOT];
typedef struct { s16 x, y, w, h, depth; u8 dpen, bpen; u16 view, type; void *font; const char *title; void *gad, *bm; } __attribute__((packed)) NewScreen;     /* 32 bytes */
typedef struct { s16 x, y, w, h; u8 dpen, bpen; u32 idcmp, flags; void *gad, *check; const char *title; void *screen, *bm; u16 minw, minh, maxw, maxh, type; } __attribute__((packed)) NewWindow;  /* 48 */
u8 m_init(void) { if (inited) return 1; m_wb = wbmsg != 0; gfx = (void *)LIB(am_exec, -552, .a1 = P("graphics.library"), .d0 = 33); itu = (void *)LIB(am_exec, -552, .a1 = P("intuition.library"), .d0 = 33); if (!gfx || !itu) { m_exit(); return 0; }
  ntsc = W16(gfx, 206) & 1; m_hz = ntsc ? 60 : 50; m_tick = ntsc ? 15734 : 15625; rows = ntsc ? 200 : 256;
  if (!LIB(am_exec, -444, .a0 = P("console.device"), .d0 = -1, .a1 = P(ioreq), .d1 = 0)) console = (void *)W32(ioreq, 20);      /* only its RawKeyConvert: the keyboard the user chose */
  W16(server, 8) = 0x0200; W32(server, 10) = P("MAGPIE"); W32(server, 14) = P(&m_frames); W32(server, 18) = P(am_vbl); LIB(am_exec, -168, .d0 = 5, .a1 = P(server));   /* AddIntServer, vertical blank */
  sprite = m_alloc(4 * (GH + 2), 1);       /* the dragged tile: now, for the tables may take all of the chip memory */
  inited = 1; return 1; }
u8 m_modes(void) { return 1 << S_HIRES | 1 << S_LACE; }
u8 m_open(u8 mode, u8 planes) { NewScreen ns = {0}; NewWindow nw = {0}; u8 i; if (mode != S_HIRES && mode != S_LACE) return 0; if (!planes) planes = 4;
  if ((mode == S_LACE || planes > 2) && LIB(am_exec, -216, .d1 = 2) + (screen ? 80L * scr.h * scr.planes : 0) < 80L * rows * (mode == S_LACE ? 2 : 1) * planes + 16384) return screen ? 2 : 0;        /* chip memory: the system needs some of it too, and does badly without. The smallest screen is not asked: it takes the place of the one just closed, and there must be one. 2: the screen there was is still there */
  m_close();
  ns.w = 640; ns.h = mode == S_LACE ? 2 * rows : rows; ns.depth = planes; ns.view = 0x8000 | (mode == S_LACE ? 4 : 0); ns.type = 0x10F; /* CUSTOMSCREEN, SCREENQUIET */
  screen = (void *)LIB(itu, -198, .a0 = P(&ns)); if (!screen) return 0; LIB(itu, -282, .a0 = P(screen), .d0 = 0); /* ShowTitle */
  nw.w = 640; nw.h = ns.h; nw.idcmp = 0x8 | 0x10 | 0x400; /* MOUSEBUTTONS, MOUSEMOVE, RAWKEY */ nw.flags = 0x100 | 0x200 | 0x800 | 0x1000 | 0x10000 | 0x20000; /* BACKDROP, REPORTMOUSE, BORDERLESS, ACTIVATE, RMBTRAP, NOCAREREFRESH */ nw.screen = screen; nw.type = 0xF; nw.minw = nw.maxw = 640; nw.minh = nw.maxh = ns.h;
  window = (void *)LIB(itu, -204, .a0 = P(&nw)); if (!window) { m_close(); return 0; }
  scr.w = 640; scr.h = ns.h; scr.planes = planes; scr.inter = 0; scr.line = W16(screen, 184); scr.step = 2; for (i = 0; i < 4; i++) scr.pl[i] = i < planes ? (u8 *)W32(screen, 192 + 4 * i) : 0;
  for (i = 0; i < planes; i++) { u32 *z = (u32 *)scr.pl[i]; u32 k = (u32)scr.line * scr.h / 4; while (k--) *z++ = 0; } return 1; }
void m_close(void) { if (window) LIB(itu, -72, .a0 = P(window)); window = 0; if (screen) LIB(itu, -66, .a0 = P(screen)); screen = 0; }
/* the Workbench's screen given up, with its 40 KB of chip memory: only if no program has a window there. It comes back at the end */
static u8 nowb; u8 m_nowb(void) { if (nowb || !LIB(itu, -78, 0)) return 0; nowb = 1; return 1; }
void m_front(void) { if (screen) LIB(itu, -252, .a0 = P(screen)); }
static s32 homelock, oldlock; static u8 cwd;
void m_exit(void) { u8 i; m_close(); if (nowb) LIB(itu, -210, 0); nowb = 0; m_quiet(0); if (cwd) { LIB(am_dos, -126, .d1 = oldlock); if (homelock) LIB(am_dos, -90, .d1 = homelock); cwd = 0; homelock = 0; } for (i = 0; i < NGOT; i++) if (got[i].p) { LIB(am_exec, -210, .a1 = P(got[i].p), .d0 = got[i].n); got[i].p = 0; } sprite = 0;
  if (inited) LIB(am_exec, -174, .d0 = 5, .a1 = P(server)); if (console) LIB(am_exec, -450, .a1 = P(ioreq)); console = 0; if (itu) LIB(am_exec, -414, .a1 = P(itu)); if (gfx) LIB(am_exec, -414, .a1 = P(gfx)); itu = gfx = 0; inited = 0; }
void m_palette(const u16 *rgb, u8 n) { if (screen) LIB(gfx, -192, .a0 = P(screen) + 44, .a1 = P(rgb), .d0 = n); }      /* LoadRGB4 */
/* ---- the pointer: a small tile while one is dragged. A sprite has 16 low resolution pixels a line and 3 colors, here 3 the face, 2 the edge and the letter; the person's own colors come back after it */
static u16 ptrc[3]; static u8 ghosted;
static void ptr_colors(const u16 *k) { u8 i; for (i = 0; i < 3; i++) LIB(gfx, -288, .a0 = P(screen) + 44, .d0 = 17 + i, .d1 = k[i] >> 8 & 15, .d2 = k[i] >> 4 & 15, .d3 = k[i] & 15); }
void m_ghost(const u8 *g, u8 w, u8 h) { static const u16 tile[3] = {0xFED, 0x112, 0xFED}; u8 y, r; if (!window) return; if (!h) { if (ghosted) { ghosted = 0; LIB(itu, -60, .a0 = P(window)); ptr_colors(ptrc); } return; } if (!sprite) return;
  sprite[0] = sprite[1] = 0; for (y = 0; y < GH; y++) { u16 a = y == 0 || y == GH - 1 ? 0 : 0x7FFC, b = 0xFFFE; r = y - (GH - h) / 2; if (r < h) a &= ~((u16)(g[r] << 8) >> ((15 - w) / 2)); sprite[2 + 2 * y] = a; sprite[3 + 2 * y] = b; } sprite[2 + 2 * GH] = sprite[3 + 2 * GH] = 0;
  if (!ghosted) { u8 i; for (i = 0; i < 3; i++) ptrc[i] = LIB(gfx, -582, .a0 = W32(screen, 48), .d0 = 17 + i); ghosted = 1; ptr_colors(tile); } LIB(itu, -270, .a0 = P(window), .a1 = P(sprite), .d0 = GH, .d1 = 16, .d2 = -8, .d3 = -7); }
/* ---- keys and mouse. A US keyboard, if console.device cannot be asked */
static const char us[] = "`1234567890-=\\\0" "0qwertyuiop[]\0" "123asdfghjkl;'\0\0" "456\0zxcvbnm,./\0" ".789";
static u16 plain(u8 *m, u16 code, u16 q) { u16 evw[11]; u8 *ev = (u8 *)evw, buf[8]; u8 i; s32 n; if (code == 0x40) return ' '; if (code == 0x41) return 8; if (code == 0x42) return 9; if (code == 0x44 || code == 0x43) return 13; if (code == 0x45) return 27; if (code == 0x46) return 127;
  if (console) { for (i = 0; i < 22; i++) ev[i] = 0; ev[4] = 1; W16(ev, 6) = code; W16(ev, 8) = q; if (W32(m, 28)) W32(ev, 10) = *(u32 *)W32(m, 28); n = LIB(console, -48, .a0 = P(ev), .a1 = P(buf), .d1 = 8, .a2 = 0); return n == 1 ? buf[0] : 0; }
  if (code < sizeof us) { u8 c = us[code]; if (q & 3) { if (c == '/') c = '?'; if (c == '9') c = '('; if (c == '0') c = ')'; } return c; } return 0; }
static u16 convert(u8 *m) { u16 code = W16(m, 24), q = W16(m, 26), c, f = (q & 3 ? MS : 0) | (q & 8 ? MC : 0); 
  if (code & 0x80) return 0; if ((q & 0x200) && code != 0x41 && code != 0x40 && (code < 0x4C || code > 0x4F)) return 0;      /* held down: only arrows, space and backspace repeat */
  switch (code) { case 0x4C: return f | K68_UP; case 0x4D: return f | K68_DOWN; case 0x4E: return f | K68_RIGHT; case 0x4F: return f | K68_LEFT; case 0x5F: return K68_HELP; } if (code >= 0x50 && code <= 0x59) return f | (K68_F1 + code - 0x50); if (code >= 0x60) return 0;
  c = plain(m, code, q & (f & MC ? 0x8000 : 0x80F7)); if (c >= 'a' && c <= 'z') c -= 32; if (c < 32 || (c >= 'A' && c <= 'Z')) return c ? f | c : 0; return c ? (f & MC) | c : 0; }
static u8 again; static s16 mx, my;
u8 m_event(Event *e) { u8 *m; u32 cls; u16 code; if (!window) return 0; for (;;) { m = (u8 *)LIB(am_exec, -372, .a0 = W32(window, 86)); if (!m) { if (!again) return 0; again = 0; e->type = E_MOVE; e->x = mx; e->y = my; t_pointer(mx, my); return E_MOVE; }
    cls = W32(m, 20); code = W16(m, 24); mx = e->x = W16(m, 32); my = e->y = W16(m, 34); e->type = 0; e->ch = 0; if (cls == 0x400) { e->ch = convert(m); if (e->ch) e->type = E_KEY; } else if (cls == 8) { e->type = code & 0x80 ? E_UP : E_DOWN; e->b = (code & 0x7F) == 0x69; } else if (cls == 0x10) again = 1; /* many moves become one */
    LIB(am_exec, -378, .a1 = P(m)); if (e->type) { t_pointer(mx, my); return e->type; } } }
void m_vsync(void) { LIB(gfx, -270, 0); }
u32 m_time(void) { return m_frames; }
u32 m_ms(u32 t) { return t * 1000 / m_hz; }
/* ---- files. Names are taken in the program's own drawer: from the Workbench it says which, from the shell it is the one there now, that of the program's name, or the disk */
void m_quiet(u8 on) { static s32 was; static u8 is; u8 *t; if (is == on) return; is = on; t = (u8 *)LIB(am_exec, -294, .a1 = 0); if (on) { was = *(s32 *)(t + 184); *(s32 *)(t + 184) = -1; } else *(s32 *)(t + 184) = was; }
s32 m_size(const char *name) { static u32 fib[65] __attribute__((aligned(4))); s32 l = LIB(am_dos, -84, .d1 = P(name), .d2 = -2), n = -1; if (!l) return -1; if (LIB(am_dos, -102, .d1 = l, .d2 = P(fib)) && (s32)fib[1] < 0) n = fib[31]; LIB(am_dos, -90, .d1 = l); return n; }
static void go(s32 l) { s32 o = LIB(am_dos, -126, .d1 = l); if (!cwd) { oldlock = o; cwd = 1; } else if (homelock) LIB(am_dos, -90, .d1 = homelock); homelock = l; }
static u8 anyof(const char *const *f) { for (; *f; f++) if (m_size(*f) > 0) return 1; return 0; }
/* the drawer is held by a lock of its own: names then mean its disk, whichever one is in the drive */
static const char *const *homef; u8 m_there(void) { m_quiet(1); return !homef || anyof(homef); }
u8 m_home(const char *const *f) { homef = f; u8 *t = (u8 *)LIB(am_exec, -294, .a1 = 0); s32 l; m_quiet(1);
  if (wbmsg && W32(wbmsg, 28) && W32(wbmsg, 36) && W32(W32(wbmsg, 36), 0)) { l = LIB(am_dos, -126, .d1 = W32(W32(wbmsg, 36), 0)); if (!cwd) { oldlock = l; cwd = 1; } }       /* the drawer of the icon: its lock stays the Workbench's */
  if (anyof(f)) { if (!cwd && (l = LIB(am_dos, -84, .d1 = P(""), .d2 = -2)) != 0) go(l); return 1; }
  if (W32(t, 172)) { u8 *cli = (u8 *)(W32(t, 172) << 2), *n = (u8 *)(W32(cli, 16) << 2), i, e = 0; char b[80]; if (n && n[0] < 78) { for (i = 0; i < n[0]; i++) { b[i] = n[1 + i]; if (b[i] == ':') e = i + 1; else if (b[i] == '/') e = i; } if (e) { b[e] = 0; l = LIB(am_dos, -84, .d1 = P(b), .d2 = -2); if (l) { go(l); if (anyof(f)) return 1; } } } }
  if (W16(am_dos, 20) >= 36) { l = LIB(am_dos, -84, .d1 = P("PROGDIR:"), .d2 = -2); if (l) { go(l); if (anyof(f)) return 1; } }
  l = LIB(am_dos, -84, .d1 = P("MAGPIE:"), .d2 = -2); if (l) { go(l); if (anyof(f)) return 1; } return 0; }
s32 m_openfile(const char *name) { return LIB(am_dos, -30, .d1 = P(name), .d2 = 1005); }
void m_closefile(s32 h) { if (h) LIB(am_dos, -36, .d1 = h); }
s32 m_read(s32 h, void *to, u32 n) { u32 done = 0; while (done < n) { u32 k = n - done > 16384 ? 16384 : n - done; s32 r = LIB(am_dos, -42, .d1 = h, .d2 = P(to) + done, .d3 = k); if (r <= 0) break; done += r; if (m_piece) m_piece(r); } return done; }
s32 m_load(const char *name, void *to, u32 max) { s32 h = m_openfile(name), n; if (!h) return -1; n = m_read(h, to, max); m_closefile(h); return n; }
/* asked first whether the disk may be written to: AROS would wait for an answer to its requester */
static u8 writable(void) { static u32 id[9] __attribute__((aligned(4))); /* AmigaDOS 1.x takes a quarter of its address */ s32 l = LIB(am_dos, -84, .d1 = P(""), .d2 = -2), ok; if (!l) return 1; ok = LIB(am_dos, -114, .d1 = l, .d2 = P(id)); LIB(am_dos, -90, .d1 = l); return !ok || id[2] != 80; }
s32 m_save2(const char *name, const void *from, u32 n, const void *more, u32 n2) { s32 h, r; if (!writable()) return -1; h = LIB(am_dos, -30, .d1 = P(name), .d2 = 1006); if (!h) return -1; r = LIB(am_dos, -48, .d1 = h, .d2 = P(from), .d3 = n); if (n2 && r == (s32)n) { s32 k = LIB(am_dos, -48, .d1 = h, .d2 = P(more), .d3 = n2); r = k < 0 ? k : r + k; } LIB(am_dos, -36, .d1 = h); return r; }
s32 m_save(const char *name, const void *from, u32 n) { return m_save2(name, from, n, 0, 0); }
void *m_take(u32 n, u32 kind) { u8 i; void *p; for (i = 0; i < NGOT && got[i].p; i++) ; if (i == NGOT) return 0; p = (void *)LIB(am_exec, -198, .d0 = n, .d1 = kind); got[i].p = p; got[i].n = n; return p; }
void *m_alloc(u32 n, u8 chip) { return m_take(n, chip ? 2 : 0); }
void m_give(void *p) { u8 i; if (p) for (i = 0; i < NGOT; i++) if (got[i].p == p) { LIB(am_exec, -210, .a1 = P(p), .d0 = got[i].n); got[i].p = 0; } }
u32 m_had(const void *p) { u8 i; if (p) for (i = 0; i < NGOT; i++) if (got[i].p == p) return got[i].n; return 0; }
u32 m_free(void) { return LIB(am_exec, -216, .d1 = 0x20000); }
u32 m_total(void) { return LIB(am_exec, -216, .d1 = 0); }
