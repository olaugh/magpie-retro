/* The PSP's buttons as events. A thread looks at them at every picture, so none is missed while the engine works; in_get() then gives each its meaning by what is on the screen. See DESIGN.md, Controls */
#include <pspkernel.h>
#include <pspctrl.h>
#include "app.h"
#include "input.h"
#include "../screen/vid.h"
#include "pad.h"
u8 in_mouse; s16 mx, my; u8 chord; extern u8 myturn, choosing;
#define DIRS (PSP_CTRL_UP | PSP_CTRL_DOWN | PSP_CTRL_LEFT | PSP_CTRL_RIGHT)
#define ALL (DIRS | PSP_CTRL_CROSS | PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE | PSP_CTRL_SQUARE | PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER | PSP_CTRL_START | PSP_CTRL_SELECT)
#define STICK 0x01000000u               /* the direction comes from the stick */
#define RING 64
static volatile u32 ring[RING]; static volatile u32 put_, got; static volatile u8 stop; static SceUID thr = -1;
/* the stick as four directions: pushed past 60 of 128, let go below 40; the stronger axis only */
static u32 stick(int x, int y, u32 was) { int a, b, lim = was & STICK ? 40 : 60; x -= 128; y -= 128; a = x < 0 ? -x : x; b = y < 0 ? -y : y; if (a < lim && b < lim) return 0; return STICK | (a > b ? x < 0 ? PSP_CTRL_LEFT : PSP_CTRL_RIGHT : y < 0 ? PSP_CTRL_UP : PSP_CTRL_DOWN); }
static int reader(SceSize n, void *p) { u32 was = 0; SceCtrlData d; (void)n; (void)p; while (!stop) { u32 b, s; sceCtrlReadBufferPositive(&d, 1); b = d.Buttons & ALL; if (!(b & DIRS) && (s = stick(d.Lx, d.Ly, was)) != 0) b |= s; if (b != was && put_ - got < RING) { ring[put_ % RING] = b; put_++; was = b; } } return 0; }
void in_start(u8 m) { (void)m; sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
#ifndef ROBOT
  thr = sceKernelCreateThread("pad", reader, 0x18, 0x1000, PSP_THREAD_ATTR_USER, 0); if (thr >= 0) sceKernelStartThread(thr, 0, 0);
#endif
  }
