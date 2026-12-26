/* Each rule of move entry by itself, as MAGPIEdx has them (DESKTOP.md). A small game is set up by hand: BEAD across at 8E, the rack AEINST? to move. A step pushes events, the next one looks at what they did */
#ifndef TITLE0                  /* NEW GAME's line in the title's menu */
#define TITLE0 item("NEW GAME")
#endif
static int rstep;
#define IS(c) { if (!(c)) BAD("rule %d: %s (np %d, arrow %d at %02x, box '%s', msg '%s')", rstep, #c, np, tarrow, cur, box, msg ? msg : "") }
static u8 sl(u8 t) { int s = slotof(t); return s < 0 ? 0 : (u8)s; }
static void rules(void) { static u8 a, b; static s16 e0; static Play bead = {0, 14, 0x74, 0, 4, 4, {2, 5, 1, 4}}; int i; ev(IN_NONE, 1, 0, 0, 0);
  if (side == P_TITLE) { if (rstep > 1) { key('q', MOD_CTRL); return; } opt.first = 1; opt.watch &= 6; key(msel == TITLE0 ? KEY_ENTER : KEY_UP, 0); return; }
  if (rstep < 2 && !myturn) return; if (rstep == 0) { static const u8 r[7] = {1, 5, 9, 14, 19, 20, 0}; for (i = 0; i < 27; i++) { G.rack[0][i] = 0; } for (i = 0; i < 7; i++) { G.rack[0][r[i]]++; slot[i] = r[i]; used[i] = 0; } G.turn = you = 0; board_clear(); board_play(&bead); G.nbag = 82; G.n = 0; game_ready(); see(); hl = 0; rstep = 1; key(KEY_ESC, 0); return; }
  switch (rstep++) {
  case 1: IS(!np && !tarrow) click(sqx(0x92), sqy(0x92)); break;                                               /* a click: the arrow, across */
  case 2: IS(tarrow == 1 && cur == 0x92) click(sqx(0x92), sqy(0x92)); break;                                    /* again: down */
  case 3: IS(tarrow == 2 && cur == 0x92) click(sqx(0x34), sqy(0x34)); break;                                    /* another square keeps the direction */
  case 4: IS(tarrow == 2 && cur == 0x34) click(sqx(0x34), sqy(0x34)); break;                                    /* and a third click takes it away */
  case 5: IS(!tarrow) click(sqx(0x75), sqy(0x75)); break;                                                       /* a played tile takes no arrow */
  case 6: IS(!tarrow) click(sqx(0x72), sqy(0x72)); key('s', 0); break;                                           /* a letter lays the tile, the arrow moves on */
  case 7: IS(np == 1 && psq[0] == 0x72 && ptile[0] == 19 && cur == 0x73 && tarrow == 1) key('t', 0); break;      /* over the tiles already played */
  case 8: IS(np == 2 && ptile[1] == 20 && cur == 0x78) key('q', 0); break;                                      /* no Q: the blank is one */
  case 9: IS(np == 3 && ptile[2] == (17 | BLANK) && psq[2] == 0x78 && cur == 0x79) key('z', 0); break;          /* no Z and no blank left: nothing */
  case 10: IS(np == 3 && cur == 0x79) key(KEY_BACK, 0); break;                                                  /* the last one back, the arrow there */
  case 11: IS(np == 2 && cur == 0x78 && tarrow == 1) key(KEY_BACK, 0); key(KEY_BACK, 0); break;
  case 12: IS(np == 0 && cur == 0x72) key(' ', 0); break;                                                        /* Space skips a square */
  case 13: IS(np == 0 && cur == 0x73) key(' ', 0); break;                                                        /* and the tiles */
  case 14: IS(cur == 0x78) key(KEY_BACK, 0); break;                                                              /* with none laid Backspace moves the arrow back over them */
  case 15: IS(np == 0 && cur == 0x73) key('e', MOD_SHIFT); break;                                                /* Shift: the blank first */
  case 16: IS(np == 1 && ptile[0] == (5 | BLANK)) key('n', MOD_SHIFT); break;                                    /* then the tile */
  case 17: IS(np == 2 && ptile[1] == 14) key(KEY_ESC, 0); break;                                                 /* all back, no arrow */
  case 18: IS(np == 0 && !tarrow && slotof(0) >= 0) click(sqx(0x7E), sqy(0x7E)); key(' ', 0); break;              /* Space at the edge stays */
  case 19: IS(tarrow == 1 && cur == 0x7E) key('a', 0); break;                                                    /* a letter there: the arrow goes away */
  case 20: IS(np == 1 && !tarrow) key(KEY_DOWN, 0); break;                                                       /* Down takes the tiles back */
  case 21: IS(np == 0 && !tarrow) click(sqx(0x78), sqy(0x78)); key('?', MOD_SHIFT); break;                        /* ? asks */
  case 22: IS(side == P_LETTERS) shot("BLANK"); key('s', 0); break;
  case 23: IS(side == P_HIST && np == 1 && ptile[0] == (19 | BLANK) && cur == 0x79) key('?', MOD_SHIFT); break;   /* no blank left: it does not ask */
  case 24: IS(side == P_HIST && np == 1) key(KEY_ESC, 0); a = sl(1); click(slx(a), sly()); break;                 /* hold a tile */
  case 25: IS(held == a) click(slx(a), sly()); break;                                                           /* let go */
  case 26: IS(held == 255) click(slx(a), sly()); click(sqx(0x78), sqy(0x78)); break;                              /* hold it and put it down */
  case 27: IS(held == 255 && np == 1 && ptile[0] == 1 && psq[0] == 0x78 && !tarrow) click(sqx(0x78), sqy(0x78)); break;     /* a click takes it back */
  case 28: IS(np == 0 && !used[a]) b = sl(0); click(slx(b), sly()); click(sqx(0x78), sqy(0x78)); break;           /* a held blank asks */
  case 29: IS(side == P_LETTERS) key(KEY_ESC, 0); break;                                                         /* Esc there: nothing laid */
  case 30: IS(side == P_HIST && np == 0) pull(slx(a), sly(), sqx(0x79), sqy(0x79)); break;                        /* rack to square */
  case 31: IS(np == 1 && psq[0] == 0x79 && !drag.on) pull(sqx(0x79), sqy(0x79), sqx(0x78), sqy(0x78)); break;     /* square to square */
  case 32: IS(np == 1 && psq[0] == 0x78) pull(sqx(0x78), sqy(0x78), sqx(0x75), sqy(0x75)); break;                 /* onto a tile: nothing */
  case 33: IS(np == 1 && psq[0] == 0x78) pull(sqx(0x78), sqy(0x78), vid.l->panx + 30, 20); break;                 /* elsewhere: nothing */
  case 34: IS(np == 1 && psq[0] == 0x78) pull(sqx(0x78), sqy(0x78), slx(5), sly()); break;                        /* to the rack */
  case 35: IS(np == 0) a = slot[0]; b = slot[1]; pull(slx(0), sly(), slx(1) - 1, sly()); break;                   /* past half the way to its neighbor: they change places */
  case 36: IS(slot[0] == b && slot[1] == a) a = slot[0]; b = slot[6]; pull(slx(0), sly(), slx(6) + 2, sly()); break;
  case 37: IS(slot[6] == a && slot[5] == b) pull(slx(6), sly(), slx(0) - 3, sly()); break;
  case 38: IS(slot[0] == a) a = slot[0]; click(slx(0), sly()); key(KEY_RIGHT, MOD_CTRL); break;                   /* Ctrl+Right moves the held tile */
  case 39: IS(slot[1] == a && held == 1) key(KEY_LEFT, MOD_CTRL); break;
  case 40: IS(slot[0] == a && held == 0) click(slx(0), sly()); { int x = slx(2), y = sly(); a = slot[2]; ev(IN_MOVE, 0, 0, x, y); ev(IN_DOWN, 0, 0, x, y); ev(IN_MOVE, 0, 0, x + 1, y + 1); ev(IN_UP, 0, 0, x + 1, y + 1); } break;     /* too small a move is a click */
  case 41: IS(held == 2 && !drag.on) click(slx(2), sly()); { int x = slx(2), y = sly(); ev(IN_DOWN, 0, 0, x, y); ev(IN_MOVE, 0, 0, sqx(0x79), sqy(0x79)); ev(IN_NONE, 1, 0, 0, 0); } break;
  case 42: IS(drag.on && drag.target == 0x79) shot("DRAG"); key(KEY_ESC, 0); ev(IN_UP, 0, 0, sqx(0x79), sqy(0x79)); break;          /* Esc ends a drag, nothing changed */
  case 43: IS(!drag.on && np == 0 && drag.target == 255) key('8', 0); key('i', 0); key(' ', 0); key('s', 0); break;       /* the move box, and what is typed in it on the board */
  case 44: IS(!strcmp(box, "8I S") && np == 1 && psq[0] == 0x78 && pvr == OK && pv.score == 8) key(KEY_BACK, 0); break;
  case 45: IS(!strcmp(box, "8I ") && np == 0) key(KEY_BACK, 0); key(KEY_BACK, 0); key(KEY_BACK, 0); break;
  case 46: IS(!bn) { const char *p = "8e beadIets"; for (; *p; p++) key(*p >= 'A' && *p <= 'Z' ? *p + 32 : *p, *p >= 'A' && *p <= 'Z' ? MOD_SHIFT : 0); } break;       /* through the word there, Shift for the blank */
  case 47: IS(np == 4 && ptile[0] == (9 | BLANK) && ptile[1] == 5) e0 = pv.score; key(KEY_ENTER, 0); break;       /* not a word: it stays */
  case 48: IS(myturn && np == 4 && strstr(msg, "NOT A WORD")) key(KEY_ESC, 0); { const char *p = "ex ain"; for (; *p; p++) key(*p, 0); } break;
  case 49: IS(np == 0) { int c = 0; for (i = 0; i < 7; i++) if (rmark >> i & 1) c++; IS(c == 3) } key(KEY_ESC, 0); { const char *p = "8e xyz"; for (; *p; p++) key(*p, 0); } break;
  case 50: IS(!rmark && np == 0 && strstr(msg, "ANOTHER")) key(KEY_ESC, 0); { const char *p = "exch qq"; for (; *p; p++) key(*p, 0); } break;
  case 51: IS(strstr(msg, "NO Q")) key(KEY_ESC, 0); key(KEY_UP, 0); break;                                         /* the arrow keys: the arrow comes at the center or near it, */
  case 52: IS(tarrow == 1) a = cur; key(KEY_UP, 0); break;                                                         /* moves, */
  case 53: IS(cur == a - 16) key(KEY_TAB, 0); break;                                                              /* and Tab turns it */
  case 54: IS(tarrow == 2) key(KEY_ESC, 0); key('s', 0); break;
  case 55: IS(bn == 1 && !tarrow) key(KEY_ESC, 0); key('j', MOD_CTRL); key('k', MOD_CTRL); break;
  case 56: IS(!bn && slot[0] == 1 && slot[6] == 0 && myturn) key('p', MOD_CTRL); break;                           /* Ctrl+J, K: mixed, then in order; Ctrl+M must not be Enter */
  case 57: IS(side == P_PAUSE) shot("PAUSE"); key(KEY_ENTER, 0); break;
  case 58: IS(side == P_HIST) key('m', MOD_CTRL); key('i', MOD_CTRL); break;
  case 59: IS(side == P_HIST && !tarrow && myturn) key(KEY_F1, 0); break;
  case 60: IS(side == P_KEYS) shot("KEYS"); key(KEY_ESC, 0); key('8', 0); key('i', 0); key(' ', 0); key('s', 0); key(KEY_ENTER, 0); break;
  case 61: IS(G.n == 2 && G.t[0].p.score == 8 && myturn) key('b', MOD_CTRL); break;                               /* played, and answered. The turn before */
  case 62: IS(viewn == 1) key(KEY_HOME, MOD_CTRL); break;
  case 63: IS(viewn == 0) key('f', MOD_CTRL); key('f', MOD_CTRL); break;
  case 64: IS(viewn == 255 && myturn) key('b', MOD_CTRL); key(KEY_END, MOD_CTRL); break;
  case 65: IS(viewn == 255) key('q', MOD_CTRL); break;
  case 66: IS(side == P_MENU && mn == 2) key(KEY_DOWN, 0); key(KEY_ENTER, 0); played = games; SAY("67 rules looked at\n") break;
  default: key('q', MOD_CTRL); if (rstep > 80) exit(2); } (void)e0; }
