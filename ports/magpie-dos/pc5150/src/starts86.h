/* The squares a word may start on, the best bound first, near enough: a list for every 2 points, the last put in first out */
#define MAXSTART 255
#ifndef STATIC
#define STATIC static    /* gen86.asm fills them */
#endif
STATIC u8 stsq[MAXSTART], stdir[MAXSTART], stnext[MAXSTART], sthead[256]; STATIC s16 stb[MAXSTART];
#ifdef GAME                      /* twice a second: the clocks on the screen (clock86.c) */
extern volatile u8 beat; void think_tick(void);
#define BEAT if (beat) { beat = 0; think_tick(); }
#else
#define BEAT
#endif
#ifdef GAME
void searched(void);           /* main86.c: squares kept ready drawn in the table of beginnings are gone */
#else
#define searched()
#endif
static void starts_clear(void) { searched(); memset(sthead, 255, sizeof sthead); }
static void start_put(u8 n, u8 d, u8 i, s16 b) { u8 h = b <= 0 ? 0 : b >= 4096 ? 255 : (u8)(b >> 4); stsq[n] = i; stdir[n] = d; stb[n] = b; stnext[n] = sthead[h]; sthead[h] = n; }
static void starts_run(void) { u8 h = 255, b; for (;; h--) { for (b = sthead[h]; b != 255; b = stnext[b]) { BEAT if (simcut) return; if (stb[b] > thresh) start86(stdir[b], stsq[b]); } if (!h || (s16)(h << 4) <= thresh) return; } }
