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
/* what can be done, by state: A, START, B and the rest, in the order in which they find room */
static const char *const does[][4] = {{0, 0, 0, 0},
#define H_ASK 1
  {"A CHOOSE", 0, "B CANCEL", "L/R LETTER"},
#define H_TITLE 2               /* and with a way back */
  {"A CHOOSE", 0, 0, 0}, {"A CHOOSE", 0, "B BACK", 0},
#define H_UNSEEN 4
  {"A BACK", 0, 0, 0},
#define H_MOVES 5               /* after the last turn; a turn analyzed; one not */
  {0, 0, "B BACK", "L/R TURN"}, {"A SIM", "U/D PLAY", "B BACK", "L/R TURN"}, {"A ANALYZE", 0, "B BACK", "L/R TURN"},
#define H_SUM 8                 /* and of MAGPIE against itself */
  {"A SEE IT", "START NEW", 0, 0}, {"A SEE IT", "START NEW", 0, "L/R SIDE"},
#define H_SWAP 10               /* and on a tile that is marked */
  {"A MARK", "START DONE", "B CANCEL", 0}, {"A UNMARK", "START DONE", "B CANCEL", 0},
#define H_BAG 12
  {"A UNSEEN", 0, "B BACK", 0},
#define H_RACK 13               /* and with tiles laid */
  {"A PLACE", "START MENU", "B BOARD", MIX}, {"A PLACE", "START PLAY", "B UNDO", MIX},
#define H_BOARD 15              /* on a tile played, an open square, a tile just laid; then the same with tiles laid */
  {0, "START MENU", 0, CN " TURN"}, {"A TILE", "START MENU", 0, CN " TURN"}, {0, 0, 0, 0}, {0, "START PLAY", "B UNDO", CN " TURN"}, {"A TILE", "START PLAY", "B UNDO", CN " TURN"}, {"A TAKE UP", "START PLAY", "B UNDO", CN " TURN"},
#define H_WATCH 21              /* going on, waiting, step by step */
  {"A PAUSE", "START MENU", "B STEP", "L/R PACE"}, {"A GO ON", "START MENU", "B STEP", "L/R PACE"}, {"A STEP", "START MENU", 0, "L/R PACE"}};
void v_hint(void) FAR { static u8 old; const char *const *d; u8 y, i, h = 0, laid = np != 0;
  if (asking) h = H_ASK;
  else if (side == P_TITLE || side == P_MENU) h = H_TITLE + (side == P_MENU || inopt);
  else if (side == P_UNSEEN) h = H_UNSEEN;
  else if (side == P_MOVES) h = at >= G.n ? H_MOVES : G.t[at].rank ? H_MOVES + 1 : H_MOVES + 2;
  else if (side == P_SUM) { if (phase == 2) h = H_SUM + (WATCHED != 0); }
  else if (focus == F_SWAP) h = H_SWAP + (slotused[sel] != 0);
  else if (focus == F_BAG) h = H_BAG;
  else if (focus == F_RACK) h = H_RACK + laid;
  else if (focus == F_BOARD) { h = H_BOARD; if (laid) h += 3; if (!let[0][cur]) { h++; look(cur); if (kind == Q_PEND) h++; } }
  else if (WATCHED && !G.over) h = H_WATCH + (halt ? 1 + (pace == 3) : 0);
  if (!hintstale && h == old) return; hintstale = 0; old = h; d = does[h];
#ifdef CONSOLE_GB
  y = msgend ? 129 : 121; g_fill(PANX, msgend ? 129 : 120, PANW, msgend ? 15 : 24, T_BG); if (!msgend && !d[0] && !d[2]) return;
#else
  g_fill(PANX, msgend, PANW, 224 - msgend, T_BG); y = WIDE ? 206 : 197; if (y < msgend) y = msgend;
#endif
  if (WIDE) { static const u8 where[4] = {0, 2, 3, 1}; for (i = 0; i < 4 && y < 217; i++) { const char *t = d[where[i]]; if (t) put(PANX + (i & 1 ? 63 : 3), y, t); if (i & 1) y += 9; } }
  else { for (i = 0; i < 4; i++) { const char *t = d[i]; if (t && y < (SCRW == 160 ? 139 : 217)) { put(PANX + (SCRW == 160 ? 1 : 3), y, t); y += SCRW == 160 ? 8 : 9; } } } }
