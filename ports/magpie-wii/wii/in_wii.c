/* What is held, as events: up to four remotes (bt.c), each with or without a Classic Controller or a Nunchuk, a GameCube pad (sys.c), a USB keyboard (bt.c). All of them are asked by interrupt, which keeps every change of a button, so none is
   missed while the engine works; in_tick() follows the pointer once a picture, and in_get() gives each button its meaning by what is on the screen. See DESIGN.md, Controls */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "input.h"
#include "../screen/vid.h"
#include "pad.h"
#include "bt.h"
#include "t3.h"
u8 in_mouse, in_kind, in_points; s16 mx, my; u8 chord; extern u8 myturn, choosing; extern u8 conf_bar;
#define B_HOUSE 0x10000u                /* HOME: one bit more than a pad has */
#define DIRS (B_UP | B_DOWN | B_LEFT | B_RIGHT)
void in_start(u8 m) { (void)m; } void in_end(void) { } void in_screen(u16 w, u16 h) { (void)w; (void)h; }
#define NQ 32
static Event q[NQ]; static u8 qa, qn; void in_push(const Event *e) { if (qn < NQ) q[(qa + qn++) % NQ] = *e; }
static u32 now; static u32 next; static u32 dirs; static u8 held_b;      /* now: the buttons as they were last looked at, whoever's; next: when a direction repeats, ms; held_b: B is held, and not as one of the seven */
#define MYTURN (side == P_HIST && myturn && viewn == 255)
#define INREVIEW (side == P_MOVES)
#define BACKTURN (side == P_HIST && viewn != 255)      /* an earlier turn is looked at during the game */
/* what a button means where the game is; 0 nothing */
static u8 mean(u32 b, u8 *mods) { u8 laying = MYTURN && !choosing; *mods = 0;
  if (chord) switch (b) { case B_CL: return KEY_SLOT; case B_CU: return KEY_SLOT + 1; case B_CD: return KEY_SLOT + 2; case B_CR: return KEY_SLOT + 3; case B_B: return KEY_SLOT + 4; case B_A: return KEY_SLOT + 5; case B_X: return KEY_SLOT + 6; }
  if (thinking && (side == P_HIST || side == P_UNSEEN)) switch (b) { case B_CD: case B_X: *mods = MOD_CTRL; return 'j'; case B_HOUSE: return KEY_HOUSE; case B_Z: return KEY_UNSEEN; case B_B: return KEY_ESC; case B_Y: return ' '; case B_START: return KEY_F10; default: return 0; }
  switch (b) { case B_UP: return KEY_UP; case B_DOWN: return KEY_DOWN;
    case B_LEFT: case B_RIGHT: { u8 l = b == B_LEFT; if (laying && (now & B_L) && held != 255) *mods = MOD_CTRL; if (BACKTURN || INREVIEW) return l ? KEY_PREV : KEY_NEXT; if (watching && side == P_HIST && l) { *mods = MOD_CTRL; return 'b'; } return l ? KEY_LEFT : KEY_RIGHT; }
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
    case B_HOUSE: return KEY_HOUSE;
    case B_START: return choosing && side == P_HIST ? KEY_ENTER : side == P_LETTERS ? 0 : side == P_TITLE ? KEY_ENTER : KEY_F10; }
  return 0; }

u8 in_mean(u8 sign, u8 *mods) { static const u32 bit[12] = {B_START, B_A, B_B, B_X, B_Y, B_CU, B_CD, B_CL, B_CR, B_Z, B_L, B_R}; *mods = 0; return sign >= 0x10 && sign <= 0x1B ? mean(bit[sign - 0x10], mods) : 0; }
static void key(u8 k, u8 m) { Event e;
#ifdef ROBOT
  extern u32 robot_seed; if (robot_seed & 0x1000) out("key %d %d side %d now %lx", k, m, side, now);
#endif
  if (!k) return; e.type = IN_KEY; e.key = k; e.mods = m; e.x = e.y = 0; in_push(&e); }
