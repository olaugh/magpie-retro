# patch.py SRC.c OUT.c: common/'s panel.c and hint.c for a machine that draws whole words instead of pixels, and that has a panel between the Super NES's and the Genesis's in width. Each text must be there exactly once
import sys
s = open(sys.argv[1]).read(); n = sys.argv[1].split('/')[-1]
def sub(a, b, k=1):
    global s
    if s.count(a) != k: sys.exit('%s: %d times: %s' % (n, s.count(a), a))
    s = s.replace(a, b)
def cut(a, b, new):
    global s
    i = s.find(a); j = s.find(b, i)
    if i < 0 or j < 0 or s.count(a) != 1: sys.exit('%s: not there: %s' % (n, a))
    s = s[:i] + new + s[j:]
if n == 'panel.c':
    sub('#include "screen.h"\n', '#include "screen.h"\n#include "neo.h"\n#define TABW 0      /* a play and its numbers on one row in the review */\n')
    cut('static u16 text(u16 x', '/* text squeezed', '#define text n_text\n')
    sub('if (!lv) { text(right ? x + room - n : x, y, t, c); return n; } if (right && n < room) x += room - n; h = lv == 2 ? 6 : FONTH; if (lv == 2 && FONTH == 8) y++;', 'if (!lv) { text(right ? x + room - n : x, y, t, c); return n; } if (right && n < room) x += room - n; if (lv == 2) y++; n_packed(x, y, t, lv, c); return n;')
    cut('  n = 0; while (*t) { f = glyph(', 'static char words[32]', '}\n')
    # the clock: words, and in sprites of its own, as it changes each second
    sub('if (G.left[who] < 60) c = T_BAD; for (i = 0; i < ln; i++) { a = line[i]; if (a == \':\' && ADV == 4) x--; g_bits(x, y, FONT + GLYPH(a - 32), FONTH, c); x += a == \':\' && ADV == 4 ? 3 : ADV; } }', 'if (G.left[who] < 60) c = T_BAD; text(x, y, line, c); }')
    sub('u16 x = PANX; if (!clocked()) return;', 'u16 x = PANX; Zone *o = z_begin(&zclock); if (!clocked()) { z_end(o); return; }')
    sub('x = PANX + PAD + 9 * ADV; g_fill(x, y + 1, 7 * ADV, SCOREH - 4, on ? T_SEL : T_PANEL);', 'x = PANX + PAD + 8 * ADV;')
    sub('g_fill(x, y, PANW / 2, FONTH + 1, on ? T_SEL : T_PANEL); g_fill(x, y, 1, FONTH + 1, p ? T_P2 : T_P1); clock1(who, x + 2, y + 1, on ? T_TEXT : T_MUTED); x += PANW / 2; } } }', 'g_fill(x, y, SEENW / 2, FONTH + 1, on ? T_SEL : T_PANEL); g_fill(x, y, 1, FONTH + 1, p ? T_P2 : T_P1); clock1(who, x + 3, y + 1, on ? T_TEXT : T_MUTED); x += SEENW / 2; } } z_end(o); }')
    sub('if (clocked()) { v_clocks(); if (!WIDE) y += FONTH + 2; }', 'v_clocks(); if (clocked() && !WIDE) y += FONTH + 2;')
    sub('void v_side(void) FAR { clear(0, PANH, T_PANEL);', 'void v_side(void) FAR { Zone *o = z_begin(&zpanel);'); sub('else if (side == P_MOVES) moves(); else menu(); }', 'else if (side == P_MOVES) moves(); else menu(); if (side == P_TITLE) v_clocks(); z_end(o); }')
    sub('static u16 packed(', 'u16 packed('); # neo.c's v_msg
    # the review's head in one row, so that the fifth play has room: TURN 2/21 20 ITERS, from turn 10 on and 100 samples TURN 12 100 ITERS
    sub('s_start(); s_str("TURN "); s_num(at + 1, 0); s_str(WIDE ? " OF " : "/"); s_num(G.n, 0); row(line, WIDE ? T_AMBER : who); s_start(); if (WIDE) s_str(whose(at) == you ? "YOU" : "MAGPIE"); if (simmed) { if (WIDE) s_to(COLS - 10); s_num(sim.n, WIDE ? 4 : 0); s_str(sim.n == 1 ? " ITER" : " ITERS"); } if (ln) row(line, who); rule();',
        's_start(); if (simmed) { s_num(sim.n, 0); s_str(sim.n == 1 ? " ITER" : " ITERS"); } { u8 l = ln, two = COLS < 19 && l; s_start(); s_str("TURN "); s_num(at + 1, 0); if (two || ln + l + 4 <= COLS) { s_ch(\'/\'); s_num(G.n, 0); } if (two) { row(line, who); s_start(); } else if (l) s_to(COLS - l); if (l) { s_num(sim.n, 0); s_str(sim.n == 1 ? " ITER" : " ITERS"); } } row(line, who); rule();')
    # the review's table: two rows for a play
    i = s.index('static void sim_line('); j = s.index('void v_side('); t = s[i:j]; k = 'if (g) { if (!WIDE) {'; assert t.count(k) == 1; t = t.replace(k, 'if (g) { if (COLS < 19) {').replace('WIDE', 'TABW'); s = s[:i] + t + s[j:]
    sub('PANW - PAD', 'SEENW - PAD', 3)
