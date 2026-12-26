/* Fills the screen and waits for a key. The corners tell which way up it is: red top left, green top right, blue bottom left, white bottom right.
   A white line runs down once in 4 seconds at 60 pictures a second: the clock */
#include "nspire.h"
static void box(unsigned short *p, int x, int y, int w, int h, unsigned short c) { int i; for (p += y * LCD_W + x; h--; p += LCD_W) for (i = 0; i < w; i++) p[i] = c; }
static const struct { short x, y; unsigned short c; } corner[4] = { { 0, 0, RGB(255, 0, 0) }, { 288, 0, RGB(0, 255, 0) }, { 0, 208, RGB(0, 0, 255) }, { 288, 208, RGB(255, 255, 255) } };
static const char *const word[] = { "hello: start", "hello: end" };     /* pointers in the data: they need relocating */
int main(int argc, char **argv)
{
	unsigned short *px; unsigned long next, frame; int i, up = 0;
	if (!ns_start(argv)) return 1;
	os_puts(word[0]); px = ns_alloc(LCD_W * LCD_H * 2);
	if (px) for (next = ns_ticks(), frame = 0; ; frame++) {
		for (i = 0; i < LCD_H; i++) box(px, 0, i, LCD_W, 1, RGB(20, 60 + i / 2, 160 - i / 3));
		for (i = 0; i < 4; i++) box(px, corner[i].x, corner[i].y, 32, 32, corner[i].c);
		box(px, 40, frame % LCD_H, 240, 1, 0xFFFF);
		ns_blit(px); next += frame % 15 < 2 ? 547 : 546; ns_until(next);         /* 32768 / 60 */
		if (!ns_any()) up = 1; else if (up) break;      /* the key that started us must come up first */
	}
	ns_stop(); os_puts(word[1]); return 0;
}
