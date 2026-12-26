/* The Atari ST: finds the monitor, opens the screen for it, starts the game */
#include "desk.h"
u8 screenmode; u8 save_game(void);     /* 0 the monochrome monitor; 1 640x200 in 4 colors, 2 320x200 in 16 */
u8 scr_open(u8 mode) { u8 l; if (!m_open(mode, 0)) return 0; screenmode = mode; l = mode == S_HIGH ? L_HIGH : mode == S_MED ? m_hz == 60 ? L_MED60 : L_MED50 : m_hz == 60 ? L_LOW60 : L_LOW50; d_begin(l, light); return 1; }
int main(void) { u8 m; t_init(); if (!m_init()) return 1; t_str("start, free "); t_num(m_free()); t_nl(); save_read(); save_game(); m = m_modes() >> S_HIGH & 1 ? S_HIGH : screenmode == S_LOW ? S_LOW : S_MED; if (!scr_open(m)) { m_exit(); return 1; } t_str("screen "); t_num(m); t_str(" hz "); t_num(m_hz); t_nl(); desk(lex); m_exit(); t_str("bye"); t_nl(); t_end(); return 0; }
