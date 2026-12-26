/* MAGPIE for the Pentium MMX: starts and ends the program, finds room for the review, reads the words with a progress line. The game itself is in ../shared */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "sim.h"
#include "heat.h"
#include "input.h"
#include "../screen/vid.h"
#include "data.h"
#include "wmp.h"
/* hot tables first: linked and touched before the word map is read, they lie in the first 64 MB, which a 430TX caches */
static Best bests[MAXTURNS]; Best *best_of(u8 n) { return bests + n; } void best_keep(u8 n) { (void)n; }
static Kept kepts[2][(MAXTURNS + 1) / 2]; void v_kept(Kept *k, u8 at_, u8 save) { Kept *o = &kepts[you][at_]; if (save) *o = *k; else *k = *o; }
/* the heat maps: 77 KB for each of the person's turns that is simulated, and one for MAGPIE's. Taken when first wanted, so behind the word map; only from real memory: with none left there is no map */
Heat *heat_room(u8 n) { static Heat *room[MAXTURNS + 1]; static u8 none; u8 i = watching ? n : whose(n) == you ? n >> 1 : (MAXTURNS + 1) / 2; if (!room[i] && !none) { if (free_ram() < 0x100000UL || !(room[i] = (Heat *)calloc(1, sizeof(Heat)))) none = 1; } return room[i]; }
const char *const lexlist[] = {"NWL23", "CSW24"}; const u8 nlex = 2;
u16 v_ticks(void) { static u32 last; static unsigned long long t; u32 n = now_us(); t += (u32)(n - last); last = n; return (u16)(t * 3 / 50000); }
u16 newseed(void) { static u16 k; const char *e = getenv("SEED"); if (e) return (u16)(atoi(e) + k++); { u32 t = now_us();
#ifdef __DJGPP__
  { u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); t ^= lo ^ lo >> 7 ^ hi << 9; }
#endif
  return (u16)(t ^ t >> 16) | 1; } }
void working(void) { }
u8 lex_there(u8 i) { return data_there(lexlist[i], "LEX"); }
u8 data_stop, loading;          /* loading: the files are being read, Esc leaves the word map out */
static void progress(u32 done, u32 all) { static u32 t0; char b[40]; Event e; u32 t = now_ms(); 
#ifdef ROBOT
  { extern void robot_reading(void); static u8 once; if (!once && done > all / 5 * 3) { once = 1; read_at = (u16)(done >> 12); read_of = (u16)(all >> 12); sprintf(b, "READING %u OF %u MB", (unsigned)(done >> 20), (unsigned)(all >> 20)); say(b, 3); show(); robot_reading(); } }
#endif
  if (t - t0 < 200 && done < all) return; t0 = t; if (loading) { while (in_get(&e)) if (e.type == IN_KEY && e.key == KEY_ESC) data_stop = 1; } sprintf(b, "READING %u OF %u MB", (unsigned)(done >> 20), (unsigned)(all >> 20)); say(b, 3); read_at = (u16)(done >> 12); read_of = (u16)(all >> 12); show(); }
u8 load_words(u8 lex) { static char name[24], note[48]; u8 ok; data_stop = 0; loading = 1; ok = data_load(lexlist[lex], !arg_nomap, progress); loading = 0; if (!ok) return 0; sprintf(name, "%s, WORD %s", lexlist[lex], wmp_on ? "MAP" : "GRAPH"); lexname = name; note[0] = 0; if (!wmp_on && map_note[0]) { char *p; strncpy(note, map_note, 47); for (p = note; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32; } notice = note; return 1; }
int main(int c, char **v) { u8 m; now_init(); files_dir(v[0]); data_dir = dir; args_read(c, v); if (arg_help) { printf("%s", arg_text); return 1; }
#ifdef ROBOT
  if (getenv("DATA")) data_dir = getenv("DATA");
#endif
  memset(bests, 0, sizeof bests); memset(kepts, 0, sizeof kepts); opt_load(); vid_banked = arg_banked; if (!vid_detect()) { printf("MAGPIE needs a graphics card: CGA, Hercules, EGA or VGA\n"); return 1; } if (!lex_there(opt.lex) && lex_there(1 - opt.lex)) opt.lex = 1 - opt.lex; if (!lex_there(opt.lex)) { printf("The words are not there: NWL23.LEX, .LVS and .WK, or CSW24, belong beside the program\n"); return 1; }
  vid.light = opt.light; m = opt.mode < NMODES && (vid.modes >> opt.mode & 1) ? opt.mode : vid_best(); in_start(!arg_nomouse); if (m >= NMODES || !mode_try(m)) { for (m = NMODES; m--; ) if ((vid.modes >> m & 1) && mode_try(m)) break; if (m >= NMODES) { printf("No screen mode could be set\n"); return 1; } }
  app(); in_end(); vid_leave();
#ifdef ROBOT
  { extern int robot_end(void); return robot_end(); }
#endif
  return 0; }
