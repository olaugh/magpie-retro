// Writes MAGPIE's own tables for the Lua engine: dump <magpie data dir> <lexicon> <out dir>
// Built by mkcart.sh against a MAGPIE checkout (-I <MAGPIE>/src)
#include "ent/klv.h"
#include "ent/kwg.h"
#include "ent/letter_distribution.h"
#include "ent/pat.h"
#include "ent/pat_file.h"
#include "ent/pat_lexicon.h"
#include "ent/pat_utility.h"
#include "ent/peg_adjust.h"
#include "ent/rack.h"
#include <stdio.h>
#include <stdlib.h>
static const char *out;
static void wr(const char *f, const void *p, size_t n) {
  char path[1000]; snprintf(path, 1000, "%s/%s.bin", out, f);
  FILE *h = fopen(path, "wb"); fwrite(p, 1, n, h); fclose(h);
}
static long C(int n, int k) { long r = 1; for (int i = 1; i <= k; i++) r = r * (n - k + i) / i; return r; }
static int32_t *V; static long start[8]; static Rack R; static KLV *klv; static LetterDistribution *ld; static long real;
// tiles ascending; rank = start[k] + sum C(a_i+i, i+1)
static void go(int k, int lo, long rank) {
  if (k) { V[start[k] + rank] = klv_get_leave_value(klv, &R); real++; }
  if (k == 6) return;
  for (int l = lo; l < 27; l++) if (rack_get_letter(&R, l) < ld_get_dist(ld, l)) {
    rack_add_letter(&R, l); go(k + 1, l, rank + C(l + k, k + 1)); rack_take_letter(&R, l); }
}
int main(int c, char **v) {
  ErrorStack *e = error_stack_create(); const char *d = v[1], *lex = v[2]; out = v[3]; char peg[100]; snprintf(peg, 100, "%s_pegadjust", lex);
  ld = ld_create(d, "english", e); KWG *kwg = kwg_create(d, lex, e); klv = klv_create(d, lex, e);
  PATWeights *p = pat_create(d, lex, e); PegAdjust *g = peg_adjust_create(d, peg, e);
  if (!error_stack_is_empty(e)) { error_stack_print_and_reset(e); return 1; }
  pat_prepare_hook_flex(p, kwg, ld); pat_prepare_utility(p, d, ld, e);
  if (!error_stack_is_empty(e)) { error_stack_print_and_reset(e); return 1; }
  long n = 0; for (int k = 0; k <= 6; k++) { start[k] = n; n += k ? C(26 + k, k) : 1; }
  V = calloc(n, 4); rack_set_dist_size_and_reset(&R, 27); go(0, 0, 0); wr("lvr", V, 4 * n);
  size_t rows = 27 + 27 * 27 + 27 * 27 * 27; wr("rtc", p->run_through_count, rows * 32); wr("rts", p->run_through_score, rows * 32);
  int m = (p->utility_max_bag + 1) * PAT_UTILITY_WIDTH; int16_t *u = malloc(2 * m); int lo = 0, hi = 0;
  for (int i = 0; i < m; i++) { int x = p->utility_table[i]; if (x < lo) lo = x; if (x > hi) hi = x; u[i] = x; }
  wr("ut", u, 2 * m);
  fprintf(stderr, "leaves %ld of %ld ranks, utility %d..%d, max bag %d\n", real, n, lo, hi, p->utility_max_bag);
  if (lo < -32768 || hi > 32767) return 1;
  printf("-- made by tools/dump.c from %s\nLEX=\"%s\"\nPAT={exact=%s,utilbag=%d,opening={", lex, lex, p->exact_fresh_runs ? "true" : "false", p->utility_max_bag);
  for (int t = 1; t <= 7; t++) printf("%d,", p->opening_tiles[t]);
  printf("},scale={%g,%g,%g},hf={[0]=", p->stage_scale[0], p->stage_scale[1], p->stage_scale[2]);
  for (int l = 0; l < 27; l++) printf("%d,", p->hook_flex[l]);
  printf("},peg={[0]="); for (int i = 0; i < peg_adjust_get_number_of_values(g); i++) printf("%d,", peg_adjust_get_value(g, i));
  printf("},w={\n");
  for (int f = 0; f < PAT_NUM_FEATURES; f++) if (p->weights[f]) { char b[99]; pat_feature_name(f, b, 99); printf(" %s=%d,\n", b, p->weights[f]); }
  printf("}}\n"); fprintf(stderr, "gamma %g discount %g flags %d%d%d%d%d opex %d\n", p->combine_gamma, p->own_asset_discount, p->lexicon_floaters, p->signed_through, p->run_through, p->exact_created_hooks, p->exact_fresh_runs, p->opening_exchange);
  return 0;
}
