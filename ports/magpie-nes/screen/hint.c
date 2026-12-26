/* What the buttons do just now: under the message, right of the rack. common/hint.c with this pad's names and room for whole words */
#include "nes.h"
extern volatile u8 asking; extern u8 np; u8 hintstale = 1, msgend, inopt;
/* the button, then what it does in the quiet color */
static void put(u8 x, u8 y, const char *s) { static char w[12]; u8 i = 0; while (*s && *s != ' ') w[i++] = *s++; w[i] = 0; x = txt(x, y, w, X_TEXT); if (*s) txt(x + 2, y, s + 1, X_QUIET); }
void v_hint(void) { static const char *old[4]; const char *a = 0, *b = 0, *c = 0, *s = 0; u8 i, left = 0; for (i = 0; i < 7; i++) if (slot[i] != 255 && !slotused[i]) left = 1;
  if (asking) { a = "A CHOOSE"; b = "B CANCEL"; c = "L/R LETTER"; }
  else if (side == P_TITLE || side == P_MENU) { a = "A CHOOSE"; if (side == P_MENU || inopt) b = "B BACK"; }
  else if (side == P_UNSEEN) a = "A BACK";
  else if (side == P_MOVES) { b = "B BACK"; c = "L/R TURN"; if (at < G.n) { if (G.t[at].rank) { a = "A SIMULATE"; s = "U/D PLAY"; } else a = "A ANALYZE"; } }
  else if (side == P_SUM) { if (phase == 2) { a = "A SEE IT"; c = "U/D TURN"; s = "START NEW"; } }
  else if (focus == F_SWAP) { a = slotused[sel] ? "A UNMARK" : "A MARK"; b = "B CANCEL"; s = "START DONE"; }
  else if (focus == F_BAG) { a = "A UNSEEN"; b = "B BACK"; }
  else if (focus == F_BOARD || focus == F_RACK) { s = np ? "START PLAY" : "START MENU"; if (np) b = "B UNDO"; if (focus == F_RACK) { if (look(cur)) a = "A BOARD"; else if (left) a = "A PLACE"; if (!np) b = "B BOARD"; if (left) c = "SEL SHUFFLE"; } else { if (!let[0][cur]) { look(cur); a = kind == Q_PEND ? "A TAKE UP" : left ? "A TILE" : 0; } c = "SEL TURN"; } }
  if (busyv && (side == P_HIST || side == P_MOVES)) { b = side == P_MOVES && G.t[at].rank ? "B STOP" : 0; a = c = s = 0; }       /* the machine's turn, or a turn analyzed: no button does anything; a simulation can be stopped */
  if (!hintstale && a == old[0] && b == old[1] && c == old[2] && s == old[3]) return; hintstale = 0; old[0] = a; old[1] = b; old[2] = c; old[3] = s;
  g_fill(HINTX, RACKY + 1, 108, 18, X_PAGE); if (a) put(HINTX, RACKY + 1, a); if (b) put(HINTX + 54, RACKY + 1, b); if (c) put(HINTX, RACKY + 10, c); if (s) put(HINTX + 54, RACKY + 10, s); if (busyv) flush(); }
