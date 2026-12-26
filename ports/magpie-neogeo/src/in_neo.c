/* The pad's buttons as events, from magpie-jaguar/jag/in_jag.c. The frame interrupt keeps every change (neo.c), so none is missed while the engine works; in_get() then gives each its meaning by what is on the screen */
#include "app.h"
#include "input.h"
#include "../screen/vid.h"
#include "pad.h"
u8 in_mouse; s16 mx, my; extern u8 myturn, choosing;
#define DIRS (B_UP | B_DOWN | B_LEFT | B_RIGHT)
void in_start(u8 m) { (void)m; } void in_end(void) { } void in_screen(u16 w, u16 h) { (void)w; (void)h; }
static Event q[8]; static u8 qa, qn; void in_push(const Event *e) { if (qn < 8) q[(qa + qn++) & 7] = *e; }
static u16 now; static u32 next; static u8 dirs, held_b;      /* now: the buttons as they were last looked at; next: when a direction repeats, ms; held_b: B is held */
#define MYTURN (side == P_HIST && myturn && viewn == 255)
#define BACKTURN (side == P_HIST && viewn != 255)      /* an earlier turn is looked at during the game */
/* what a button means where the game is; 0 nothing. With CTRL as the PC's keys are */
static u8 mean(u16 b, u8 *mods) { u8 laying = MYTURN && !choosing, looks = watching && side == P_HIST && !BACKTURN, done_ = side == P_SUM && phase == 2; *mods = 0;
#define CTRL(k) { *mods = MOD_CTRL; return k; }
  switch (b) { case B_UP: return KEY_UP; case B_DOWN: return KEY_DOWN;
    case B_LEFT: case B_RIGHT: if (BACKTURN) return b == B_LEFT ? KEY_PREV : KEY_NEXT; if (watching && done_) return KEY_TAB; if (looks && b == B_LEFT) CTRL('b') return b == B_LEFT ? KEY_LEFT : KEY_RIGHT;
    case B_A: if (laying) return KEY_LAY; if (choosing && side == P_HIST) return ' '; if (side == P_MOVES && G.t[at].rank) CTRL('m') return KEY_ENTER;
    case B_B: return KEY_ESC;
    case B_C: if (side == P_MOVES) CTRL(G.t[at].bag ? 'h' : 'e') if (done_) CTRL('m') if (looks) return ' '; if (choosing && side == P_HIST) return KEY_ENTER; if (laying) return np ? KEY_ENTER : KEY_TAB; return side == P_SUM && !phase ? KEY_ENTER : 0;
    case B_D: case B_START: return side == P_LETTERS ? 0 : side == P_TITLE || side == P_PAUSE || choosing || (side == P_SUM && !phase) ? KEY_ENTER : KEY_F10;
    case B_SELECT: return MYTURN || side == P_UNSEEN ? KEY_UNSEEN : 0; }
  return 0; }
static u8 key(Event *e, u8 k, u8 m) { if (!k) return 0; e->type = IN_KEY; e->key = k; e->mods = m; e->x = e->y = 0; return 1; }
/* a change that waits: only a button that goes down ends a search */
static u16 ahead; static u8 waits;
u8 in_ready(void) { if (qn) return 1; while (!waits && pad_next(&ahead)) { if (ahead & ~now) waits = 1; else now = ahead; } return waits; }
static u8 change(u16 *b) { if (waits) { *b = ahead; waits = 0; return 1; } return pad_next(b); }
u8 in_get(Event *e) { u16 b, n; u32 t = now_ms(); u8 m, k; if (qn) { *e = q[qa]; qa = (qa + 1) & 7; qn--; return 1; }
  while (change(&b)) { n = b & ~now; now = b; dirs = 0; if (n & DIRS) { dirs = 1; next = t + 280; } if (n & B_B) held_b = 1; if (!(b & B_B)) held_b = 0;
    for (; n; n &= n - 1) if ((k = mean(n & -n, &m)) != 0) { Event v; key(&v, k, m); in_push(&v); } if (qn) { *e = q[qa]; qa = (qa + 1) & 7; qn--; return 1; } }
  if (dirs && (now & DIRS) && (s32)(t - next) >= 0) { next = t + 75; if ((k = mean(now & DIRS & -(now & DIRS), &m)) != 0) return key(e, k, m); }
  if (held_b && np && MYTURN && !choosing) { static u32 since; if (held_b == 1) { since = t; held_b = 2; } if (held_b == 2 && t - since > 500) { held_b = 3; return key(e, KEY_CLEAR, 0); } }
  return 0; }
u8 in_decode(u16 c, u8 s, Event *e) { return 0; }
