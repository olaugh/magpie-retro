/* times test/formats.s on whole tables. Files at D68AT, P4AT (tools/sizes), ACDAT */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned long u32; typedef long s32;
#define CLK (*(volatile u32 *)0xFF0008)
static void put_c(char c) { *(volatile u8 *)0xFF0000 = c; } static void put_s(const char *s) { while (*s) put_c(*s++); } static void put_n(u32 v) { char b[12]; u8 i = 0; do { b[i++] = '0' + v % 10; v /= 10; } while (v); while (i) put_c(b[--i]); put_c(' '); }
u32 scan_d68(const u8 *, u32, u32), scan_p4(const u8 *, u32, u32), scan_acd(const u8 *, u32, u32), kids_d68(const u8 *, u32, const u8 *, u32), kids_p4(const u8 *, u32), kids_acd(const u8 *, u32, u32, u32, u32, u32, u32, const u8 *); static u8 ones[256];
static u32 le(const u8 *b) { return b[0] | (u32)b[1] << 8 | (u32)b[2] << 16 | (u32)b[3] << 24; }
static void say(const char *w, u32 k, u32 n, u32 sum) { put_s(w); put_n(k / n); put_s("clocks and "); put_n(k % n * 100 / n); put_s("hundredths an arc, sum "); put_n(sum); put_s("\n"); }
int main(void) { const u8 *d = (u8 *)D68AT + 4, *a = (u8 *)ACDAT; u8 *p = (u8 *)P4AT + 4; u32 n = *(u32 *)D68AT, m = *(u32 *)P4AT - 1, t, r, i; u16 j; u32 *q;
  for (j = 1; j < 256; j++) ones[j] = ones[j >> 1] + (j & 1);
  t = CLK; r = scan_d68(d + 1, n - 1, 1UL << 5); say("two planes, reading: ", CLK - t, n - 1, r); t = CLK; r = kids_d68(d, n, d + n + (n & 1), (n + 65535) & 0xFFFF0000UL); say("two planes, child: ", CLK - t, n, r);
  t = CLK; r = scan_p4(p, m, 1UL << 5); say("four bytes, reading: ", CLK - t, m, r); for (q = (u32 *)p, i = 0; i < m; i++) q[i] = q[i] & 0xFFFFFFUL ? q[i] + (u32)P4AT : q[i] | 0x80000000UL; t = CLK; r = kids_p4(p, m); say("four bytes, child: ", CLK - t, m, r);
  { u32 nodes = le(a + 12), pop = le(a + 20), esc = le(a + 24), ab = a[6], pb = 256, eb = (pb + pop * ab + 7) & ~7UL, bm = ((eb + esc * ab + 7) & ~7UL) >> 3, di = bm + (nodes + 7) / 8, rb = (di + ((nodes + 63) / 64 + 1) * 4) * 8; if (a[7] != 19 || ab != 18) { put_s("not 19 bits, 18\n"); return 1; } n = nodes;
    t = CLK; r = scan_acd(a + (rb >> 3), n, 1UL << 5); say("acdawg, reading: ", CLK - t, n, r); t = CLK; r = kids_acd(a, n, pb, eb, bm, di, rb, ones); say("acdawg, child: ", CLK - t, n, r); }
  return 0; }