/* somebody's buttons, in the pad's terms, have changed */
static void change(u32 b) { u32 n = b & ~now; u8 m, k; now = b; if (MYTURN) { chord = (b & B_R) != 0; n &= ~B_R; } else chord = 0; dirs = 0; if (n & DIRS) { dirs = n & DIRS; next = now_ms() + 280; } if ((n & B_B) && !chord) held_b = 1; if (!(b & B_B) || chord) held_b = 0; for (; n; n &= n - 1) if ((k = mean(n & -n, &m)) != 0) key(k, m); }
/* ---- the pointer: the camera in the remote sees the two ends of the sensor bar ---- */
static float root(float x) { float g = x > 1 ? x : 1; u8 i; for (i = 0; i < 12; i++) g = (g + x / g) * .5f; return g; }
static u8 sideways; static struct { u8 have, who; float ux, uy, sep, x[2], y[2]; u32 seen; float px, py, roll; u8 on; } P; static u8 down_; static s16 dx_, dy_; static u8 moved_;       /* u: the bar's direction as the camera sees it; sep: how far apart its ends are; p: the pointer, in the picture's units */
#define KX (vid.mode ? 480.f : 600.f)   /* so many of the camera's dots from one edge of the picture to the other: the same turn of the hand for the same way on both televisions */
#define KY 340.f
#define OFF 70.f                /* the bar lies above or below the television, not in its middle */
static void look(const Sample *s) { float x[2], y[2], gx, gz, g, X, Y, ux, uy, tx, ty, d, a; u8 n = 0, i; for (i = 0; i < 2; i++) if (s->x[i] < 1023 && s->y[i] < 1020) { x[n] = s->x[i] - 512.f; y[n] = s->y[i] - 384.f; n++; } if (!n) return;
  gx = s->ax - 512; gz = s->az - 512; g = root(gx * gx + gz * gz); if (g < 25) { gx = P.have ? P.uy : 0; gz = P.have ? P.ux : 1; } else { gx /= g; gz /= g; }        /* which side of the remote is up: so that left and right are not taken for each other */
  if (n == 2) { ux = x[1] - x[0]; uy = y[1] - y[0]; d = root(ux * ux + uy * uy); if (d < 12) return; ux /= d; uy /= d; if (ux * gz + uy * gx < 0) { float t = x[0]; x[0] = x[1]; x[1] = t; t = y[0]; y[0] = y[1]; y[1] = t; ux = -ux; uy = -uy; } P.ux = ux; P.uy = uy; P.sep = d; P.have = 1; }
  else { float a0, a1; if (!P.have) return; ux = P.ux; uy = P.uy; a0 = (x[0] - P.x[0]) * (x[0] - P.x[0]) + (y[0] - P.y[0]) * (y[0] - P.y[0]); a1 = (x[0] - P.x[1]) * (x[0] - P.x[1]) + (y[0] - P.y[1]) * (y[0] - P.y[1]); if (a0 <= a1) { x[1] = x[0] + ux * P.sep; y[1] = y[0] + uy * P.sep; } else { x[1] = x[0]; y[1] = y[0]; x[0] = x[1] - ux * P.sep; y[0] = y[1] - uy * P.sep; } }     /* one end only: the other is where it was from this one */
  for (i = 0; i < 2; i++) { P.x[i] = x[i]; P.y[i] = y[i]; } X = (x[0] + x[1]) * .5f; Y = (y[0] + y[1]) * .5f; { float X_ = X * ux + Y * uy; Y = Y * ux - X * uy; X = X_; }
  tx = (.5f - X / KX) * geo.ww; ty = (.5f + (Y - (conf_bar ? OFF : -OFF)) / KY) * 480; if (tx < -20) tx = -20; if (tx > geo.ww + 10) tx = geo.ww + 10; if (ty < -20) ty = -20; if (ty > 490) ty = 490;
  /* a hand trembles: small ways are followed slowly, large ones at once; and with A down a little more slowly still */
  if (!P.on || s->t - P.seen > 300) { P.px = tx; P.py = ty; } else { d = root((tx - P.px) * (tx - P.px) + (ty - P.py) * (ty - P.py)); a = d < .8f ? 0 : .10f + d * (down_ && !moved_ ? .012f : .03f); if (a > 1) a = 1; P.px += (tx - P.px) * a; P.py += (ty - P.py) * a; }
  P.roll = uy * (1 + uy * uy * .2f); if (ux < 0) P.roll = uy < 0 ? -1.6f : 1.6f; P.seen = s->t; P.who = s->who; P.on = 1; }
