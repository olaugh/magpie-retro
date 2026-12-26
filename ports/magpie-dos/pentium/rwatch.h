/* The test's part for MAGPIE against itself, and for the three answers to NEW GAME; for robot.c and ../pc5150/src/robot86.c. WATCH 1: MAGPIE VS MAGPIE, WPACE its pace (0 normal, 1 fast, 2 step
   by step, 3 slow), WLEVEL2; CALM 1: nothing is touched, the pace alone is looked at; ENDAT n: at turn n the game is ended with REVIEW GAME; NEWAT n: at turn n YES, NEW GAME, then gone on with from the title;
   WQUIT n: the program is left at turn n; WRESUME 1: the next run goes on with it */
static int watch, wpace, wlevel2, calm, endat, newat, wquit, wresume, newst, act, actn = -1, st_, touched, back; static u16 lastt, stood, slept; static int stepsn, pausesn, looks, menus, hops;
static u8 is(const char *a, const char *b) { while (*b) if (*a++ != *b++) return 0; return 1; }
/* the line of a menu that begins so */
static int item(const char *s) { int i; for (i = 0; i < mn; i++) if (is(mitem[i], s)) return i; return -1; }
static void press(int i) { touched = 1; if (i < 0) BAD("no such line in the menu %s", mtitle) else if (style == 2) { if (!hit(REG_ITEM, i, 0)) BAD("line %d of the menu is no place to click", i) } else key(msel == i ? KEY_ENTER : msel < i ? KEY_DOWN : KEY_UP, 0); }
static void rwatch_begin(void) { watch = env("WATCH", 0); wpace = env("WPACE", 1); wlevel2 = env("WLEVEL2", 0); calm = env("CALM", 0); endat = env("ENDAT", 0); newat = env("NEWAT", 0); wquit = env("WQUIT", 0); wresume = env("WRESUME", 0); }
/* the title: 1 if something was done */
static int rwatch_title(void) { if (wresume) { if (item("GO ON") < 0) BAD("no game to go on with") press(item("GO ON")); return 1; } if (newst == 1) newst = 2; if (newst == 2) { if (msel != item("NEW GAME")) BAD("NEW GAME is not the line selected in the title") shot("AGAIN"); newst = 3; } if (newst == 3) { press(item("GO ON")); return 1; } if ((opt.watch & 1) != watch) { press(item(opt.watch & 1 ? "MAGPIE VS" : "YOU VS")); return 1; } if (watch && PACE != wpace) { press(item(PACE == 2 ? "STEP" : "PACE")); return 1; }
#ifndef ONELEVEL
  if (watch && opt.level2 != wlevel2) { press(item("MAGPIE 2")); return 1; }
#endif
  { static u8 done_; if (!done_) { done_ = 1; shot("TITLE2"); } } return 0; }
/* the three answers. 1 if it is at work */
static int rwatch_new(void) { if (G.over && side == P_SUM && phase == 2) { static u8 told; int i; u8 c[27]; for (i = 0; i < 27; i++) c[i] = G.rack[you][i]; for (i = 0; i < 7; i++) if (slot[i] != 255) c[slot[i]]--; for (i = 0; i < 27; i++) if (c[i] && !told) { told = 1; BAD("summary of side %d: the rack is not that side's", you) } }
  if (newst == 3 && side != P_TITLE) newst = newat = 0; if (newst == 1) { if (side == P_MENU && mn == 3) { static u8 s; if (!s) { s = 1; shot("NEW"); } if (!is(mtitle, "NEW GAME?") || item("YES, NEW GAME") != 0 || item("REVIEW GAME") != 1 || item("CONTINUE GAME") != 2) BAD("NEW GAME asks something else") press(G.n >= endat && endat ? 1 : newat && G.n >= newat ? 0 : 2); return 1; } newst = 0; }
  if (side == P_TITLE || G.over || modal_() || newst) return 0; if (newat && G.n >= newat) { newst = 1; key('n', MOD_CTRL); return 1; } if (endat && G.n >= endat) { newst = 1; key('n', MOD_CTRL); return 1; } return 0; }
