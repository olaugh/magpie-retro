/* MAGPIE for the IBM PC 5150: starts and ends the program, finds room for everything, reads the words from hard disk or floppies. The game itself is in ../shared, the engine
   beside this file. No C library but what the compiler needs: DOS is called straight, because every KB is missing elsewhere (../GAME.md) */
#include <dos.h>
#include <conio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "sim.h"
#include "input.h"
#include "../../screen/vid.h"
#include "load86.h"
#include "main86.h"
#include "sums86.h"
u8 dict, nerf; u16 nseed; void nerf_start(void) {} s16 nerf_place(const Play *q) { (void)q; return 0; } void nerf_finish(void) {}
const char *const lexlist[] = {"NWL23", "CSW24"}; const u8 nlex = 2; static const u16 lexkb[2] = {297, 414}, lexsum[2] = {SUM_NWL23, SUM_CSW24};
/* the plays for the review: one place for each of the person's turns, and one for a turn of MAGPIE's */
static Best bests[MAXTURNS / 2 + 1]; static u8 none;          /* none: a list of 0 plays */ static u8 other = 255; static Kept VDATA kepts[(MAXTURNS + 1) / 2];
Best *best_of(u8 n) { return whose(n) == you ? bests + (n >> 1) : n == other ? bests + MAXTURNS / 2 : (Best *)&none; }
void best_claim(u8 n) { if (whose(n) == you || n == other) return; if (other < G.n && whose(other) != you) G.t[other].rank = 0; other = n; }
void best_keep(u8 n) { (void)n; }
void v_kept(Kept *k, u8 i, u8 save) { if (save) kepts[i] = *k; else *k = kepts[i]; }
/* ---- the time, from the BIOS's count of ticks, 18.2065 a second ---- */
static u32 ticks(void) { static u32 last, base; u32 t; _disable(); t = *(volatile u32 __far *)MK_FP(0x40, 0x6C); _enable(); if (t < last) base += 0x1800B0UL; last = t; return t + base; }
u16 v_ticks(void) { static u32 last, sum; static u8 on; u32 t = ticks(); if (!on) { on = 1; last = t; } sum += (t - last) * 215976UL; last = t; return (u16)(sum >> 16); }         /* 60ths: 3.29553 a tick, in 65536ths */
u32 now_ms(void) { return ticks() * 55; }
u16 newseed(void) { u16 t = (u16)ticks(); outp(0x43, 0); t ^= inp(0x40); t ^= (u16)(inp(0x40) << 8);
#ifdef ROBOT
  if (robot_seed) return robot_seed;
#endif
  return t | 1; }
/* ---- during a search, twice a second ---- */
void working(void) { static u16 n; static u8 k; extern volatile u16 goal; if (side == P_SUM && phase == 2) { if (sim.n != n && ++k > 5) { k = 0; n = sim.n; s_start(); s_str("SIMMING. "); s_num(sim.turn + 1, 0); s_str(": "); s_num(n, 0); s_str(" OF "); s_num(goal, 0); say(line, 3); panel_msg(); sim_bar(); } return; }
  if (G.timed && !G.over) { static u8 half; if (half ^= 1) clock_show(); } }
/* ---- memory ---- */
#ifdef ROBOT
extern u16 robot_room;
#define MOSTWORK robot_room
#else
#define MOSTWORK 65520U
#endif
u16 workroom; static u8 keptown; static u16 keptseg; u8 VDATA *kept_room;
static u16 dosroom(u16 bytes) { unsigned s; return _dos_allocmem((bytes + 15U) >> 4, &s) ? 0 : s; }
static void kept_at(u16 seg) { kept_room = seg ? (u8 VDATA *)MK_FP(seg, 0) : 0; vid_epoch++; }
static void rooms(void) { unsigned most; keptown = 0; if (MOSTWORK == 65520U && _dos_allocmem(0xFFFF, &most) && most > (65520U >> 4) + (KEEP >> 4) + 2 && (keptseg = dosroom(KEEP)) != 0) keptown = 1; workroom = tables_work(MOSTWORK);
#ifdef ROBOT
  { extern u8 robot_junk; if (workroom && robot_junk) { u16 i; u8 __far *q = (u8 __far *)MK_FP(preseg, 0); for (i = 0; i < workroom; i++) q[i] = (u8)(robot_junk + i * 37); } }   /* DOS gives memory as it was left; an emulator's may be all zeros */
  if (MOSTWORK != 65520U) { extern u16 robot_guard; if (robot_guard) _dos_freemem(robot_guard); robot_guard = dosroom(1024); if (robot_guard) _fmemset(MK_FP(robot_guard, 0), 0xA5, 1024); }
#endif
  kept_at(keptown ? keptseg : workroom >= KEEP ? preseg : 0); }