void in_end(void) { stop = 1; if (thr >= 0) sceKernelWaitThreadEnd(thr, 0); }
void in_screen(u16 w, u16 h) { (void)w; (void)h; }
static Event q[8]; static u8 qa, qn; void in_push(const Event *e) { if (qn < 8) q[(qa + qn++) & 7] = *e; }
#ifdef ROBOT
extern u32 robot_pad(void);             /* host-like person: psp/robot.c gives the buttons' state */
#endif
static u32 now, next; static u8 dirs, held_o;     /* now: the buttons as they were last looked at; next: when a direction repeats, ms; held_o: the button that takes back is held, and not as one of R's seven */
#define NO_ (opt.spare2[0] ? PSP_CTRL_CROSS : PSP_CTRL_CIRCLE)
#define TURNOF (side == P_HIST && myturn && viewn == 255)
/* what a button means where the game is; 0 nothing */
static u8 mean(u32 b, u8 *mods) { u8 typing = TURNOF && !choosing; *mods = 0;
  if (opt.spare2[0] && (b == PSP_CTRL_CROSS || b == PSP_CTRL_CIRCLE) && !chord) b ^= PSP_CTRL_CROSS | PSP_CTRL_CIRCLE;
  if (chord) switch (b) { case PSP_CTRL_LEFT: return KEY_SLOT; case PSP_CTRL_UP: return KEY_SLOT + 1; case PSP_CTRL_DOWN: return KEY_SLOT + 2; case PSP_CTRL_RIGHT: return KEY_SLOT + 3; case PSP_CTRL_SQUARE: return KEY_SLOT + 4; case PSP_CTRL_TRIANGLE: return KEY_SLOT + 5; case PSP_CTRL_CIRCLE: return KEY_SLOT + 6; case PSP_CTRL_CROSS: return typing ? ' ' : 0; default: return 0; }
  switch (b) { case PSP_CTRL_UP: return KEY_UP; case PSP_CTRL_DOWN: return KEY_DOWN; case PSP_CTRL_LEFT: case PSP_CTRL_RIGHT: { u8 l = b == PSP_CTRL_LEFT; if (typing && (now & PSP_CTRL_LTRIGGER) && held != 255) *mods = MOD_CTRL; if (side == P_HIST && viewn != 255) return l ? KEY_PREV : KEY_NEXT; return l ? KEY_LEFT : KEY_RIGHT; }
    case PSP_CTRL_CROSS: if (typing) return KEY_LAY; if (choosing && side == P_HIST) return ' '; if (side == P_MOVES && G.t[at].rank) { *mods = MOD_CTRL; return 'm'; } return KEY_ENTER;
    case PSP_CTRL_CIRCLE: return KEY_ESC;
    case PSP_CTRL_TRIANGLE: if (side == P_MOVES) { *mods = MOD_CTRL; return 'h'; } if (side == P_HIST) return KEY_ENTER; return 0;
    case PSP_CTRL_SQUARE: if (side == P_MOVES) { *mods = MOD_CTRL; return 'e'; } if (side == P_SUM && phase == 2) { *mods = MOD_CTRL; return 'm'; } if (typing) { *mods = MOD_CTRL; return 'j'; } return 0;
    case PSP_CTRL_LTRIGGER: if (side == P_MOVES || (side == P_HIST && viewn != 255)) return KEY_PREV; return typing && held == 255 ? KEY_TAB : 0;
    case PSP_CTRL_RTRIGGER: return side == P_MOVES || (side == P_HIST && viewn != 255) ? KEY_NEXT : 0;
    case PSP_CTRL_START: return choosing && side == P_HIST ? KEY_ENTER : side == P_LETTERS ? 0 : KEY_F10; case PSP_CTRL_SELECT: return TURNOF || side == P_UNSEEN ? KEY_UNSEEN : 0; }
  return 0; }
static u8 key(Event *e, u8 k, u8 m) { if (!k) return 0; e->type = IN_KEY; e->key = k; e->mods = m; e->x = e->y = 0; return 1; }
u8 in_ready(void) { return qn || put_ != got; }
u8 in_get(Event *e) { u32 b, n, t = now_ms(); u8 m, k; if (qn) { *e = q[qa]; qa = (qa + 1) & 7; qn--; return 1; }
#ifdef ROBOT
  if (put_ == got) { b = robot_pad(); if (b != now) ring[put_++ % RING] = b; }
#endif
  while (put_ != got) { b = ring[got % RING]; got++; n = b & ~now & ~STICK; now = b; chord = (b & PSP_CTRL_RTRIGGER) && TURNOF; dirs = 0; if (n & DIRS) { dirs = !chord; next = t + (b & STICK ? 200 : 300); } if (n & NO_ && !chord) held_o = 1; if (!(b & NO_) || chord) held_o = 0;
    for (; n; n &= n - 1) if ((k = mean(n & -n, &m)) != 0) { Event v; if (n & (n - 1)) { key(&v, k, m); in_push(&v); } else { if (qn) { key(&v, k, m); in_push(&v); *e = q[qa]; qa = (qa + 1) & 7; qn--; return 1; } return key(e, k, m); } } if (qn) { *e = q[qa]; qa = (qa + 1) & 7; qn--; return 1; } }
  if (!TURNOF) chord = 0;
  if (dirs && (now & DIRS) && (s32)(t - next) >= 0) { next = t + (now & STICK ? 50 : 80); if ((k = mean(now & DIRS & -(now & DIRS), &m)) != 0) return key(e, k, m); }
  if (held_o && np && TURNOF && !choosing) { static u32 since; static u8 on; if (held_o == 1) { since = t; held_o = 2; } if (held_o == 2 && t - since > 500) { held_o = 3; return key(e, KEY_CLEAR, 0); } }
  return 0; }
u8 in_decode(u16 c, u8 s, Event *e) { return 0; }
