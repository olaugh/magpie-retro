/* The squares a word may start on, the best bound first, near enough: a list for every 2 points, the last put in first out */
#define MAXSTART 255
u8 __at(0xB800) stsq[256]; u8 __at(0xB900) stdir[256]; u8 __at(0xBA00) stnext[256]; u8 __at(0xBB00) sthead[256]; u8 __at(0xBC00) stbl[256]; u8 __at(0xBD00) stbh[256]; u8 stn;
static void start86(u8 d, u8 i);
static void start_put(u8 d, u8 i, s16 b) { u8 h, n; if (stn == MAXSTART) { start86(d, i); return; } n = stn++; h = b <= 0 ? 0 : b >= 4096 ? 255 : (u8)(b >> 4); stsq[n] = i; stdir[n] = d; stbl[n] = (u8)b; stbh[n] = (u8)((u16)b >> 8); stnext[n] = sthead[h]; sthead[h] = n; }
static void starts_run(void) { u8 h = 255, b; for (;; h--) { for (b = sthead[h]; b != 255; b = stnext[b]) { if (simcut) return; if ((s16)((u16)stbh[b] << 8 | stbl[b]) > thresh) start86(stdir[b], stsq[b]); } if (!h || (s16)((u16)h << 4) <= thresh) return; } }