/* a search has gone over the table of beginnings, where the squares ready drawn are kept if they have no room of their own */
void searched(void) { if (!keptown) vid_epoch++; }
/* ---- files ---- */
static u8 drives(void) { u16 r[5]; bios86(0x11, r); return r[0] & 1 ? (u8)(r[0] >> 6 & 3) + 1 : 0; }
static char pname[2][84]; static u8 homedisk;     /* homedisk: the letter of the program's drive */
static u8 is_there(const char *n) { int h; if (!opened(n, &h)) return 0; _dos_close(h); return 1; }
/* a file beside the program, or on the other floppy */
static u8 look(char *to, const char *name) { strcpy(to, dir); strcat(to, name); if (is_there(to)) return 1; if (homedisk > 'B' || drives() < 2) return 0; to[0] = homedisk == 'A' ? 'B' : 'A'; to[1] = ':'; strcpy(to + 2, name); if (is_there(to)) return 1; strcpy(to, dir); strcat(to, name); return 0; }
static u8 find(char *to, const char *lex, const char *ext) { char n[14]; strcpy(n, lex); strcat(n, ext); return look(to, n); }
u8 lex_there(u8 i) { char n[84]; return find(n, lexlist[i], ".LV8"); }
static u16 allkb; static void told(u16 kb) { if (kb > allkb) kb = allkb; s_start(); s_str("READING "); s_num(kb, 0); s_str(" OF "); s_num(allkb, 0); s_str(" KB"); say(line, 3); read_at = kb; read_of = allkb; panel_msg(); }
static u8 waitkey(const char *a) { Event e; say(a, 2); panel_msg(); while (in_get(&e)) ; for (;;) if (in_get(&e) && e.type == IN_KEY) { if (e.key == KEY_ESC) return 0; if (e.key == KEY_ENTER) { say("READING", 3); panel_msg(); return 1; } } }
static const char *lastname(const char *p) { const char *n = p; static char b[14]; for (; *p; p++) if (*p == ':' || *p == '\\') n = p + 1; strcpy(b, n); return b; }
static u8 asked(const char *part) { return homedisk <= 'B' && waitkey(part[strlen(part) - 1] == '2' || part[strlen(part) - 1] == 'W' ? "DISK 2, THEN ENTER" : "DISK 1, THEN ENTER") && (look((char *)part, lastname(part)), 1); }         /* in whichever drive it was put */
u8 load_words(u8 lex) { const char *p[3]; u8 r; char n[84]; tables_free(); if (keptown) { _dos_freemem(keptseg); keptown = 0; } kept_at(0); allkb = lexkb[lex]; tables_tell = told; tables_sum = 0; p[0] = pname[0]; p[1] = p[2] = 0; dict = lex;
  find(n, lexlist[lex], ".LV8"); r = tables_leaves(n, asked); if (r) goto bad;
  /* the words are one file, .PDW, or two for floppies, .PD1 on the program's and .PD2 */
  if (find(pname[1], lexlist[lex], ".PD1")) { strcpy(pname[0], pname[1]); find(pname[1], lexlist[lex], ".PD2"); p[1] = pname[1]; } else find(pname[0], lexlist[lex], ".PDW");
  r = tables_words(p, asked, 0); if (!r && tables_sum != lexsum[lex]) r = 3; if (r) goto bad; while (homedisk <= 'B' && !lex_there(lex)) if (!waitkey("DISK 1 AGAIN, ENTER")) break;
  rooms(); if (!workroom) { r = 1; goto bad; } lexname = lexlist[lex]; notice = 0; return 1;
bad: tables_free(); kept_at(0); notice = r == 1 ? "TOO LITTLE MEMORY" : r == 2 ? "A FILE IS MISSING" : "A FILE IS DAMAGED"; return 0; }
/* ---- fonts: only those of the mode in use are in memory (tools/mkfnt.py) ---- */
static u16 fontseg; u8 fonts_for(u8 m) { char n[84]; int h; unsigned k = 0; u16 z, to; static u8 have = 255; union REGS r; if (m == have) return 1; strcpy(n, dir); strcat(n, "MAGPIE.FNT"); if (_dos_open(n, O_RDONLY, &h)) return 0; z = fontsat[m + 1] - fontsat[m];
  to = preseg && workroom >= z ? preseg : fontseg; if (to == preseg) searched(); r.x.ax = 0x4200; r.x.bx = h; r.x.cx = 0; r.x.dx = fontsat[m]; intdos(&r, &r); if (_dos_read(h, MK_FP(to, 0), z, &k)) k = 0; _dos_close(h); if (k != z) return 0; if (to != fontseg) _fmemcpy(MK_FP(fontseg, 0), MK_FP(to, 0), z); fonts_set(m, fontseg); have = m; return 1; }
