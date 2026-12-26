/* the picture (hw.s) and the two layouts tried (screen.c) */
#ifndef VIDEO_H
#define VIDEO_H
#include "engine.h"
extern u8 rowlo[28], rowhi[28];
void vdc_reg(u8 r, u16 v), vce_set(u8 v), vce_col(u16 n, u16 grb), g_fillr(void), g_bitsr(void); u8 pad_now(void);
#define g_ax (*(volatile u16 *)0x2050)
#define g_ay (*(volatile u8 *)0x2052)
#define g_aw (*(volatile u16 *)0x2053)
#define g_ah (*(volatile u8 *)0x2055)
#define g_ac (*(volatile u8 *)0x2056)
#define g_ap (*(const u8 *volatile *)0x2057)
#define g_fill(x, y, w, h, c) (g_ax = (x), g_ay = (y), g_aw = (w), g_ah = (h), g_ac = (c), g_fillr())
#define g_bits(x, y, p, h, c) (g_ax = (x), g_ay = (y), g_ap = (p), g_ah = (h), g_ac = (c), g_bitsr())
#define held (*(volatile u8 *)0x2097)
/* colors left of panx: the board's, palette 0 */
enum { C_PAGE, C_EMPTY, C_GRID, C_TW, C_DW, C_TL, C_DL, C_LAB, C_FACE, C_INK, C_LAST, C_PEND, C_RED, C_COORD, C_GOOD, C_CUR };
/* and from panx on: palette 1 */
enum { P_PAGE, P_TEXT, P_QUIET, P_LINE, P_SEL, P_GOOD, P_AMBER, P_ORANGE, P_BAD, P_ME, P_IT };
typedef struct { u16 w; u8 bx, by, sw, sh, panx, rackx, racky, rw, rh, msgx, msgy, rowh; const u8 *tl; u8 tlh, tlx, ptx, pty; const u8 *lab; u8 labt, labl, laby; const u8 *tx, *txw; u8 px0, px1; const u8 *nx, *nxw; } Layout;    /* bx, by: the first square; panx a multiple of 8; px0 .. px1: words in the panel, from panx */
extern const Layout layouts[3]; extern const Layout *L; extern u8 light;
void v_init(u8 which); void v_theme(void); u16 v_text(u16 x, u8 y, const char *s, u8 c); u16 v_wid(const char *s); void v_right(u16 x, u8 y, const char *s, u8 c);
u16 v_fig(u16 x, u8 y, const char *s, u8 c), v_figw(const char *s); void v_figr(u16 x, u8 y, const char *s, u8 c);        /* the same for figures and % + - . : ; (; the 1 of 10 to 15 in a coordinate) */
extern u8 busy; extern u16 pulse[4];    /* the interrupt lets the message under the board glow while busy: a color only, so it goes on during a search */
#define Q_PLAIN 0
#define Q_LASTP 1
#define Q_PENDP 2
#define Q_SIMP 3        /* a simulation tries it */
void v_square(u8 r, u8 c, u8 t, u8 kind, u8 arrow); void v_coords(void); void v_racktile(u8 i, u8 t, u8 mark);
#endif
