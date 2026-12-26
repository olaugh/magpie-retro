/* Check of p5mem.h against machines measured by EVEREST (InstLatx64 on GitHub): a pointer
 * chase in random 4 KB physical pages, page tables included. The frames follow the virtual
 * pages modulo 64 (page colouring by Windows 2000): inferred from the measured L2 behaviour,
 * 15 clocks up to 256 KB, 23 at 512 KB, 30 at 1 MB.
 * Prints the model's clocks beside the measured ones, and for each configuration the mean
 * absolute error against the nearer end of the measured range. */
#include <math.h>
#include <stddef.h>
#include "p5mem.h"

static uint32_t *frame, npages, pt_frame, pd_frame;
static uint64_t rng = 88172645463325252ull;
static uint32_t rnd(uint32_t n) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (uint32_t)((rng >> 11) % n); }
#define VA0 0x10000000u
static int page_info(uint32_t va, uint32_t *pde, uint32_t *pte) {
    *pde = pd_frame * 4096 + (va >> 22) * 4;
    *pte = (pt_frame + (va >> 22) % 8) * 4096 + ((va >> 12) & 1023) * 4;
    return 0;
}
/* clocks a load of a chase through size bytes at stride, random order or not */
static double chase(const char *cfg, uint32_t size, uint32_t stride, int random, uint32_t rammb, uint32_t lomb) {
    Model *m = model_new(cfg);
    uint32_t n = size / stride, *order = malloc(n * 4);
    uint32_t total = rammb * 256, lo = lomb * 256;
    npages = (size + 4095) / 4096;
    frame = malloc(npages * 4);
    char *used = calloc(total, 1);
    for (uint32_t i = 0; i < npages; i++) { uint32_t f; do f = lo + rnd(total - lo) / 64 * 64 + i % 64; while (f >= total || used[f]); used[f] = 1; frame[i] = f; }
    pt_frame = lo + rnd(total - lo - 8); pd_frame = lo + rnd(total - lo);
    for (uint32_t i = 0; i < n; i++) order[i] = i;
    if (random) for (uint32_t i = n - 1; i; i--) { uint32_t j = rnd(i + 1), x = order[i]; order[i] = order[j]; order[j] = x; }
    uint32_t loads = n < 60000 ? 60000 : n;
    double t0 = 0; uint32_t k = 0;
    for (uint32_t pass = 0; pass < 2; pass++) {
        t0 = m->now;
        for (uint32_t i = 0; i < loads; i++) {
            uint32_t off = order[k] * stride; Ev e = {0};
            if (++k == n) k = 0;
            m->now += 2;
            model_data(m, VA0 + off, frame[off >> 12] * 4096 + (off & 4095), 0, 1, &e);
        }
    }
    double r = (m->now - t0) / loads;
    free(m->l1d); free(m->l1i); free(m->l2tag); free(m->l2dirty); free(m); free(order); free(frame); free(used);
    return r;
}

typedef struct { uint32_t kb, stride; int random; int meas_lo, meas_hi; } Cell;
/* GenuineIntel0000543_P55C: Pentium MMX 200 (3 x 66), Gigabyte GA-586DX, 430HX, 128 MB.
 * Range over the forward and backward (or the random) table where the runs differ. */
static const Cell p55c[] = {
    {8, 32, 0, 2, 2}, {64, 32, 0, 15, 15}, {256, 32, 0, 15, 15}, {256, 16, 0, 10, 10}, {256, 8, 0, 7, 7}, {256, 4096, 0, 15, 15},
    {512, 32, 0, 22, 23}, {512, 4096, 0, 58, 58}, {1024, 32, 0, 30, 30}, {1024, 512, 0, 35, 36}, {1024, 1024, 0, 41, 41}, {1024, 2048, 0, 51, 52}, {1024, 4096, 0, 73, 74},
    {4096, 16, 0, 24, 24}, {4096, 8, 0, 15, 15}, {4096, 4, 0, 7, 7}, {4096, 32, 0, 33, 33}, {4096, 4096, 0, 77, 129}, {16384, 32, 0, 33, 33}, {16384, 4096, 0, 129, 130},
    {256, 32, 1, 15, 15}, {1024, 32, 1, 65, 65}, {4096, 32, 1, 76, 76}, {4096, 1024, 1, 76, 76}, {16384, 32, 1, 79, 79}, {16384, 1024, 1, 130, 130}, {16384, 4096, 1, 129, 129}};