static void where(void) { t3_canvas(P.px, P.py, &mx, &my); }
static u8 hovers(void) { u8 i; for (i = 0; i < nregs; i++) if (mx >= regs[i].x && mx < regs[i].x + regs[i].w && my >= regs[i].y && my < regs[i].y + regs[i].h) return i; return 255; }
static void mouse(u8 type) { Event e; e.type = type; e.key = e.mods = 0; where(); e.x = mx; e.y = my; if (type == IN_DOWN) { dx_ = mx; dy_ = my; moved_ = 0; } in_push(&e); }
/* ---- a remote's buttons in the pad's terms ---- */
#define T(a, b) if (k & (a)) o |= (b);
static u32 upright(u16 k) { u32 o = 0; T(W_LEFT, B_LEFT) T(W_RIGHT, B_RIGHT) T(W_UP, B_UP) T(W_DOWN, B_DOWN) T(W_A, B_A) T(W_B, B_B) T(W_1, B_X) T(W_2, B_Y) T(W_MINUS, B_Z) T(W_PLUS, B_START) T(W_HOME, B_HOUSE) return o; }
static u32 lying(u16 k) { u32 o = 0; T(W_UP, B_LEFT) T(W_DOWN, B_RIGHT) T(W_RIGHT, B_UP) T(W_LEFT, B_DOWN) T(W_2, B_A) T(W_1, B_B) T(W_B, B_X) T(W_A, B_Y) T(W_MINUS, B_Z) T(W_PLUS, B_START) T(W_HOME, B_HOUSE) return o; }
#define WAY(v, lim, b) if ((v) > (was & (b) ? (lim) * 2 / 3 : (lim))) o |= (b);
static u32 classic(const u8 *e, u32 was) { u16 k = ~(e[4] << 8 | e[5]); u32 o = 0; int x = (e[0] & 63) - 32, y = (e[1] & 63) - 32, cx = ((e[0] >> 6) << 3 | (e[1] >> 6) << 1 | e[2] >> 7) - 16, cy = (e[2] & 31) - 16, ax = x < 0 ? -x : x, ay = y < 0 ? -y : y; T(0x8000, B_RIGHT) T(0x4000, B_DOWN) T(0x2000, B_L) T(0x1000, B_Z) T(0x0800, B_HOUSE) T(0x0400, B_START) T(0x0200, B_R) T(0x0080, B_L) T(0x0040, B_B) T(0x0020, B_Y) T(0x0010, B_A) T(0x0008, B_X) T(0x0004, B_R) T(0x0002, B_LEFT) T(0x0001, B_UP)
  if (ax >= ay) { WAY(-x, 13, B_LEFT) WAY(x, 13, B_RIGHT) } else { WAY(-y, 13, B_DOWN) WAY(y, 13, B_UP) } ax = cx < 0 ? -cx : cx; ay = cy < 0 ? -cy : cy; if (ax >= ay) { WAY(-cx, 7, B_CL) WAY(cx, 7, B_CR) } else { WAY(-cy, 7, B_CD) WAY(cy, 7, B_CU) } return o; }
