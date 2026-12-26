/* mkng IN.LEX OUT.NG HOT [PROFILE [MAP]]: the word graph as the Nintendo 64 reads it. IN: common/tools/mklex's "gen" form. Words of 16 bits, big endian: a node is
     bit 15 far, 14 last of its list, 13 a word ends here, 12-8 the letter, 7-0 how many words on its child list is, 0 none; a far node: 7-0 and the next word are the child's place in the file.
   The lists that were read most in the games of PROFILE come first, HOT bytes of them, each list near the one it is reached from: that part lies in the memory of a console with 4 MB. The rest is in pieces
   of 512 bytes which no list crosses, and near children only within a piece: these stay on its cartridge. Order of the nodes in a list as in IN, so searches find the same plays in the same order.
   Head: "NG", 1, the root list's place, the hot part's end, the file's words (32 bits each). MAP: the place of every list, for the profile: counts of list visits by place */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned u32; typedef unsigned char u8;
#define PG 256
static u8 *d; static u32 n; static u32 W(u32 i) { return d[2 * i] << 8 | d[2 * i + 1]; }
typedef struct { u32 w; int ch, chk; int near; } Node; typedef struct { int a, n; u32 at; double hits; char hot, done; } List;
static Node *N; static List *L; static int nn, nl, *order, no, *lof, *nof; static u32 top;
static int size_of(List *l) { int i, s = 0; for (i = 0; i < l->n; i++) s += N[l->a + i].near ? 1 : 2; return s; }
static int cmp(const void *x, const void *y) { const List *a = &L[*(int *)x], *b = &L[*(int *)y]; double p = a->hits / a->n, q = b->hits / b->n; return p > q ? -1 : p < q ? 1 : *(int *)x - *(int *)y; }
/* depth first, the child read most first, only lists of the same part */
static void walk(int root, char hot) { static int *st; int sp = 0; if (!st) st = malloc(nn * sizeof(int) + 64); st[sp++] = root; while (sp) { int l = st[--sp], i, k = sp, j; if (L[l].done || L[l].hot != hot) continue; L[l].done = 1; order[no++] = l;
    for (i = 0; i < L[l].n; i++) { int c = N[L[l].a + i].ch; if (c >= 0 && !L[c].done && L[c].hot == hot) st[sp++] = c; }
    for (i = k + 1; i < sp; i++) { int x = st[i]; for (j = i; j > k && L[st[j - 1]].hits > L[x].hits; j--) st[j] = st[j - 1]; st[j] = x; } } }
static u32 hotend; static u32 place(void) { u32 at = 8; int i, cold = 0; for (i = 0; i < no; i++) { List *l = &L[order[i]]; int s = size_of(l); if (!l->hot && !cold) { hotend = at; at = (at + PG - 1) & ~(PG - 1); cold = 1; } if (cold && at / PG != (at + s - 1) / PG) at = (at + PG - 1) & ~(PG - 1); l->at = at; at += s; } if (!cold) hotend = at; return at; }
static u32 node_at(int l, int k) { u32 a = L[l].at; int i; for (i = 0; i < k; i++) a += N[L[l].a + i].near ? 1 : 2; return a; }
int main(int c, char **v) { FILE *f; long z; u32 i, hot; int j, k, pass, changed; if (c < 4 || !(f = fopen(v[1], "rb"))) { puts("mkng IN.LEX OUT.NG HOT [PROFILE [MAP]]"); return 1; } hot = atoi(v[3]) / 2; fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); d = malloc(z + 4); if (fread(d, 1, z, f) != z) return 1; fclose(f); n = z / 2;
  N = calloc(n, sizeof *N); L = calloc(n, sizeof *L); lof = malloc(n * 4); nof = malloc(n * 4); for (i = 0; i < n; i++) lof[i] = -1;
  { int open = 0, last = -1; for (i = 2; i < n; i += W(i) & 0x8000 ? 2 : 1) { u32 w = W(i); if (!open) { L[nl].a = nn; L[nl].n = 0; nl++; open = 1; last = -1; } if ((int)(w >> 8 & 31) <= last) { puts("letters out of order"); return 1; } last = w >> 8 & 31; lof[i] = nl - 1; nof[i] = L[nl - 1].n++; N[nn++].w = w; if (w & 0x4000) open = 0; } }