/* GenuineIntel000052C_P54C: Pentium 166 (2.5 x 66), Asus TX97-X, 430TX, SDRAM 2-2-3-4, 256 MB:
 * three quarters of memory lies above the 64 MB that L2 can cache. L1 8 KB 2-way, TLB 4-way. */
static const Cell p166[] = {
    {4, 32, 0, 2, 2}, {64, 32, 0, 18, 19}, {256, 32, 0, 19, 19}, {256, 16, 0, 14, 15}, {256, 8, 0, 8, 8}, {256, 512, 0, 21, 22}, {256, 2048, 0, 29, 30}, {256, 4096, 0, 35, 37},
    {4096, 16, 0, 15, 15}, {4096, 8, 0, 9, 9}, {4096, 32, 0, 21, 21}, {4096, 512, 0, 31, 31}, {4096, 1024, 0, 42, 43}, {4096, 2048, 0, 55, 65}, {4096, 4096, 0, 98, 99}, {16384, 32, 0, 21, 21}, {16384, 4096, 0, 92, 99},
    {256, 32, 1, 26, 30}, {1024, 32, 1, 54, 80}, {4096, 32, 1, 68, 95}, {16384, 32, 1, 70, 98}, {16384, 4096, 1, 70, 73}};
static void run(const char *title, const Cell *c, size_t n, const char *base, uint32_t ram, uint32_t lomb, char **cfg, int ncfg) {
    printf("%s\n%8s %7s %-6s %9s", title, "KB", "stride", "order", "measured");
    for (int j = 0; j < ncfg; j++) printf(" %10.24s", cfg[j]);
    printf("\n");
    double err[8] = {0};
    for (size_t i = 0; i < n; i++) {
        printf("%8u %7u %-6s %4d-%-4d", c[i].kb, c[i].stride, c[i].random ? "random" : "linear", c[i].meas_lo, c[i].meas_hi);
        for (int j = 0; j < ncfg; j++) {
            char spec[512];
            snprintf(spec, sizeof spec, "%s:%s", cfg[j], base);
            char full[600];
            snprintf(full, sizeof full, "%s", spec);
            double v = chase(full, c[i].kb * 1024, c[i].stride, c[i].random, ram, lomb);
            printf(" %10.1f", v);
            double lo = fabs(v - c[i].meas_lo), hi = fabs(v - c[i].meas_hi);
            if (v < c[i].meas_lo - .5 || v > c[i].meas_hi + .5) err[j] += (lo < hi ? lo / c[i].meas_lo : hi / c[i].meas_hi);
        }
        printf("\n");
    }
    printf("%-34s", "mean error outside the range, %");
    for (int j = 0; j < ncfg; j++) printf(" %10.1f", 100 * err[j] / (double)n);
    printf("\n");
}
int main(void) {
    char *hx[] = {"hx-lo", "hx", "hx-hi", "hx:walkl1=1:walk=26"};
    char *tx[] = {"tx-lo", "tx", "tx-hi", "tx:walkl1=1:walk=26"};
    run("Pentium MMX 200, 430HX, EDO", p55c, NCOL(p55c), "mult=3", 128, 0, hx, 4);
    run("Pentium 166, 430TX, SDRAM, buffers above 64 MB", p166, NCOL(p166),
        "mult=2.5:l1kb=8:l1ways=2:dtlbways=4", 256, 64, tx, 4);
    return 0;
}
