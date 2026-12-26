/* The GameCube's buttons as events. sys.c asks the pad at every picture, by interrupt, and keeps every change of its buttons, so none is missed while the engine works; in_get() then gives each its meaning
   by what is on the screen. See DESIGN.md, Controls */
#include "hw.h"
#include "app.h"
#include "input.h"
#include "../screen/vid.h"
#include "pad.h"
u8 in_mouse; s16 mx, my; u8 chord; extern u8 myturn, choosing;
#define DIRS (B_UP | B_DOWN | B_LEFT | B_RIGHT)
void in_start(u8 m) { (void)m; } void in_end(void) { } void in_screen(u16 w, u16 h) { (void)w; (void)h; }
static Event q[8]; static u8 qa, qn; void in_push(const Event *e) { if (qn < 8) q[(qa + qn++) & 7] = *e; }
static u16 now; static u32 next; static u8 dirs, held_b;      /* now: the buttons as they were last looked at; next: when a direction repeats, ms; held_b: B is held, and not as one of the seven */
#define MYTURN (side == P_HIST && myturn && viewn == 255)
#define INREVIEW (side == P_MOVES)
#define BACKTURN (side == P_HIST && viewn != 255)      /* an earlier turn is looked at during the game */
/* what a button means where the game is; 0 nothing */
static u8 mean(u16 b, u8 *mods) { u8 laying = MYTURN && !choosing; *mods = 0;
  if (chord) switch (b) { case B_CL: return KEY_SLOT; case B_CU: return KEY_SLOT + 1; case B_CD: return KEY_SLOT + 2; case B_CR: return KEY_SLOT + 3; case B_B: return KEY_SLOT + 4; case B_A: return KEY_SLOT + 5; case B_X: return KEY_SLOT + 6; }
  if (thinking && (side == P_HIST || side == P_UNSEEN)) switch (b) { case B_CD: *mods = MOD_CTRL; return 'j'; case B_Z: return KEY_UNSEEN; case B_B: return KEY_ESC; case B_Y: return ' '; case B_START: return KEY_F10; default: return 0; }
  switch (b) { case B_UP: return KEY_UP; case B_DOWN: return KEY_DOWN;
    case B_LEFT: case B_RIGHT: { u8 l = b == B_LEFT; if (laying && (now & B_L) && held != 255) *mods = MOD_CTRL; if (BACKTURN) return l ? KEY_PREV : KEY_NEXT; return l ? KEY_LEFT : KEY_RIGHT; }
    case B_A: if (laying) return KEY_LAY; if (choosing && side == P_HIST) return ' '; if (INREVIEW && G.t[at].rank) { *mods = MOD_CTRL; return 'm'; } return KEY_ENTER;
    case B_B: return KEY_ESC;
    case B_Y: if (INREVIEW) { *mods = MOD_CTRL; return 'h'; } if (side == P_SUM && phase == 2) { *mods = MOD_CTRL; return 'm'; } if (watching && side == P_HIST) return ' '; return side == P_HIST ? KEY_ENTER : 0;
    case B_X: if (INREVIEW) { *mods = MOD_CTRL; return 'e'; } if (BACKTURN) return 0; if (watching && side == P_HIST) return KEY_ENTER; return laying && held == 255 ? KEY_TAB : 0;
    case B_L: if (INREVIEW || BACKTURN) return KEY_PREV; if (watching && side == P_HIST) { *mods = MOD_CTRL; return 'b'; } return laying && held == 255 ? KEY_TAB : 0;
    case B_R: return INREVIEW || BACKTURN ? KEY_NEXT : 0;
    case B_Z: if (watching && side == P_SUM) return KEY_TAB; return MYTURN || side == P_UNSEEN ? KEY_UNSEEN : 0;
    case B_CD: if (laying) { *mods = MOD_CTRL; return 'j'; } return 0;
    case B_CU: if (laying) { *mods = MOD_CTRL; return 'k'; } return 0;
    case B_CL: if (INREVIEW || BACKTURN) return KEY_PREV; if ((laying || watching) && side == P_HIST) { *mods = MOD_CTRL; return 'b'; } return 0;
    case B_CR: return INREVIEW || BACKTURN ? KEY_NEXT : 0;
    case B_START: return choosing && side == P_HIST ? KEY_ENTER : side == P_LETTERS ? 0 : side == P_TITLE ? KEY_ENTER : KEY_F10; }
  return 0; }
static u8 key(Event *e, u8 k, u8 m) { if (!k) return 0; e->type = IN_KEY; e->key = k; e->mods = m; e->x = e->y = 0; return 1; }
/* a change that waits: only a button that goes down ends a search */
static u16 ahead; static u8 waits; u8 in_ready(void) { return qn || waits || (pad_next(&ahead) && (waits = 1)); }
static u8 change(u16 *b) { if (waits) { *b = ahead; waits = 0; return 1; } return pad_next(b); }
#ifdef ROBOT
extern u8 robot_wants(void);
#endif
u8 in_get(Event *e) { u16 b, n; u32 t = now_ms(); u8 m, k; if (qn) { *e = q[qa]; qa = (qa + 1) & 7; qn--; return 1; }
#ifdef ROBOT
  if (!waits) robot_wants();
#endif
  while (change(&b)) { n = b & ~now; now = b; if (MYTURN) { chord = (b & B_R) != 0; n &= ~B_R; } else chord = 0;
    dirs = 0; if (n & DIRS) { dirs = 1; next = t + 280; } if ((n & B_B) && !chord) held_b = 1; if (!(b & B_B) || chord) held_b = 0;
    for (; n; n &= n - 1) if ((k = mean(n & -n, &m)) != 0) { Event v; key(&v, k, m); in_push(&v); } if (qn) { *e = q[qa]; qa = (qa + 1) & 7; qn--; return 1; } }
  if (!MYTURN) chord = 0;
  if (dirs && (now & DIRS) && (s32)(t - next) >= 0) { next = t + 75; if ((k = mean(now & DIRS & -(now & DIRS), &m)) != 0) return key(e, k, m); }
  if (held_b && np && MYTURN && !choosing) { static u32 since; if (held_b == 1) { since = t; held_b = 2; } if (held_b == 2 && t - since > 500) { held_b = 3; return key(e, KEY_CLEAR, 0); } }
  return 0; }
u8 in_decode(u16 c, u8 s, Event *e) { return 0; }