/* ---- */
static void out(const char *s) { union REGS r; for (; *s; s++) { r.h.ah = 2; r.h.dl = *s; intdos(&r, &r); } }
void __interrupt __far crit86(void); void __interrupt __far brk86(void); void restart86(void); extern u8 __far critans;
/* the command line out of the PSP, and the program's own name behind the environment (from DOS 3); the library's way of it takes 2 KB */
static char argbuf[128], *argv_[12]; static int args(void) { u8 __far *p = (u8 __far *)MK_FP(_psp, 0x80); char *o = argbuf; int c = 1, i, n = *p; static char me[72]; if (_osmajor >= 3) { u16 e = *(u16 __far *)MK_FP(_psp, 0x2C); char __far *q = (char __far *)MK_FP(e, 0); while (q[0] || q[1]) q++; q += 4; for (i = 0; i < 71 && q[i]; i++) me[i] = q[i]; } argv_[0] = me;
  for (i = 1; i <= n && i < 127; ) { while (i <= n && p[i] <= ' ') i++; if (i > n || c == 11) break; argv_[c++] = o; while (i <= n && p[i] > ' ') *o++ = p[i++]; *o++ = 0; } return c; }
int main(void) { u8 m, k, boot = 0; int i, c = args(); char **v = argv_; unsigned dr; files_dir(v[0]); for (i = 1; i < c; i++) if (!strcmp(v[i], "/BOOT")) { boot = 1; for (k = (u8)i; k < c - 1; k++) v[k] = v[k + 1]; c--; i--; }
  if (dir[0] && dir[1] == ':') homedisk = dir[0]; else { _dos_getdrive(&dr); homedisk = (u8)(dr + 'A' - 1); } if (homedisk >= 'a') homedisk -= 32; slow_disk = homedisk <= 'B';
  args_read(c, v); if (arg_help) { out(arg_text); return 1; } critans = _osmajor >= 3 ? 3 : 0; _dos_setvect(0x24, crit86); _dos_setvect(0x23, brk86);
#ifdef ROBOT
  robot_start();
#endif
  opt_load(); if (!vid_detect()) { out("MAGPIE needs a graphics card: CGA, Hercules, EGA or VGA\r\n"); return 1; } if (!lex_there(opt.lex) && lex_there(1 - opt.lex)) opt.lex = 1 - opt.lex; if (!lex_there(opt.lex)) { out("The words are not there: NWL23.LV8 and NWL23.PDW, or CSW24's, belong beside MAGPIE.EXE\r\n"); return 1; }
  { u16 z = 0; for (k = 0; k < NMODES; k++) if ((vid.modes >> k & 1) && fontsat[k + 1] - fontsat[k] > z) z = fontsat[k + 1] - fontsat[k]; fontseg = dosroom(z); if ((keptseg = dosroom(KEEP)) != 0) keptown = 1; if (!fontseg) { out("Too little memory\r\n"); return 1; } }
  kept_at(keptseg); vid.light = opt.light; m = opt.mode < NMODES && (vid.modes >> opt.mode & 1) ? opt.mode : vid_best(); if (!fonts_for(m)) { out("MAGPIE.FNT belongs beside MAGPIE.EXE\r\n"); return 1; }
  in_start(!arg_nomouse); clock_start(); if (!mode_try(m)) { limit_end(); out("No screen mode could be set\r\n"); return 1; }
  app(); in_end(); limit_end(); vid_leave();
#ifdef ROBOT
  robot_end();
#endif
  if (boot) { u16 r[5]; out("MAGPIE has ended. Press a key to start the computer again\r\n"); r[0] = 0; bios86(0x16, r); *(u16 __far *)MK_FP(0x40, 0x72) = 0x1234; restart86(); }
  return 0; }