elif n == 'hint.c':
    sub('#include "screen.h"\n', '#include "screen.h"\n#include "neo.h"\n')
    cut('static void put(u16 x', 'void v_hint(', 'static void put(u16 x, u8 y, const char *s) { static char w[8]; u8 i = 0; while (*s && *s != \' \') w[i++] = *s++; w[i] = 0; x = n_text(x, y, w, T_AMBER); n_text(x, y, s, T_MUTED); }\n')
    sub('g_fill(PANX, msgend, PANW, 224 - msgend, T_BG); y = WIDE ? 206 : 197; if (y < msgend) y = msgend;', 'Zone *o = z_begin(&zhint);')
    i = s.index('  if (WIDE) { if (y < 217)')
    s = s[:i] + '''#if LAYOUT == 1  /* four rows under the message */
  y = 187; if (a) { put(PANX + PAD, y, a); y += 9; } if (b) { put(PANX + PAD, y, b); y += 9; } if (c) { put(PANX + PAD, y, c); y += 9; } if (s) put(PANX + PAD, y, s);
#else           /* two and two: beside the rack, and under the panel */
  y = 205; if (a) put(222, y, a); if (b) put(222, y + 9, b); if (c) put(165, y, c); if (s) put(165, y + 9, s);
#endif
  z_end(o); }
'''
elif n == 'app.c':
    sub('T("MARK TILES TO EXCHANGE, THEN START", "MARK TILES, THEN START")', '"MARK TILES, THEN START"')        # three lines would run into the hints
    sub('static u8 menu(const char *title', 'u8 card_ok(void); u8 sv_lost(void); u8 menu(const char *title')
    sub('if (k == 0) break; if (k == 1) level =', 'if (k == 0) { if (!card_ok()) { msel = o; continue; } break; } if (k == 1) level =')
    sub('s_play(&pv, 18); s_str("  ");', 's_play(&pv, 25); s_str("  ");')     # v_msg squeezes what is long
    sub('s_str("YOUR TURN"); v_msg(line, 1);', 's_str("YOUR TURN"); if (sv_lost()) s_str(". GAME NOT SAVED"); v_msg(line, 1);')
elif n == 'keep.c': sub('u8 v_saved(void) FAR { return', 'void save_home(void); u8 v_saved(void) FAR { save_home(); return')
open(sys.argv[2], 'w').write('/* made by tools/patch.py from common/%s: do not edit */\n' % n + s)
