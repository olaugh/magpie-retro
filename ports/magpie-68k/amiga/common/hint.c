/* What the buttons do just now, at the bottom right under the message. In a bank of its own on the Game Boy, so its words are here. */
#include "app.h"
#include "big.h"
#include "screen.h"
extern const u8 FONT[]; extern volatile u8 asking;
#ifdef CONSOLE_GB
#pragma bank 5
#define CN "SEL"
#define MIX "SEL MIX"
#else
#if defined(CONSOLE_SNES) || defined(NARROW)
#define CN "X"
#else
#define CN "C"
#endif
#define MIX CN " SHUFFLE"
#endif
u8 hintstale = 1, msgend, inopt; extern u8 np;
/* the button in amber, what it does in grey */
static void put(u16 x, u8 y, const char *s) { u8 c = T_AMBER; for (; *s; s++, x += ADV) { if (*s == ' ') c = T_MUTED; else g_bits(x, y, FONT + GLYPH(*s - 32), FONTH, c); } }
void v_hint(void) FAR { static const char *old[4]; const char *a = 0, *b = 0, *c = 0, *s = 0; u8 y;
  if (asking) { a = "A CHOOSE"; b = "B CANCEL"; c = "L/R LETTER"; }
  else if (side == P_TITLE || side == P_MENU) { a = "A CHOOSE"; if (side == P_MENU || inopt) b = "B BACK"; }
  else if (side == P_UNSEEN) a = "A BACK";
  else if (side == P_MOVES) { b = "B BACK"; c = "L/R TURN"; if (at < G.n) { if (G.t[at].rank) { a = "A SIM"; s = "U/D PLAY"; } else a = "A ANALYZE"; } }
  else if (side == P_SUM) { if (phase == 2) { a = "A SEE IT"; s = "START NEW"; } }
  else if (focus == F_SWAP) { a = slotused[sel] ? "A UNMARK" : "A MARK"; b = "B CANCEL"; s = "START DONE"; }
  else if (focus == F_BAG) { a = "A UNSEEN"; b = "B BACK"; }
  else if (focus == F_BOARD || focus == F_RACK) { s = np ? "START PLAY" : "START MENU"; if (np) b = "B UNDO"; if (focus == F_RACK) { a = "A PLACE"; if (!np) b = "B BOARD"; c = MIX; } else { if (!let[0][cur]) { look(cur); a = kind == Q_PEND ? "A TAKE UP" : "A TILE"; } c = CN " TURN"; } }
  if (!hintstale && a == old[0] && b == old[1] && c == old[2] && s == old[3]) return; hintstale = 0; old[0] = a; old[1] = b; old[2] = c; old[3] = s;
#ifdef CONSOLE_GB
  y = msgend ? 129 : 121; g_fill(PANX, msgend ? 129 : 120, PANW, msgend ? 15 : 24, T_BG); if (!msgend && !a && !b) return;
#else
  g_fill(PANX, msgend, PANW, 224 - msgend, T_BG); y = WIDE ? 206 : 197; if (y < msgend) y = msgend;
#endif
  if (WIDE) { if (y < 217) { if (a) put(PANX + 3, y, a); if (b) put(PANX + 63, y, b); y += 9; } if (y < 217) { if (c) put(PANX + 3, y, c); if (s) put(PANX + 63, y, s); } }
  else { u8 i; for (i = 0; i < 4; i++) { const char *t = i == 0 ? a : i == 1 ? s : i == 2 ? b : c; if (t && y < (SCRW == 160 ? 139 : 217)) { put(PANX + (SCRW == 160 ? 1 : 3), y, t); y += SCRW == 160 ? 8 : 9; } } } }