#define CH(i, w) ((w) & 0x8000 ? ((((w) & 255) << 16 | W((i) + 1)) - 0x20000) / 2 : (w) & 255 ? (i) + ((w) & 255) : 0)
  for (i = 2, k = 0; i < n; i += W(i) & 0x8000 ? 2 : 1, k++) { u32 x = CH(i, W(i)); if (x && lof[x] < 0) { puts("a child is no list"); return 1; } N[k].ch = x ? lof[x] : -1; N[k].chk = x ? nof[x] : 0; }
  { u32 r = CH(0, W(0)); int root = lof[r]; order = malloc(nl * sizeof(int)); if (c > 4 && (f = fopen(v[4], "r"))) { int a; double h; while (fscanf(f, "%d %lf", &a, &h) == 2) if (a >= 0 && a < nl) L[a].hits += h; fclose(f); }
    for (j = 0; j < nl; j++) order[j] = j; qsort(order, nl, sizeof(int), cmp); { u32 s = 8; double all = 0, in = 0; for (j = 0; j < nl; j++) all += L[j].hits; L[root].hot = 1; for (j = 0; j < nl; j++) { u32 q = 0; k = order[j]; q = L[k].n * 5 / 4 + 1; if (s + q > hot) break; s += q; L[k].hot = 1; in += L[k].hits; } printf("%d lists, %d nodes; hot %d lists with %.3f%% of the visits\n", nl, nn, j, all ? in * 100 / all : 0); }
    for (pass = 0; ; pass++) { no = 0; for (j = 0; j < nl; j++) L[j].done = 0; walk(root, 1); for (j = 0; j < nl; j++) if (L[j].hot && !L[j].done) walk(j, 1); for (j = 0; j < nl; j++) if (!L[j].hot && !L[j].done) walk(j, 0); break; }
    for (pass = 0; ; pass++) { top = place(); changed = 0; for (j = 0; j < nl; j++) for (k = 0; k < L[j].n; k++) { Node *x = &N[L[j].a + k]; u32 a, b; int ok; if (x->ch < 0) { x->near = 1; continue; } a = node_at(j, k); b = node_at(x->ch, x->chk); ok = b > a && b - a < 256 && L[j].hot == L[x->ch].hot && (L[j].hot || a / PG == b / PG); if (pass < 6 ? ok != x->near : x->near && !ok) { x->near = ok; changed++; } } if (!changed && pass > 6) break; if (pass > 2000) { puts("does not settle"); return 1; } }
    { u8 *o = calloc(top + PG, 2); int far = 0; 
#define P(a, x) { o[2 * (a)] = (x) >> 8; o[2 * (a) + 1] = (x); }
      u32 h[8] = {0x4E47, 1, 0, 0, 0, 0, 0, 0}, rr = node_at(root, nof[r]); h[2] = rr >> 16; h[3] = rr & 0xFFFF; h[4] = hotend >> 16; h[5] = hotend & 0xFFFF; h[6] = top >> 16; h[7] = top & 0xFFFF; for (j = 0; j < 8; j++) P(j, h[j])
      for (j = 0; j < nl; j++) { u32 a = L[j].at; for (k = 0; k < L[j].n; k++) { Node *x = &N[L[j].a + k]; u32 w = x->w & 0x7F00; if (x->ch < 0) { P(a, w) a++; } else { u32 b = node_at(x->ch, x->chk); if (x->near) { w |= b - a; P(a, w) a++; } else { far++; w |= 0x8000 | b >> 16; P(a, w) P(a + 1, b & 0xFFFF) a += 2; } } } }
      top = (top + PG - 1) & ~(PG - 1); f = fopen(v[2], "wb"); fwrite(o, 2, top, f); fclose(f); printf("%s: %u bytes, hot %u, %.1f%% of the nodes far\n", v[2], top * 2, hotend * 2, far * 100. / nn); } }
  if (c > 5) { f = fopen(v[5], "w"); for (j = 0; j < nl; j++) fprintf(f, "%u %d\n", L[j].at, j); fclose(f); } return 0; }