/* anything at all */
#ifdef HEATMAP
#define FUZZKEYS "jkbfmep,/shh"
#else
#define FUZZKEYS "jkbfmep,/s"
#endif
static int fuzzn = -1, fuzzleft; static long fuzzdone;
/* asked when the program is to be left: not before the random keys have had their number; a new title then */
u8 robot_stays(void) { if (style != 4 || !fuzzn) return 0; fuzzleft++; return 1; }
static void fuzz(void) { static int late; if (fuzzn < 0 && env("WATCH", 0)) opt.watch |= 1; if (fuzzn < 0) fuzzn = env("EVENTS", 20000); if (fuzzn > 0) { fuzzdone++; if (!--fuzzn) SAY("%u random events, the program left %d times\n", (u16)fuzzdone, fuzzleft) } if (!fuzzn) { played = games; if (side == P_MENU && mn == 2) { key(msel == 1 ? KEY_ENTER : KEY_DOWN, 0); return; } if (side == P_LETTERS || side == P_MENU || side == P_KEYS || side == P_UNSEEN || side == P_PAUSE || choosing) { key(KEY_ESC, 0); return; } if (++late > 4000) { BAD("cannot leave: panel %d", side) exit(1); } key(side == P_TITLE && mtitle[2] != 'G' ? KEY_ESC : 'q', side == P_TITLE && mtitle[2] != 'G' ? 0 : MOD_CTRL); return; }
  switch (rn(12)) { case 0: case 1: { static const u8 k[] = {KEY_ENTER, KEY_ESC, KEY_TAB, KEY_BACK, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_HOME, KEY_END, KEY_PGUP, KEY_PGDN, KEY_F1, KEY_F10, ' ', '?'}; key(k[rn(16)], rn(5) ? 0 : rn(8)); break; } case 2: { static const char *k = FUZZKEYS; key(k[rn(sizeof FUZZKEYS - 1)], MOD_CTRL | rn(2)); break; } case 3: case 4: case 5: key('a' + rn(26), rn(6) ? 0 : rn(4)); break; case 6: key("0123456789 .()?"[rn(15)], 0); break;
    case 7: if (nregs) { Region *r = &regs[rn(nregs)]; if (r->kind == REG_KEY && (r->val == 'n' || r->val == 'q') && rn(20)) break; click(r->x + rn(r->w), r->y + rn(r->h)); } break; case 8: click(rn(vid.l->w), rn(vid.l->h)); break; case 9: pull(slx(rn(7)), sly(), rn(vid.l->w), rn(vid.l->h)); break; case 10: if (myturn && side == P_HIST && viewn == 255 && !choosing) { wantn = -1; choose(); if (want.dir == PASS && rn(4)) break; key(KEY_ESC, 0); typed(&want); key(KEY_ENTER, 0); } break; case 11: ev(rn(2) ? IN_UP : IN_MOVE, 0, 0, rn(vid.l->w), rn(vid.l->h)); } }