/* called by the game after every play of MAGPIE against itself */
void robot_turn(void) { u16 t = v_ticks(); int i; u8 c[27]; if (!watching) return; if (!touched && style != 4 && G.n > 1 && wpace != 2) { static const u16 least[4] = {180, 90, 0, 360}; if ((u16)(t - lastt) < least[PACE]) BAD("turn %d stood for %d 60ths only", G.n - 1, (u16)(t - lastt)) stood++; } lastt = t; touched = 0; haswant = 0; snap('T'); seen = G.n; if (you != G.turn) BAD("the side to move is not the side shown") for (i = 0; i < 27; i++) c[i] = G.rack[G.turn][i]; for (i = 0; i < 7; i++) if (slot[i] != 255) c[slot[i]]--; for (i = 0; i < 27; i++) if (c[i]) { BAD("the rack shown is not the rack of the side to move") break; } }
static void go(u8 k, u8 m) { touched = 1; does(k, m); }
/* while it goes on */
static void rwatch_play(void) { int s; static u32 since; if (wresume) { SAY("gone on with at turn %d, %d - %d\n", G.n, G.score[0], G.score[1]) wresume = 0; } if (wquit && G.n >= wquit) { wquit = 0; played = games; SAY("left at turn %d, %d - %d\n", G.n, G.score[0], G.score[1]) key('q', MOD_CTRL); return; } if (actn == G.n && now_ms() - since > 90000UL) { BAD("turn %d does not end: act %d stage %d side %d hold %d viewn %d newst %d", G.n, act, st_, side, hold, viewn, newst) since = now_ms(); } if (actn != G.n) { actn = G.n; since = now_ms(); st_ = 0; act = calm ? 0 : (int)rn(9); if (G.n == 6) shot("WATCH"); if (PACE == 2 && act == 0) act = 2; if (hold && act != 1) act = 2; }
  if (side == P_HIST && viewn == 255 && (act == 4 && st_ == 4 || act == 5 && st_ == 1 || act == 6 && st_ == 1 && !newst || act == 7 && st_ == 2 || act == 8 && st_ == 3)) act = 0;     /* done with that */
  if (!act && (PACE == 2 || hold)) { act = 2; st_ = 0; }
  s = st_; switch (act) {
  case 1: if (PACE == 2) { act = 2; break; } if (s == 0) { if (!hold) go(' ', 0); st_ = 1; } else if (s == 1) { if (!hold) BAD("Space does not pause") slept = v_ticks(); back = G.n; st_ = 2; { static u8 p; if (!p) { p = 1; shot("PAUSED"); } } } else if (s == 2) { if ((u16)(v_ticks() - slept) > 240) { pausesn++; st_ = 3; go(' ', 0); } } break;        /* a pause longer than the pace */
  case 2: if (s == 0) { stepsn++; st_ = 1; if (PACE == 2) go(' ', 0); else go(KEY_ENTER, 0); } break;       /* one step; it is paused after it */
  case 3: if (s == 0) { st_ = 1; go(KEY_F10, 0); } else if (s == 1 && side == P_MENU) { static u8 p; if (!p) { p = 1; shot("WMENU"); } menus++; press(item("UNSEEN")); st_ = msel == item("UNSEEN") || style == 2 ? 2 : 1; } else if (s == 2 && side == P_HIST) act = 2, st_ = 0; break;
  case 4: if (s == 0 && G.n > 2) { back = G.n; go('b', MOD_CTRL); st_ = 1; } else if (s == 1) { looks++; if (viewn != back - 1) BAD("Ctrl+B looks at %d", viewn) go('b', MOD_CTRL); st_ = 2; } else if (s == 2) { static u8 p; if (viewn != back - 2) BAD("Ctrl+B looks at %d", viewn) if (!p) { p = 1; shot("LOOK"); } go(KEY_ESC, 0); st_ = 3; } else if (s == 3) { if (viewn != 255 || G.n != back) BAD("Esc does not lead back") st_ = 4; } else if (!s) act = 0; break;
  case 5: if (s == 0) { if (hop) { u8 m; do m = (u8)rn(8); while (!(vid.modes >> m & 1)); mode_try(m); HOPPED hops++; } st_ = 1; } break;
  case 6: if (s == 0) { key('n', MOD_CTRL); touched = 1; st_ = 1; if (!G.n) act = 0; else newst = 1; } break;
  case 7: if (s == 0 && G.n) { touched = 1; if (hit(REG_ITEM, G.n - 1, 0)) st_ = 1; else act = 0; } else if (s == 1) { if (viewn != G.n - 1) BAD("a click in the history looks at %d", viewn) go(KEY_ESC, 0); st_ = 2; } else if (!s) act = 0; break;
  case 8: if (s == 0) { st_ = 1; go(KEY_F10, 0); } else if (s == 1 && side == P_MENU) { menus++; { int w = item("OPTIONS"); press(w); if (msel == w || style == 2) st_ = 2; } } else if (s == 2 && side == P_MENU && is(mtitle, "OPTIONS")) { st_ = 3; go(KEY_ESC, 0); } else if (s == 2 && side == P_HIST) st_ = 3; break; }
  }
static void rwatch_end(void) { if (watch) SAY("watched: %d plays stood their time, %d steps, %d pauses, %d looks back, %d menus, %d other screens\n", stood, stepsn, pausesn, looks, menus, hops) }