/* what is up when the camera sees nothing: held like a pad the remote leans to the one who holds it, that is, over its long side. While it lies flat it stays what it was; the option says it for good */
static u32 rest_[NREM + 1]; static u16 wkeys[NREM]; static u32 used_t; static u8 lastwho;       /* what each has down, in the pad's terms; and as the remote has it */
static u32 all_(void) { u32 o = 0; u8 i; for (i = 0; i <= NREM; i++) o |= rest_[i]; return o; }
u8 rem_low(void) { return rem[lastwho].on == 2 && rem[lastwho].low; } u8 rem_battery(void) { return rem[lastwho].on == 2 ? rem[lastwho].battery : 255; } u8 rem_any(void) { u8 i; for (i = 0; i < NREM; i++) if (rem[i].on) return 1; return 0; }
static void letgo(void) { if (down_) { down_ = 0; mouse(IN_UP); } }
static void sample(const Sample *s) {
#ifdef TRACE_IN
  { static u32 n; if (n++ % TRACE_IN == 0) out("who %d kind %d keys %04x acc %d %d %d ir %d,%d %d,%d  P %d: %d %d side %d", s->who, s->kind, s->keys, s->ax, s->ay, s->az, s->x[0], s->y[0], s->x[1], s->y[1], P.on, (int)P.px, (int)P.py, sideways); }
#endif
 u32 o = 0, c; u16 k = s->keys, new_ = k & ~wkeys[s->who]; look(s); if (P.on && P.who == s->who && s->t - P.seen > 160) { P.on = 0; letgo(); } if (s->kind == K_CLASSIC) { o = classic(s->ext, rest_[s->who]); if (o != rest_[s->who] && o) { in_kind = H_CLASSIC; lastwho = s->who; used_t = s->t; } }
  if (opt.held == 1) sideways = 0; else if (opt.held == 2) sideways = 1; else if (P.on || s->kind != K_WII) sideways = 0; else if (s->ax > 575 || s->ax < 449) sideways = 1; else if (s->ay > 575 || s->ay < 449) sideways = 0;       /* more than 38 degrees; upright, standing in the hand */
  if (s->kind == K_NUNCHUK) { int x = s->ext[0] - 128, y = s->ext[1] - 128, ax = x < 0 ? -x : x, ay = y < 0 ? -y : y; u32 was = rest_[s->who]; if (ax >= ay) { WAY(-x, 50, B_LEFT) WAY(x, 50, B_RIGHT) } else { WAY(-y, 50, B_DOWN) WAY(y, 50, B_UP) } if (!(s->ext[5] & 1)) o |= B_Z; if (!(s->ext[5] & 2)) o |= B_X; }
  c = sideways ? lying(k) : upright(k); if (new_) { in_kind = sideways ? H_SIDE : H_POINT; lastwho = s->who; } if (k) used_t = s->t;
  if (P.on && !sideways && P.who == s->who) { c &= ~B_A; if ((new_ & W_A) && !down_) { down_ = 1; mouse(IN_DOWN); } } if (down_ && P.who == s->who && !(k & W_A)) letgo(); wkeys[s->who] = k; rest_[s->who] = c | o; if ((c = all_()) != now) change(c); }
