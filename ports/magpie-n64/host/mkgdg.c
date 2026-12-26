/* mkgdg IN.LEX OUT.GDG: the word graph as the PSP reads it, one 32-bit word a node and before every list a word with a bit for each letter in it (bit 0: the separator), so that a list
   without a letter that is wanted costs one read. (A second mask, of the letters that end a word, was tried: 4% slower, 3 MB more.) IN: common/tools/mklex's "gen" form, big endian. Order of the lists and of the nodes in them as there, so searches find the same plays in the same order.
   A node: bits 0-7 and 16-31 the child list's place (low 8, high 16; 0 none), 8-12 the letter, 13 a word ends here, 14 last of its list. Words little endian. The first is the root list's place */
#include <stdio.h>
#include <stdlib.h>
typedef unsigned u32; typedef unsigned char u8;
int main(int c, char **v) { FILE *f; u8 *d; long z; u32 n, i, j, k, m, root, *at, *out, lists = 0, nodes = 0, o = 2; if (c < 3 || !(f = fopen(v[1], "rb"))) { puts("mkgdg IN.LEX OUT.GDG"); return 1; } fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); d = malloc(z); if (fread(d, 1, z, f) != (size_t)z) return 1; fclose(f); n = (u32)z / 2;
#define W(i) (d[2 * (i)] << 8 | d[2 * (i) + 1])
  /* an arc may lead into the middle of a list, whose tail then is a list too: here each place that is led to gets a list of its own */
  at = calloc(n + 1, 4);
#define CH(i, w) ((w) & 0x8000 ? (((w) & 255) << 16 | W((i) + 1)) : (w) & 255 ? 0x20000 + ((i) + ((w) & 255)) * 2 : 0)
#define PLACE(a) (((a) - 0x20000) / 2)
  root = PLACE(CH(0, W(0))); at[root] = 1; for (i = 2; i < n; ) { u32 w = W(i), a = CH(i, w); if (a) at[PLACE(a)] = 1; i += w & 0x8000 ? 2 : 1; }
  for (i = 2; i < n; ) { u32 w = W(i); if (at[i]) { at[i] = o++; lists++; for (j = i; ; ) { u32 x = W(j); o++; nodes++; j += x & 0x8000 ? 2 : 1; if (x & 0x4000) break; } } i += w & 0x8000 ? 2 : 1; }
  if (o >> 24) { puts("too big"); return 1; } out = calloc(o, 4); out[0] = at[root];
  for (i = 2; i < n; i++) if (at[i]) { k = at[i]; for (j = i, m = k + 1; ; ) { u32 w = W(j), a = CH(j, w), t = a ? at[PLACE(a)] : 0; if (a && !t) { puts("a child is no list"); return 1; } out[k] |= 1u << (w >> 8 & 31); out[m++] = (w & 0x7F00) | (t & 255) | t >> 8 << 16; j += w & 0x8000 ? 2 : 1; if (w & 0x4000) break; } }
  f = fopen(v[2], "wb"); if (!f || fwrite(out, 4, o, f) != o || fclose(f)) return 1; printf("%s: %u lists, %u nodes, %u bytes\n", v[2], lists, nodes, o * 4); return 0; }
