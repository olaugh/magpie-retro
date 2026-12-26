/* A copy of tools/mach/st.c (24 December 2026); mach.h says what is added. Keys come with their scan code and the shift keys, errors of the disk come back instead of a dialog.
   The Atari ST: TOS for files, keys and the resolution; the mouse and its pointer our own, so that a program works from the AUTO folder too, where GEM is not up. */
#include "mach.h"
#include "ptr.h"
s32 tcall(const u16 *w, s32 n, s32 trap); void ptr_vbl(void); void ms_vec(void);
#define L(x) (u16)((u32)(x) >> 16), (u16)(u32)(x)
#define CALL(t, ...) ({ const u16 w_[] = {__VA_ARGS__}; tcall(w_, sizeof w_ / 2, t); })
#define GEMDOS(...) CALL(1, __VA_ARGS__)
#define BIOS(...) CALL(13, __VA_ARGS__)
#define XBIOS(...) CALL(14, __VA_ARGS__)
#define M8(a) (*(volatile u8 *)(a))
#define M16(a) (*(volatile u16 *)(a))
#define M32(a) (*(volatile u32 *)(a))
Surf scr; u8 m_hz, m_amiga = 0; u32 m_tick = 38400;
static u8 rez0, sync0, opened, inited; static u16 pal0[16]; static u32 log0, phys0, mouse0; static u32 *vec; static volatile u32 *vslot; static u8 *mem; static u8 conterm0; static volatile u8 *kbrec; static u32 crit0; void ms_crit(void);
/* the mouse: packets come by interrupt; presses wait in a ring */
static volatile s16 mx, my; static volatile u8 mb; static volatile Event q[16]; static volatile u8 qin, qout; static s16 lx, ly;
void ms_packet(const u8 *p) { u8 b = (p[0] >> 1 & 1) | (p[0] << 1 & 2), k; s16 x = mx + (s8)p[1], y = my + (s8)p[2]; if (x < 0) x = 0; if (y < 0) y = 0; if (x >= (s16)scr.w) x = scr.w - 1; if (y >= (s16)scr.h) y = scr.h - 1; mx = x; my = y; t_pointer(x, y);
  for (k = 0; k < 2; k++) if ((b ^ mb) >> k & 1) { volatile Event *e = &q[qin & 15]; if ((u8)(qin - qout) < 16) { e->type = b >> k & 1 ? E_DOWN : E_UP; e->b = k; e->x = x; e->y = y; qin++; } } mb = b; }
void ms_vbl(void) { if (opened) ptr_move(mx, my); }
u8 m_init(void) { u16 i, n; u32 *t; if (inited) return 1; m_hz = 50; rez0 = XBIOS(4); phys0 = XBIOS(2); log0 = XBIOS(3); for (i = 0; i < 16; i++) pal0[i] = M16(0xFF8240 + 2 * i); sync0 = M8(0xFF820A);
  conterm0 = M8(0x484); M8(0x484) = (M8(0x484) & ~1) | 8;        /* no click at each key; the shift keys with each */
  kbrec = (volatile u8 *)XBIOS(14, 1); crit0 = M32(0x404); M32(0x404) = (u32)ms_crit;
  vec = (u32 *)XBIOS(34); mouse0 = vec[4]; vec[4] = (u32)ms_vec;
  n = M16(0x454); t = (u32 *)M32(0x456); vslot = 0; for (i = 1; i < n; i++) if (!t[i]) { vslot = t + i; break; } if (vslot) *vslot = (u32)ptr_vbl;
  inited = 1; return 1; }
u8 m_modes(void) { return rez0 == 2 ? 1 << S_HIGH : 1 << S_MED | 1 << S_LOW; }
u8 m_open(u8 mode, u8 planes) { u8 *p, i; (void)planes; if (mode > S_LOW || !(m_modes() >> mode & 1)) return 0; if (!mem) { mem = m_alloc(32000 + 256 + 512, 1); if (!mem) return 0; } m_close();
  p = (u8 *)(((u32)mem + 511) & ~255UL); for (i = 0; i < 4; i++) scr.pl[i] = p + 2 * i; scr.planes = mode == S_HIGH ? 1 : mode == S_MED ? 2 : 4; scr.inter = 1; scr.step = 2 * scr.planes; scr.line = mode == S_HIGH ? 80 : 160; scr.w = mode == S_LOW ? 320 : 640; scr.h = mode == S_HIGH ? 400 : 200;
  { u32 *z = (u32 *)p; u16 k = 8000; while (k--) *z++ = 0; }
  m_vsync(); if (mode == S_HIGH) XBIOS(5, L(p), L(p), 0xFFFF); else XBIOS(5, L(p), L(p), (u16)(mode == S_MED)); m_vsync(); m_hz = mode == S_HIGH ? 71 : M8(0xFF820A) & 2 ? 50 : 60;
  { u32 *z = (u32 *)p; u16 k = 8000; while (k--) *z++ = 0; }    /* TOS may have written into it */
  mx = lx = scr.w / 2; my = ly = scr.h / 2; ptr_init(); opened = 1; ptr_show(1); return 1; }
