/* MAGPIE against itself, a part of ui.c. It thinks first and then lets the last play stand for the pace chosen, counted from the moment the play was made: a slow machine's thinking is part
   of that time, a fast one's play stands as long as it takes to read it. The clocks run only while it thinks */
static u16 lit;                 /* when the last play was made */
static const char *const pnames[4] = {"PACE NORMAL", "PACE FAST", "STEP BY STEP", "PACE SLOW"}; static const u16 stands[4] = {210, 105, 0, 420};
static void next_pace(void) { opt.watch = (opt.watch + 2) & 7; }
/* returns 1 to go on to the next play at once */
static u8 watch_menu(void) { u8 k = 0, i; for (;;) { mitem[0] = PACE == 2 ? "NEXT PLAY" : hold ? "GO ON" : "PAUSE"; mitem[1] = pnames[PACE]; mitem[2] = "UNSEEN TILES"; for (i = 0; i < 4; i++) mitem[i + 3] = ends[i]; k = menu("MENU", 7, k); if (k != 1) break; next_pace(); opt_save(); }
  if (!k) { if (PACE == 2) return 1; return !(hold ^= 1); } if (k == 2) tracker(); else if (k < 7) ending(k - 3); return 0; }
/* until the next play is due, or asked for */
static void stand(void) { Event e; u8 k, c; u16 d;
#ifdef LAZY
  if (!slow_disk) { save_now(); before = v_ticks(); }
#endif
  for (;;) { if (viewn == 255) say(hold ? "PAUSED" : "", 3); limit = 0; if (viewn == 255 && !hold && PACE != 2) { d = v_ticks() - lit; limit = d < stands[PACE] ? stands[PACE] - d : 1; }
    wait_event(&e); limit = 0; if (leave || e.type == IN_TIME) break; if (e.type == IN_ITEM) { if (e.key == 254) tracker(); else look_at(e.key); lit = v_ticks(); continue; } if (e.type != IN_KEY) continue; k = e.key; c = e.mods & MOD_CTRL;
    if (k >= KEY_HOME && k <= KEY_PGDN || c && (k == 'b' || k == 'f')) { e.mods |= MOD_CTRL; on_key(&e); }
    else if (viewn != 255 && (k == KEY_ESC || k == KEY_ENTER || k == ' ')) look_at(G.n);
    else if (k == ' ' || c && k == 'p') { if (PACE == 2) break; if (!(hold ^= 1)) break; }
    else if (k == KEY_ENTER || k == KEY_RIGHT) { if (PACE != 2) hold = 1; break; }
    else if (k == KEY_F10) { if (viewn != 255) look_at(G.n); if (watch_menu()) break; }
    else if (c && k == ',') options(); else continue;
    lit = v_ticks(); }
  if (viewn != 255) look_at(G.n); say("", 3); }
