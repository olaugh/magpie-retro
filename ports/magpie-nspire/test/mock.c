/* Runs a .tns on qemu as Ndless would on a CX II: loads the Zehn file, gives the system calls and the registers our programs use at the calculator's
   addresses, plays keys from a script, saves pictures of the screen, and checks what the program leaves behind. It is OUR reading of Ndless's
   and Firebird's sources made into a test, neither of them: what we misread there, this gets wrong the same way.
   Arguments: FILE.tns FOLDER [SCRIPT]. Script lines, times in 1/60 s: "T key ROW BITS" (hex; 0 releases the row), "T pad X Y touch|click|up",
   "T on 0|1", "T shot FILE.ppm", "T quit" (ends the run: the program should have left by then) */
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
#define R32(a) (*(volatile u32 *)(a))
u32 semi(u32 op, void *arg); int run(void *entry, int argc, char **argv, u32 *out); void mmu_on(u32 *table); extern u32 vectors[], vectors_end[];
#define HEAP 0x10800004u
#define HEAPEND 0x12C00004u
#define LCD 0xA8000000u
#define TIMERS 0xF00E2000u      /* the real ones, uncached */
#define VIC 0xF0040000u

void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; if (!(((u32)d | (u32)s | n) & 3)) { u32 *x = d; const u32 *y = s; for (n /= 4; n--;) *x++ = *y++; } else while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { volatile u8 *a = d; while (n--) *a++ = c; return d; }
void __aeabi_memcpy(void *d, const void *s, unsigned long n) { memcpy(d, s, n); } void __aeabi_memset(void *d, unsigned long n, int c) { memset(d, c, n); }
void __aeabi_memcpy4(void *d, const void *s, unsigned long n) { memcpy(d, s, n); } void __aeabi_memclr(void *d, unsigned long n) { memset(d, 0, n); } void __aeabi_memclr4(void *d, unsigned long n) { memset(d, 0, n); }
static u32 len(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static void say(const char *s) { semi(4, (void *)s); }
static void num(u32 n, int hex) { char b[12]; int i = 11; b[11] = 0; if (hex) { do b[--i] = "0123456789ABCDEF"[n & 15]; while (n >>= 4); } else do { u32 q = 0, r = 0; int k; for (k = 31; k >= 0; k--) { r = r << 1 | (n >> k & 1); if (r >= 10) { r -= 10; q |= 1u << k; } } b[--i] = '0' + r; n = q; } while (n); say(b + i); }
static void quit(int code) { u32 a[2] = { 0x20026, code }; semi(0x20, a); for (;;) ; }
static int bad; static void wrong(const char *s, u32 v) { say("WRONG: "); say(s); say(" "); num(v, 1); say("\n"); bad++; }
void crash(int what, u32 at) { static const char *const n[] = { "", "undefined instruction", "prefetch abort", "data abort", "an IRQ came through", "system call not in the mock" }; u32 a, s; __asm__ volatile("mrc p15, 0, %0, c6, c0, 0\nmrc p15, 0, %1, c5, c0, 0" : "=r"(a), "=r"(s));
	say("CRASH: "); say(n[what]); say(" at "); num(at, 1); say(" (image + "); num(at - R32(0x7000), 1); say("), address "); num(a, 1); say(" status "); num(s, 1); say("\n"); quit(3); }

/* files, through qemu */
static u32 sopen(const char *p, int mode) { u32 a[3] = { (u32)p, mode, len(p) }; return semi(1, a); }
static u32 swrite(u32 f, const void *b, u32 n) { u32 a[3] = { f, (u32)b, n }; return n - semi(5, a); }
static u32 sread(u32 f, void *b, u32 n) { u32 a[3] = { f, (u32)b, n }; return n - semi(6, a); }
static u32 slen(u32 f) { return semi(0xC, &f); } static u32 sclose(u32 f) { return semi(2, &f); }
static char cmd[1024], *folder, *tns, *script; static u32 filesopen;
#define DOCS "/documents/"
static const char *host(const char *p) { static char b[600]; u32 i = 0, j; const char *d = DOCS; for (j = 0; d[j]; j++) if (p[j] != d[j]) { wrong("a path outside " DOCS, 0); return ""; }
	while (folder[i]) { b[i] = folder[i]; i++; } b[i++] = '/'; for (p += j; *p; p++) b[i++] = *p; b[i] = 0; return b; }
static u32 divu(u32 a, u32 b) { u32 q = 0, r = 0; int k; for (k = 31; k >= 0; k--) { r = r << 1 | (a >> k & 1); if (r >= b) { r -= b; q |= 1u << k; } } return q; }
static u32 s_fopen(const char *p, const char *m) { u32 f = sopen(host(p), *m == 'r' ? 1 : *m == 'w' ? 5 : 9); if (f == ~0u) return 0; filesopen++; return f + 0x1000; }
static u32 s_fread(void *b, u32 s, u32 n, u32 f) { return divu(sread(f - 0x1000, b, s * n), s); } static u32 s_fwrite(const void *b, u32 s, u32 n, u32 f) { return divu(swrite(f - 0x1000, b, s * n), s); }
static u32 s_fclose(u32 f) { filesopen--; return sclose(f - 0x1000); } static int s_unlink(const char *p) { u32 a[2]; const char *h = host(p); a[0] = (u32)h; a[1] = len(h); return semi(0xE, a) ? -1 : 0; }
static int s_puts(const char *s) { say(s); say("\n"); return 0; } static const char *s_docs(void) { return DOCS; }

/* memory: blocks of [size, used] and data. Addresses are 4 past a multiple of 8, as Ndless warns they may be, and full of rubbish */
static u32 heapused, heapmost;
static void *s_malloc(u32 n) { u32 *b = (u32 *)HEAP, want = ((n + 7) & ~7u) + 8; for (; (u32)b < HEAPEND; b = (u32 *)((u32)b + b[0])) if (!b[1] && b[0] >= want) { u32 i; if (b[0] > want + 16) { u32 *c = (u32 *)((u32)b + want); c[0] = b[0] - want; c[1] = 0; b[0] = want; }
	b[1] = n + 1; for (i = 2; i < b[0] / 4; i++) b[i] = 0xDEADBEEF; heapused += b[0]; if (heapused > heapmost) heapmost = heapused; return b + 2; } return 0; }
static void s_free(void *p) { u32 *b = p, *c; if (!p) return; b -= 2; if (!b[1]) { wrong("freed twice", (u32)p); return; } b[1] = 0; heapused -= b[0]; for (b = (u32 *)HEAP; (u32)b < HEAPEND; b = (u32 *)((u32)b + b[0])) while (!b[1] && (u32)(c = (u32 *)((u32)b + b[0])) < HEAPEND && !c[1]) b[0] += c[0]; }

/* screen, touchpad (the synaptics one behind Ndless's wrapper) */
static u32 blits, padx, pady, padstate, page = 4, lcdon;
static void blit565(const void *p) { if ((u32)p & 3) wrong("ns_blit: address", (u32)p); if (!lcdon) wrong("blit before lcd_init", 0); memcpy((void *)LCD, p, 320 * 240 * 2); blits++; }
static void *x_blit(int t) { return t == 0 ? blit565 : 0; }
static int x_init(int t) { if (t == -1) { lcdon = 0; R32(0xC0000018) = (R32(0xC0000018) & ~14u) | 12; return 1; } if (t) { wrong("lcd_init type", t); return 0; } lcdon = 1; R32(0xC0000018) = (R32(0xC0000018) & ~14u) | 12; return 1; }
static u32 x_rev(void) { return 2023; } static u32 x_sub(void) { return 2; }
static int s_tread(u32 a, u32 b, u8 *to) { u8 r[11]; if (page == 0x10) { if (a != 4 || b != 7) return 0; to[0] = 2918 >> 8; to[1] = 2918 & 255; to[2] = 1890 >> 8; to[3] = 1890 & 255; return 1; }
	if (b > 10 || a > b) return 0; memset(r, 0, 11); r[0] = padstate > 0; r[1] = padstate == 2 ? 100 : padstate ? 47 : 0; r[2] = padx >> 8; r[3] = padx; r[4] = pady >> 8; r[5] = pady; r[10] = padstate == 2; memcpy(to, r + a, b - a + 1); return 1; }
static int s_twrite(u32 a, u32 b, const u8 *v) { if (a != 255 || b != 255) return 0; page = *v; return 1; }

void *sys_table[400] = { [0] = s_fopen, [1] = s_fread, [2] = s_fwrite, [3] = s_fclose, [5] = s_malloc, [6] = s_free, [19] = s_unlink, [22] = s_puts, [75] = s_tread, [76] = s_twrite, [297] = s_docs };
void *ext_table[16] = { [6] = x_rev, [9] = x_sub, [13] = x_blit, [15] = x_init };

/* the script, run by a fast interrupt every 1/60 s of the program's clock */
static u32 ticks, nextat = ~0u; static char *sp;
static char *word(void) { char *s; while (*sp == ' ') sp++; s = sp; while (*sp && *sp != ' ' && *sp != '\n') sp++; if (*sp == ' ') *sp++ = 0; else if (*sp) *sp++ = 0; return s; }
static u32 val(const char *s, int hex) { u32 n = 0; for (; *s; s++) n = hex ? n << 4 | (*s <= '9' ? *s - '0' : (*s | 32) - 'a' + 10) : n * 10 + *s - '0'; return n; }
static void nextline(void) { while (*sp == '\n' || *sp == ' ') sp++; nextat = *sp ? val(word(), 0) : ~0u; }
static void shot(const char *f) { static u8 row[960]; u32 h, y, x; const u16 *p = (const u16 *)LCD; char b[600]; u32 i = 0; while (folder[i]) { b[i] = folder[i]; i++; } b[i++] = '/'; while ((b[i++] = *f++)) ;
	h = sopen(b, 5); if (h == ~0u) { wrong("cannot write the picture", 0); return; } swrite(h, "P6 320 240 255\n", 15);
	for (y = 0; y < 240; y++) { for (x = 0; x < 320; x++, p++) { row[x * 3] = *p >> 11 << 3 | *p >> 13; row[x * 3 + 1] = (*p >> 5 & 63) << 2 | (*p >> 9 & 3); row[x * 3 + 2] = (*p & 31) << 3 | (*p >> 2 & 7); } swrite(h, row, 960); } sclose(h); }
void script_tick(void) { R32(TIMERS + 0x2C) = 1; ticks++;
	while (nextat <= ticks) { char *w = word(); if (*w == 'k') { u32 r = val(word(), 1); *(volatile u16 *)(0x900E0000 + r) = val(word(), 1); } else if (*w == 'o') R32(0x90140810) = *word() == '1' ? 0x11 : 0x111;
		else if (*w == 'p') { padx = val(word(), 0); pady = val(word(), 0); w = word(); padstate = *w == 'c' ? 2 : *w == 't'; } else if (*w == 's') shot(word());
		else if (*w == 'q') { say("the script ended with the program still running, "); num(blits, 0); say(" pictures\n"); quit(4); } else { wrong("script word", 0); return; } nextline(); } }

static u32 table[4096] __attribute__((aligned(16384))), small[2][256] __attribute__((aligned(1024)));
static void mmu(void) { u32 i; for (i = 0; i < 4096; i++) table[i] = 0;
	for (i = 0; i < 16; i++) table[i] = i << 20 | 0xC1E;                                            /* the mock itself */
	for (i = 0; i < 64; i++) table[0x100 + i] = (0x01000000 + (i << 20)) | 0xC1E;                   /* 64 MB of SDRAM */
	table[0xA80] = 0x05000000 | 0xC12; table[0xC00] = 0x05100000 | 0xC12; table[0xDC0] = 0x05200000 | 0xC12;    /* screen memory; its controller and the interrupt controller: only memory */
	table[0xF00] = 0x10100000 | 0xC12;                                                              /* the board's own devices */
	table[0x900] = (u32)small[0] | 0x11; table[0x901] = (u32)small[1] | 0x11;
	small[0][0xA0] = 0x05300000 | 0xFF2; small[0][0xC0] = 0x101E2000 | 0xFF2; small[0][0xD0] = 0x101E3000 | 0xFF2; small[0][0xE0] = 0x05301000 | 0xFF2; small[1][0x40] = 0x05302000 | 0xFF2;
	mmu_on(table); }

static int flagsok(const u32 *fl, u32 n, const char *extra) { u32 i, vmin = 0, rmin = 0; int hww = 0; for (i = 0; i < n; i++) { u32 v = fl[i] >> 8; switch (fl[i] & 255) { case 8: say("mock: starts "); say(extra + v); say("\n"); break; case 0: vmin = v; break; case 2: rmin = v; break; case 4: case 6: if (!v) { wrong("refuses this model", fl[i]); return 0; } break; case 12: hww = v; } }
	if (62 < vmin || (62 == vmin && 2023 < rmin)) { wrong("wants a newer Ndless", vmin); return 0; } if (!hww) wrong("no flag for 240x320 panels: compatibility mode", 0); return 1; }

void host_main(void)
{
	u32 i, f, n, *z, at, *rel, nrel, meta, mem, out[10], a[2]; u8 *file, *base; char *p, *argv[2], path[300]; int ret;
	for (i = 0; vectors + i < vectors_end; i++) R32(i * 4) = vectors[i];
	mmu();
	for (i = 0; i < 0x4000 / 4; i++) R32(0x900E0000 + (i & 1023) * 4) = 0;
	R32(0x900A0000) = 0x202; R32(0x90140810) = 0x111; R32(0xC0000010) = LCD; R32(0xC0000018) = 0x1892D; R32(0xDC000010) = 0x00098000;
	R32(HEAP) = HEAPEND - HEAP; R32(HEAP + 4) = 0;
	a[0] = (u32)cmd; a[1] = sizeof cmd; semi(0x15, a); sp = cmd; word(); tns = word(); folder = word(); script = word();
	R32(TIMERS + 0x1008) = 0x62; R32(TIMERS + 0x1000) = 10000; R32(TIMERS + 0x1008) = 0xE2;             /* the OS's tick */
	R32(VIC + 0x10) = 1 << 5; R32(VIC + 0xC) = 1 << 4; R32(VIC + 0x10) = 1 << 4;
	if (*script) { f = sopen(script, 0); if (f == ~0u) { say("no script\n"); quit(2); } n = slen(f); sp = (char *)0x00900000; sread(f, sp, n); sp[n] = 0; sclose(f); nextline(); }
	f = sopen(tns, 1); if (f == ~0u) { say("no program\n"); quit(2); } n = slen(f); file = (u8 *)0x12D00000; sread(f, file, n); sclose(f);
	z = (u32 *)file; if (z[0] == 0x00475250) for (at = 0; at < 5120; at++) if (z[at] == 0x6E68655A && z[at + 1] == 1) { z += at; break; }
	if (z[0] != 0x6E68655A || z[1] != 1 || z[2] > z[6]) { say("not a Zehn file\n"); quit(2); }
	nrel = z[3]; rel = z + 8; meta = 32 + 4 * nrel + 4 * z[4] + z[5]; mem = z[6] - meta;
	if (!flagsok(rel + nrel, z[4], (char *)(rel + nrel + z[4]))) quit(2);
	base = s_malloc(mem); if (!base) { say("no memory for the program\n"); quit(2); }
	R32(0x7000) = (u32)base; if (!((u32)base & 7)) wrong("the mock's malloc should give 4 past 8", (u32)base);
	memcpy(base, (u8 *)z + meta, z[2] - meta); memset(base + z[2] - meta, 0, mem - (z[2] - meta));
	for (i = 0; i < nrel; i++) { u32 *w = (u32 *)(base + (rel[i] >> 8)); if (rel[i] & 255) { wrong("relocation type", rel[i]); quit(2); } if (rel[i] >> 8 >= mem) wrong("relocation outside", rel[i]); *w += (u32)base; }
	p = path; { const char *d = DOCS "magpie/"; char *q = tns, *l = tns; while (*d) *p++ = *d++; for (; *q; q++) if (*q == '/') l = q + 1; while ((*p++ = *l++)) ; }
	argv[0] = path; argv[1] = 0; n = heapused;
	if (*script) { R32(TIMERS + 0x28) = 0x62; R32(TIMERS + 0x20) = 546; R32(TIMERS + 0x28) = 0xE2; }
	__asm__ volatile("msr cpsr_c, #0x93");          /* Ndless masks IRQs; FIQs are the script's */
	{ u32 savedctl = R32(0x900D0008), savedload = R32(0x900D0000), savedclk = R32(0x900C0008);
	ret = run(base + z[7], 1, argv, out);
	__asm__ volatile("msr cpsr_c, #0xD3");
	say("mock: returned "); num(ret, 0); say(" after "); num(ticks, 0); say("/60 s, "); num(blits, 0); say(" pictures, most memory "); num(heapmost, 0); say("\n");
	for (i = 0; i < 8; i++) if (out[i] != 0x11110004 + i) wrong("a register was not kept: r", i + 4);
	if (out[8] != out[9]) wrong("sp", out[8]); if (heapused != n) wrong("memory not freed", heapused - n); if (filesopen) wrong("files left open", filesopen); if (lcdon) wrong("lcd_init(-1) missing", 0);
	if (R32(0x900D0008) != savedctl || R32(0x900D0000) != savedload) wrong("the OS's timer", R32(0x900D0008)); if (R32(0x900C0008) != savedclk) wrong("the second timer", R32(0x900C0008)); if (R32(0xC0000010) != LCD) wrong("screen address", 0); }
	quit(bad ? 1 : ret ? 5 : 0);
}