void m_close(void) { if (!opened) return; ptr_show(0); opened = 0; m_vsync(); XBIOS(5, L(log0), L(phys0), rez0 == 2 ? 0xFFFF : rez0); m_vsync(); { u16 i; for (i = 0; i < 16; i++) M16(0xFF8240 + 2 * i) = pal0[i]; } }
void m_exit(void) { if (!inited) return; m_close(); vec[4] = mouse0; if (vslot) *vslot = 0; M8(0x484) = conterm0; M32(0x404) = crit0; if (mem) GEMDOS(0x49, L(mem)); mem = 0; inited = 0; }
void m_palette(const u16 *rgb, u8 n) { u8 i; if (scr.planes == 1) { M16(0xFF8240) = rgb[0] & 0x800 ? 1 : 0; return; } /* bit 0: is 0 white? */ for (i = 0; i < n; i++) M16(0xFF8240 + 2 * i) = rgb[i] >> 1 & 0x777; }
static u8 keys(void) { return *(volatile u16 *)(kbrec + 6) != *(volatile u16 *)(kbrec + 8); }       /* the keyboard ring's head and tail */
u8 m_event(Event *e) { s32 k; if (qin != qout) { *e = q[qout & 15]; qout++; return e->type; } if (mx != lx || my != ly) { e->type = E_MOVE; e->x = lx = mx; e->y = ly = my; e->b = mb; return E_MOVE; }
  if (!keys()) return 0; k = BIOS(2, 2); e->type = E_KEY; e->x = mx; e->y = my; e->ch = k & 255; e->scan = (u8)(k >> 16); { u8 m = (u8)((u32)k >> 24); e->mod = (m & 3 ? MOD_SHIFT : 0) | (m & 4 ? MOD_CTRL : 0) | (m & 16 ? MOD_CAPS : 0); }
  { u8 s = e->scan; if (!e->ch) e->ch = s == 0x48 ? K68_UP : s == 0x50 ? K68_DOWN : s == 0x4B ? K68_LEFT : s == 0x4D ? K68_RIGHT : s >= 0x3B && s <= 0x44 ? K68_F1 + s - 0x3B : s == 0x62 ? K68_HELP : s == 0x61 ? K68_UNDO : s == 0x47 || s == 0x77 ? K68_HOME : s == 0x73 ? K68_LEFT : s == 0x74 ? K68_RIGHT : 0x200 + s;
    if (s == 0x1C || s == 0x72) e->ch = 13; else if (s == 0x0E) e->ch = 8; else if (s == 0x0F) e->ch = 9; else if (e->mod & MOD_CTRL) { if (s == 0x33) e->ch = ','; else if (s == 0x35) e->ch = '/'; else if (e->ch >= 1 && e->ch <= 26 && s != 0x1C && s != 0x72 && s != 0x0E && s != 0x0F) e->ch += 64; } } return E_KEY; }
u8 m_waiting(void) { return qin != qout || keys(); }
u32 m_200(void) { return M32(0x4BA); }
void m_vsync(void) { u32 f = M32(0x462); while (M32(0x462) == f) ; }
/* TOS's 200 Hz count and the timer that makes it: 192 steps of 64/2457600 s */
u32 m_time(void) { u32 a, b; u8 d; do { a = M32(0x4BA); d = M8(0xFFFA23); b = M32(0x4BA); } while (a != b); return a * 192 + (192 - d); }
u32 m_ms(u32 t) { return t * 10 / 384; }
s32 m_load(const char *name, void *to, u32 max) { s32 h = GEMDOS(0x3D, L(name), 0), n; if (h < 0) return -1; n = GEMDOS(0x3F, (u16)h, L(max), L(to)); GEMDOS(0x3E, (u16)h); return n; }
s32 m_save(const char *name, const void *from, u32 n) { s32 h = GEMDOS(0x3C, L(name), 0), r; if (h < 0) return -1; r = GEMDOS(0x40, (u16)h, L(n), L(from)); GEMDOS(0x3E, (u16)h); return r; }
void *m_alloc(u32 n, u8 chip) { s32 p; (void)chip; p = GEMDOS(0x48, L(n)); return p > 0 ? (void *)p : 0; }
u32 m_free(void) { return GEMDOS(0x48, L(-1)); }
void m_release(void *p) { if (p) GEMDOS(0x49, L(p)); }
/* a file beside the program, or in the root: from the AUTO folder TOS starts a program with the root as its place */
static s32 opened_(const char *name) { s32 h = GEMDOS(0x3D, L(name), 0); if (h < 0) { char b[20]; u8 i; b[0] = '\\'; for (i = 0; i < 18 && name[i]; i++) b[i + 1] = name[i]; b[i + 1] = 0; h = GEMDOS(0x3D, L(b), 0); } return h; }
s32 m_size(const char *name) { s32 h = opened_(name), n; if (h < 0) return -1; n = GEMDOS(0x42, L(0), (u16)h, 2); GEMDOS(0x3E, (u16)h); return n; }
#define PIECE 16384UL
s32 m_loadp(const char *name, void *to, u32 max, void (*step)(u32)) { s32 h = opened_(name), n = 0, r; if (h < 0) return -1; do { u32 k = max - n > PIECE ? PIECE : max - n; r = k ? GEMDOS(0x3F, (u16)h, L(k), L((u8 *)to + n)) : 0; if (r < 0) { n = -1; break; } n += r; if (step) step(n); } while (r); GEMDOS(0x3E, (u16)h); return n; }
s32 m_openp(const char *name) { return opened_(name); } s32 m_readp(s32 h, void *to, u32 n) { return GEMDOS(0x3F, (u16)h, L(n), L(to)); } void m_closep(s32 h) { GEMDOS(0x3E, (u16)h); }
u8 m_hard(void) { return (u16)GEMDOS(0x19) >= 2; }
