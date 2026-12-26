/* The proof for each machine: a picture on every screen, a key, the mouse, 500 KB from the disk, times, random drawings against the host's reference, a clean end */
#include "mach.h"
#include "draw.h"
void demo(void); extern u8 demo_scene; void rnd_run(u32 s, u16 n); u32 rnd_surf(Surf *s, u8 *mem, u8 kind); u32 rnd_crc(const u8 *p, u32 n);
static void word(const char *s, s32 n) { t_str(s); t_str(" "); t_num(n); }
static void where(void) { u8 p; t_nl(); for (p = 0; p < scr.planes; p++) { t_str("$pl"); t_num(p); t_str(" "); t_hex((u32)scr.pl[p]); t_nl(); } }
/* edges, bars of every color, letters at each of 16 places, big letters */
static void card(const char *name) { u16 i, w = scr.w, h = scr.h, n = 1 << scr.planes, y; const Layout *l = lay; Ink k; k.solid = 1;
  for (i = 0; i < n; i++) { u8 r, p; for (r = 0; r < 4; r++) for (p = 0; p < 4; p++) k.p[r][p] = i >> (scr.planes == 2 ? p & 1 : p) & 1 ? 0xFFFF : 0; pix_fill(i * (w / n), 0, w / n, h / 5, &k); }
  { const Ink *t = &inks[16 + 3]; pix_fill(0, 0, w, 1, t); pix_fill(0, h - 1, w, 1, t); pix_fill(0, 0, 1, h, t); pix_fill(w - 1, 0, 1, h, t);
    for (i = 0; i < 16; i++) pix_fill(8 + i * (w / 16), h / 5 + 2, i + 1, 4, t);
    y = h / 5 + 8; for (i = 0; i < 16 && y + l->fh < h / 2 + l->fh; i += 3, y += l->fh + 1) { const char *s = "THE QUICK BROWN FOX 0123456789"; u16 x = 4 + i; for (; *s; s++, x += l->adv) pix_glyph(x, y, l->text->bits + (*s - 32) * l->text->size, l->text->stride, l->text->w, l->text->h, t, 0); }
    for (i = 0; i < 26; i++) { u16 x = 4 + (i % 13) * (l->rack->w + 3); pix_glyph(x, y + 2 + (i / 13) * (l->rack->h + 2), l->rack->bits + (i + 1) * l->rack->size, l->rack->stride, l->rack->w, l->rack->h, t, 0); }
    y += 6 + 2 * (l->rack->h + 2); for (i = 0; name[i]; i++) if (name[i] >= ' ') pix_glyph(4 + i * l->adv, y, l->text->bits + (name[i] - 32) * l->text->size, l->text->stride, l->text->w, l->text->h, t, 0);
    for (i = 0; i < 48 && i * 13 + 12 < w; i++) pix_fill(i * 13 + 2, h - 3 * l->fh, 12, 2 * l->fh, &inks[i]); } }
static void wait(const char *s) { Event e; t_str(s); t_nl(); for (;;) { if (!m_event(&e)) continue; if (e.type == E_KEY) { word("key", e.ch); t_nl(); return; } if (e.type == E_DOWN || e.type == E_UP) { word(e.type == E_DOWN ? "down" : "up", e.b); word(" at", e.x); word("", e.y); t_nl(); if (e.type == E_DOWN) { u8 i = d_hit(e.x, e.y); word("hit", i); t_nl(); if (i < 225) d_square(i / 15, i % 15, 26, 3, 0, 0); } } } }
/* clocks of one call, by many. CPU clocks: ST 8021247, Amiga 7093790 (7159090) a second */
static volatile u32 spin; void spinner(u16 n);
#define TIME(name, n, what) { u32 t0 = m_time(), t1; u16 q_; for (q_ = 0; q_ < (n); q_++) { what; } t1 = m_time() - t0; t_str(name); t_str(": "); t_num((s32)((t1 * (m_amiga ? 454UL : 209UL)) / (n))); t_str(" clocks"); t_nl(); }
static void times(void) { const Layout *l = lay; u16 px = l->panx; m_vsync();
  TIME("whole screen", 8, pix_fill(0, 0, scr.w, scr.h, &inks[0])) TIME("fill 100x10 at 3", 64, pix_fill(3, 20, 100, 10, &inks[16 + 3])) TIME("a panel letter", 256, g_char(px + 8, 40, l->text, 'R', 3)) TIME("a line of 24 letters", 32, g_text(px, 60, "AABDEEIIOORTUVWXYZ012345", 3))
  TIME("a tile", 64, d_square(7, 7, 18, 1, 0, 0)) TIME("a premium square", 64, d_square(7, 8, 0, 0, 3, 0)) TIME("a rack tile", 64, d_rack(3, 23, 0)) TIME("the board", 1, { u8 i; for (i = 0; i < 225; i++) d_square(i / 15, i % 15, i & 1 ? 1 + i % 26 : 0, 1, i % 5, 0); }) }
