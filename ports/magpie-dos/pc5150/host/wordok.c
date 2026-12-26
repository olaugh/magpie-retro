/* wordok WORDS.pdw LIST.txt: word_ok of engine86.c on every word of the list, and on each with one letter changed, against the list itself */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "load86.h"
u16 v_ticks(void) { return 0; } u8 nerf; u16 nseed; void nerf_start(void) {} s16 nerf_place(const Play *q) { return 0; } void nerf_finish(void) {}
static char *w; static long n, *ix; static int cmp(const void *a, const void *b) { return strcmp(w + *(long *)a, w + *(long *)b); }
static int in(char *s) { long l = 0, h = n; while (l < h) { long m = (l + h) / 2; int c = strcmp(w + ix[m], s); if (!c) return 1; if (c < 0) l = m + 1; else h = m; } return 0; }
int main(int c, char **v) { const char *p[2] = {v[1], 0}; FILE *f = fopen(v[2], "r"); long z, i, bad = 0, other = 0, tried = 0; char *s; if (tables_words(p, 0, 0)) return 1; fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); w = malloc(z + 2); fread(w, 1, z, f); w[z] = 0; ix = malloc(z * sizeof *ix);
  for (s = strtok(w, " \r\n"); s; s = strtok(0, " \r\n")) ix[n++] = s - w; qsort(ix, n, sizeof *ix, cmp); srand(1);
  for (i = 0; i < n * 9; i++) { char t[32]; u8 u[32]; int l, j, e; strcpy(t, w + ix[i / 9]); l = strlen(t); if (i % 9) t[rand() % l] = w[ix[0]] >= 'a' ? 'a' + rand() % 26 : 'A' + rand() % 26; for (j = 0; j < l; j++) u[j] = t[j] & 31; e = in(t); tried++; other += !e; if (!!word_ok(u, l) != e) bad++; }
  printf("%ld words of the list, %ld strings tried, %ld of them no words: %ld wrong\n", n, tried, other, bad); return bad != 0; }
