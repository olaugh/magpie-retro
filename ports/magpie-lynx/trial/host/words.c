/* words D68 OUT.txt: the words of a .d68, in order of the alphabet */
#include <stdio.h>
#include <stdlib.h>
typedef unsigned u32; static unsigned char *b; static u32 n, wrap; static FILE *o; static char s[20];
static void go(u32 a, int k) { for (int l = 1; l < 27; l++) for (u32 i = a;; i++) { int x = b[4 + i]; if ((x & 31) == l) { u32 q = 4 + n + (n & 1) + 2 * i, p = b[q] << 8 | b[q + 1], r = i & ~0xFFFFu; s[k] = 64 + l; s[k + 1] = 0; if (x & 32) fprintf(o, "%s\n", s); if (p) { if (x & 128) { r += 65536; if (r == wrap) r = 0; } go(r | p, k + 1); } } if (x & 64) break; } }
int main(int c, char **v) { FILE *f = fopen(v[1], "rb"); b = malloc(2000000); fread(b, 1, 2000000, f); n = b[1] << 16 | b[2] << 8 | b[3]; wrap = (n + 65535) & ~0xFFFFu; o = fopen(v[2], "w"); go(1, 0); return 0; }