int main(void) { u8 m, *big; s32 n; u32 t; static const char *const nm[5] = {"high", "med", "low", "hires", "lace"}; static const u8 lp[5] = {L_HIGH, L_MED50, L_LOW50, L_PAL, L_PALACE};
  t_init(); if (!m_init()) return 20; word("hello, free", m_free()); word(" hz", m_hz); t_nl();
  for (m = 0; m < 5; m++) if (m_modes() >> m & 1) { u8 l = lp[m], pl; if (!m_open(m, 0)) { t_str("NO SCREEN "); t_str(nm[m]); t_nl(); continue; } if (m && m_hz == 60) l++;
      d_begin(l, 0); card(lay->name); t_str("screen "); t_str(nm[m]); word(" w", scr.w); word(" h", scr.h); word(" planes", scr.planes); word(" hz", m_hz); where(); wait("ready"); demo(); wait("ready"); times();
      if (scr.planes == 2 || scr.planes == 4 || scr.planes == 1) { d_begin(l, 1); demo_scene = 1; demo(); demo_scene = 0; wait("ready"); }
      if (m_amiga) for (pl = 2; pl; pl--) { m_open(m, pl); d_begin(l, 0); demo_scene = pl == 2 ? 2 : 0; demo(); demo_scene = 0; t_str("planes"); word("", pl); where(); wait("ready"); if (pl == 2) times(); }
      if (m_amiga && m == S_HIRES) for (pl = 1; pl <= 4; pl++) { static u8 chip[8]; m_open(m, pl); (void)chip; m_vsync(); t = m_time(); spinner(20000); t = m_time() - t; word("planes", pl); word(": 20000 rounds in lines", t); t_nl(); } }
  m_close(); t_str("closed"); t_nl();
  { u8 *a = m_alloc(21000, 0); if (a) { u8 k, i; for (k = 0; k < 4; k++) for (i = 0; i < 2; i++) { Surf s; const Surf *o = dst; u32 u = rnd_surf(&s, a, k), j; u8 ok = 1; for (j = 0; j < u; j++) a[j] = j < 64 || j >= u - 64 ? 0xA5 : 0; scr = s; vid.bpp = s.planes; d_theme(i); dst = &s; rnd_run(12345 + k * 100 + i, 1500); dst = o; for (j = 0; j < 64; j++) if (a[j] != 0xA5 || a[u - 1 - j] != 0xA5) ok = 0; word("kind", k); word(" light", i); t_str(" crc "); t_hex(rnd_crc(a, u)); t_str(ok ? "" : " GUARD BROKEN"); t_nl(); } } }
  big = m_alloc(500000, 0); word("room", big != 0); t_nl(); if (big) { t = m_time(); n = m_load("BIG.DAT", big, 500000); t = m_time() - t; word("loaded", n); word(" in ms", m_ms(t)); if (n > 0) { t_str(" crc "); t_hex(rnd_crc(big, n)); } t_nl(); }
  n = m_save("OUT.TXT", "saved\n", 6); word("saved", n); t_nl();
  m_exit(); t_str("bye"); t_nl(); for (t = 0; t < 60000; t++) spin++; t_end(); return 0; }