/* ---- the keyboard: the American one ---- */
static u8 krep, kmods; static u32 knext; static u8 codeof(u8 c, u8 sh) { static const char fig[] = "1234567890"; if (c >= 4 && c <= 29) return 'a' + c - 4; if (c >= 30 && c <= 39) return sh && c == 38 ? '(' : sh && c == 39 ? ')' : fig[c - 30]; switch (c) { case 40: case 88: return KEY_ENTER; case 41: return KEY_ESC; case 42: return KEY_BACK; case 43: return KEY_TAB; case 44: return ' '; case 55: return '.'; case 54: return ','; case 56: return sh ? '?' : '/'; case 58: return KEY_F1; case 67: return KEY_F10; case 74: return KEY_HOME; case 75: return KEY_PGUP; case 77: return KEY_END; case 78: return KEY_PGDN; case 79: return KEY_RIGHT; case 80: return KEY_LEFT; case 81: return KEY_DOWN; case 82: return KEY_UP; } return 0; }
static void typed(const Keys *k) { static Keys old; u8 i, j, m = (k->mods & 0x22 ? MOD_SHIFT : 0) | (k->mods & 0x11 ? MOD_CTRL : 0) | (k->mods & 0x44 ? MOD_ALT : 0); krep = 0; for (i = 0; i < 6; i++) if (k->k[i] > 3) { for (j = 0; j < 6 && old.k[j] != k->k[i]; j++) ; if (j == 6) { u8 c = codeof(k->k[i], m & MOD_SHIFT); if (c) { in_kind = H_KEYS; key(c, m); krep = c == KEY_BACK || (c >= KEY_UP && c <= KEY_RIGHT) ? c : 0; kmods = m; knext = now_ms() + 350; } } } old = *k; }
/* ---- once a picture ---- */
void in_roam(void) { u8 i; if (!P.on || down_) { if (!P.on) t3_hover(0, 0, 0, 0); return; } where(); i = hovers(); if (i == 255) t3_hover(0, 0, 0, 0); else t3_hover(regs[i].x, regs[i].y, regs[i].w, regs[i].h); }
#ifdef ROBOT
extern u8 robot_wants(void);
#endif
/* what the interrupts have gathered, as events */
static void drain(void) { Sample s; u16 k; Keys t; u32 c; static u8 off_; if (want_off && !off_) { off_ = 1; key(KEY_GONE, 0); } if (rem_lost) { rem_lost = 0; if (in_kind < H_GC && now_ms() - used_t < 900000) key(KEY_LOST, 0); }
  while (rem_next(&s)) sample(&s); while (pad_next(&k)) { rest_[NREM] = k; if (k) in_kind = H_GC; if ((c = all_()) != now) change(c); } while (kbd_next(&t)) typed(&t); }
void in_tick(void) { static s16 lx, ly; drain(); if (P.on && now_ms() - P.seen > 400) { P.on = 0; letgo(); }
  in_points = P.on; t3_pointer(P.on, P.px, P.py, P.roll); if (P.on) { where(); if (down_ && !moved_) { s16 a = mx - dx_, b = my - dy_; if (a < 0) a = -a; if (b < 0) b = -b; if (a > 11 || b > 11) moved_ = 1; } if ((mx != lx || my != ly) && (!down_ || moved_)) { Event *e = qn ? &q[(qa + qn - 1) % NQ] : 0; u8 i, want = down_; lx = mx; ly = my; if (!down_ && (side == P_MENU || side == P_TITLE)) { i = hovers(); want = i < 255 && regs[i].kind == REG_ITEM && regs[i].val != msel; } if (want) { if (e && e->type == IN_MOVE) { e->x = mx; e->y = my; } else mouse(IN_MOVE); } } } in_roam(); }
/* only a button that goes down ends a search */
u8 in_ready(void) { u8 i; drain(); for (i = 0; i < qn; i++) if (q[(qa + i) % NQ].type != IN_MOVE && q[(qa + i) % NQ].type != IN_UP) return 1; return 0; }
u8 in_get(Event *e) { u32 t = now_ms(); u8 m, k; drain();
#ifdef ROBOT
  if (!qn) robot_wants();
#endif
  if (!qn) { if (!MYTURN) chord = 0; if (dirs && (now & dirs) && (s32)(t - next) >= 0) { next = t + 75; if ((k = mean(dirs & -dirs, &m)) != 0) key(k, m); } if (krep && (s32)(t - knext) >= 0) { knext = t + 60; key(krep, kmods); }
    if (held_b && np && MYTURN && !choosing) { static u32 since; if (held_b == 1) { since = t; held_b = 2; } if (held_b == 2 && t - since > 500) { held_b = 3; key(KEY_CLEAR, 0); } } }
  if (!qn) return 0; *e = q[qa]; qa = (qa + 1) % NQ; qn--; return 1; }
u8 in_decode(u16 c, u8 s, Event *e) { return 0; }
