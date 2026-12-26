/* See nspire.h. Written from the hardware's and Ndless's published facts; no Ndless library code is in here. */
#include "nspire.h"
typedef unsigned long u32; typedef unsigned short u16; typedef unsigned char u8;
#define R32(a) (*(volatile u32 *)(a))
#define R16(a) (*(volatile u16 *)(a))
#define CLOCK 0x900C0000        /* SP804 timers at 32768 Hz: this one is ours to count with, the next is the OS's tick, borrowed to sleep */
#define TICK 0x900D0000
#define INTS 0xDC000000         /* PL190: +10 enable, +14 disable */
#define TICKINT (1UL << 19)
#define LCD565 0

static void (*blit)(const void *);
static u32 clock0, clockctl, slept; static int clockok, started;
static char path[512]; static int dirlen;
static void *blocks;

static u32 now(void) { return clockok ? clock0 - R32(CLOCK + 4) : slept; }
unsigned long ns_ticks(void) { return now(); }

int ns_start(char **argv)
{
	int i; const char *p = argv && argv[0] ? argv[0] : "";
	for (i = 0; p[i] && i < (int)sizeof path - 1; i++) if ((path[i] = p[i]) == '/') dirlen = i + 1;
	if (nl_rev() < 2004 || !nl_lcd_init(LCD565) || !(blit = nl_lcd_blit(LCD565))) return 0;
	clockctl = R32(CLOCK + 8);
	R32(CLOCK + 0x80) = 10;         /* its source: 32768 Hz */
	R32(CLOCK + 8) = 0x82;          /* on, 32 bits, free running, no prescaler, no interrupt */
	clock0 = R32(CLOCK + 4);
	for (i = 0; i < 1000000 && !clockok; i++) clockok = R32(CLOCK + 4) != clock0;     /* if it stands still, time is the sum of the sleeps */
	started = 1; return 1;
}

void ns_stop(void)
{
	void *b;
	while ((b = blocks)) { blocks = *(void **)b; os_free(b); }
	if (!started) return;
	started = 0; R32(CLOCK + 8) = clockctl; nl_lcd_init(-1);
}

void ns_blit(const unsigned short *px) { blit(px); }

void ns_sleep(unsigned long ticks)
{
	u32 ctl = R32(TICK + 8), load = R32(TICK), ints = R32(INTS + 0x10);
	if (!ticks) return;
	R32(TICK + 8) = 0; R32(TICK + 12) = 1; R32(TICK) = ticks;
	R32(INTS + 0x14) = ~TICKINT; R32(INTS + 0x10) = TICKINT;        /* only this may wake the CPU */
	R32(TICK + 8) = 0xE3;           /* on, interrupt, 32 bits, one shot */
	while (!(R32(TICK + 0x10) & 1)) cpu_wait();
	R32(INTS + 0x14) = ~0UL;
	R32(TICK + 8) = 0; R32(TICK + 12) = 1; R32(TICK + 8) = ctl & 0x7F; R32(TICK) = load; R32(TICK + 8) = ctl;
	R32(INTS + 0x10) = ints; slept += ticks;
}

void ns_until(unsigned long tick) { long d = (long)(tick - now()); if (d > 0) ns_sleep(d); }

#define ROW(r) R16(0x900E0000 + (r))
int ns_key(int k) { return (ROW(k >> 16) & k & 0xFFFF) != 0; }
static const u32 letters[26] = { NK(0x18,0x40), NK(0x18,0x20), NK(0x18,0x10), NK(0x18,4), NK(0x18,2), NK(0x18,1), NK(0x16,0x40), NK(0x16,0x20), NK(0x16,0x10),
	NK(0x16,4), NK(0x16,2), NK(0x16,1), NK(0x14,0x40), NK(0x14,0x20), NK(0x14,0x10), NK(0x14,4), NK(0x14,2), NK(0x14,1),
	NK(0x12,0x40), NK(0x12,0x20), NK(0x12,0x10), NK(0x12,4), NK(0x12,2), NK(0x12,1), NK(0x10,0x40), NK(0x10,0x20) };
static const u32 digits[10] = { NK(0x10,0x80), NK(0x12,0x80), NK(0x1C,0x10), NK(0x12,8), NK(0x14,0x80), NK(0x1A,0x40), NK(0x14,8), NK(0x16,0x80), NK(0x1C,0x40), NK(0x16,8) };
int ns_letter(void) { int i; for (i = 0; i < 26; i++) if (ns_key(letters[i])) return i + 1; return 0; }
int ns_digit(void) { int i; for (i = 0; i < 10; i++) if (ns_key(digits[i])) return i; return -1; }
int ns_on(void) { return nl_hwsubtype() == 2 ? !(R32(0x90140810) & 0x100) : !(R32(0x900B0028) & 0x10); }

int ns_pad(NsPad *p)
{
	u8 b[11]; static int w, h; static const char page10 = 0x10, page4 = 4;
	memset(p, 0, sizeof *p);
	if (!w) {
		if (!os_touch_write(255, 255, &page10)) return 0;
		if (os_touch_read(4, 7, b)) { w = b[0] << 8 | b[1]; h = b[2] << 8 | b[3]; }
		os_touch_write(255, 255, &page4);
		if (!w || !h) { w = 0; return 0; }
	}
	if (!os_touch_read(0, 10, b)) return 0;
	p->touch = b[0] != 0; p->click = b[10] != 0; p->x = b[2] << 8 | b[3]; p->y = b[4] << 8 | b[5]; p->w = w; p->h = h; return 1;
}
int ns_zone(const NsPad *p)
{
	static const u8 z[9] = { NP_DOWNLEFT, NP_DOWN, NP_DOWNRIGHT, NP_LEFT, NP_MIDDLE, NP_RIGHT, NP_UPLEFT, NP_UP, NP_UPRIGHT };
	int x, y; if (!p->touch && !p->click) return NP_NONE;
	x = 3 * p->x > p->w ? 3 * p->x < 2 * p->w ? 1 : 2 : 0; y = 3 * p->y > p->h ? 3 * p->y < 2 * p->h ? 1 : 2 : 0; return z[y * 3 + x];
}
int ns_any(void)
{
	NsPad p; int r; for (r = 0x10; r < 0x20; r += 2) if (ROW(r) & 0x7FF) return 1;
	return ns_on() || (ns_pad(&p) && p.click);
}

static const char *full(const char *name) { int i; for (i = 0; name[i] && dirlen + i < (int)sizeof path - 1; i++) path[dirlen + i] = name[i]; path[dirlen + i] = 0; return path; }
long ns_load(const char *name, void *to, long max) { void *f = os_fopen(full(name), "rb"); long n; if (!f) return -1; n = os_fread(to, 1, max, f); os_fclose(f); return n; }
int ns_save(const char *name, const void *from, long n) { void *f = os_fopen(full(name), "wb"); int ok; if (!f) return 0; ok = os_fwrite(from, 1, n, f) == (u32)n; return !os_fclose(f) && ok; }
void *ns_alloc(unsigned long n)
{
	u8 *b = os_malloc(n + 36), *a; if (!b) return 0;
	*(void **)b = blocks; blocks = b; a = (u8 *)(((u32)b + 35) & ~31UL); return memset(a, 0, n);
}
