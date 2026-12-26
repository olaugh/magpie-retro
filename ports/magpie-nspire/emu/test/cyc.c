#include "nspsys.h"
extern const struct { unsigned (*f)(void); unsigned want; const char *name; } cases[]; extern const unsigned ncases;
static void num(unsigned x) { char b[12]; int i = 11; b[11] = 0; do b[--i] = '0' + x % 10; while (x /= 10); sys_puts(b + i); }
int main(void) { unsigned i, bad = 0; for (i = 0; i < ncases; i++) { unsigned c = cases[i].f(), w = cases[i].want * 64; int d = c - w; int ok = d <= 2 && d >= -2; if (!ok) bad++; sys_puts(ok ? "      " : "WRONG "); num(cases[i].want); if (!ok) { sys_puts(" but "); num(c); sys_puts("/64"); } sys_puts("  "); sys_puts(cases[i].name); sys_puts("\n"); } num(ncases); sys_puts(" costs, wrong: "); num(bad); sys_puts("\n"); return bad != 0; }
