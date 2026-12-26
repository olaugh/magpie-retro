/* The SDK against itself, for the mock; it would run on a calculator too, but the times and keys it waits for come from selftest.keys */
#include "nspire.h"
typedef unsigned long u32; typedef unsigned char u8;
static int fails; static u32 rs = 1; static u32 R(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static void check(int ok, const char *s) { if (!ok) { fails++; os_puts(s); } }
static u8 a[700], b[700], c[700];
static void divide(void)
{	/* against multiplication: volatile keeps the compiler from working them out */
	int i; for (i = 0; i < 20000; i++) { volatile u32 n = R() >> (R() & 31), d = (R() >> (R() & 31)) | 1; u32 q = n / d, r = n % d; volatile long sn = (long)R() >> (R() & 31), sd = (long)R() >> (R() & 31); long sq, sr;
		if (q * d + r != n || r >= d || (unsigned long long)q * d > n) { check(0, "unsigned division"); return; }
		if (!sd) continue; if (sd == -1 && sn == (long)0x80000000) continue; sq = sn / sd; sr = sn % sd;
		if (sq * sd + sr != sn || (sr && (sr < 0) != (sn < 0)) || (sr < 0 ? 0UL - sr : (u32)sr) >= (sd < 0 ? 0UL - sd : (u32)sd)) { check(0, "signed division"); return; } }
}
static void memory(void)
{
	int i, j; volatile u8 *va = a, *vb = b; for (i = 0; i < 4000; i++) { int n = R() % 200, x = R() % 300, y = i & 1 ? R() % 300 : x + (int)(R() % 40) - 20, v = R(); if (y < 0) y = 0;
		for (j = 0; j < 700; j++) va[j] = vb[j] = R(); 
		if (i % 3 == 0) { for (j = 0; j < n; j++) vb[y + j] = v; check(memset(a + y, v, n) == a + y, "memset result"); }
		else if (i % 3 == 1) { for (j = 0; j < n; j++) ((volatile u8 *)c)[j] = vb[x + j]; for (j = 0; j < n; j++) vb[y + j] = ((volatile u8 *)c)[j]; check(memmove(a + y, a + x, n) == a + y, "memmove result"); }
		else { for (j = 0; j < 700; j++) ((volatile u8 *)c)[j] = R(); for (j = 0; j < n; j++) vb[y + j] = c[x + j]; check(memcpy(a + y, c + x, n) == a + y, "memcpy result"); }
		for (j = 0; j < 700; j++) if (va[j] != vb[j]) { check(0, i % 3 == 0 ? "memset" : i % 3 == 1 ? "memmove" : "memcpy"); return; } }
}
static void files(void)
{
	int i; long n; for (i = 0; i < 700; i++) a[i] = R(); check(ns_save("self.tns", a, 700), "ns_save"); check(ns_load("none.tns", b, 700) == -1, "a file that is not there");
	memset(b, 0, 700); n = ns_load("self.tns", b, 700); check(n == 700, "ns_load length"); for (i = 0; i < 700; i++) if (a[i] != b[i]) { check(0, "what was read"); break; }
	check(ns_load("self.tns", b, 10) == 10, "a short read"); check(ns_save("self.tns", a, 5) && ns_load("self.tns", b, 700) == 5, "written shorter");
}
static void when(int frames) { ns_until(frames * 546UL + 273); }
static void leave(int deep) { volatile int x[50]; x[deep] = deep; if (deep) leave(deep - 1); exit(x[0]); }
int main(int argc, char **argv)
{
	NsPad p; u32 t, u; void *m; int i, late = 0;
	if (!ns_start(argv)) return 1;
	when(45); check(ns_letter() == 1 && ns_digit() == -1 && ns_key(NK(0x18, 0x40)) && ns_any(), "A down");
	when(75); check(!ns_letter() && ns_digit() == 5, "5 down");
	when(105); check(ns_pad(&p) && p.click && ns_zone(&p) == NP_UP && p.w == 2918 && p.h == 1890 && ns_any(), "pad: up"); check(ns_digit() == -1, "5 up");
	when(135); check(ns_pad(&p) && p.touch && !p.click && ns_zone(&p) == NP_LEFT && !ns_any(), "pad: touched left");
	when(165); check(ns_on() && ns_any(), "ON down"); when(195); check(!ns_on() && !ns_any(), "nothing down");
	for (i = 0; i < 40; i++) { t = ns_ticks(); ns_sleep(546); u = ns_ticks() - t; if (u < 546) check(0, "woke early"); late += u > 700; } check(late < 10, "woke late");
	t = ns_ticks(); ns_until(t - 5); check(ns_ticks() - t < 300, "ns_until in the past");
	m = ns_alloc(1000001); check(m && !((u32)m & 31) && !((u8 *)m)[1000000], "ns_alloc"); check(!ns_alloc(100000000), "more memory than there is");
	divide(); memory(); files();
	os_puts(fails ? "selftest: FAILED" : "selftest: all good"); ns_stop(); if (fails) exit(1); leave(3); return 0;
}
