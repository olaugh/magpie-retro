/* Memory-system timing of a Pentium MMX board: TLBs, page walks, L1, L2 with a cacheable
 * limit, DRAM with open rows, writebacks, refresh. Used by the QEMU plugin (p5mem.c) and
 * by the native check against measured machines (everest.c).
 *
 * Times are core clocks; board constants are bus clocks (HCLK, 66 MHz) times `mult`.
 * "Latency" means load to use, as a pointer chase measures it: the 2 clocks of an L1 hit
 * (1 + 1 for the address dependency) are inside it, so a stall is latency - 2.
 * README.md gives the source of every constant. */
#ifndef P5MEM_H
#define P5MEM_H
#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MODELS 32
#define MAX_BANKS 64
#define NCOL(a) (sizeof(a) / sizeof(a[0]))

typedef struct {
    double mult;       /* core clocks per bus clock */
    double cpi;        /* clocks per instruction between memory events, for overlap only */
    double l1kb, l1ways;
    double l2kb;       /* direct-mapped; 0 = none */
    double l2limit;    /* MB of physical memory that L2 can cache */
    double l1above;    /* 1: L1 caches memory above l2limit */
    double tlb;        /* 1: model TLBs */
    double dtlb, dtlbways, itlb, itlbways;
    double pages;      /* 0: as the page tables say; 4: force 4 KB; 4096: force 4 MB */
    double walk;       /* core clocks of a page walk besides its reads */
    double walkl1;     /* 1: walk reads are filled into L1 */
    /* bus clocks */
    double l2, l2burst;    /* L2 hit latency; clocks between quadwords */
    double hit, conflict, empty; /* DRAM latency on an open row; added for another row open; for no row open */
    double burst;          /* clocks between quadwords from DRAM */
    double castout;        /* added to a fill that evicts a dirty L2 line */
    double wlead, wburst;  /* DRAM write: first, next quadwords */
    double refresh, reflen;/* interval and length; 0 = none */
    double rowkb, banks, bankshift, dimmshift;
    double dirty;          /* 1: worst case, every L2 victim counts as dirty */
    double loadhit;        /* 1: a hit on a line being filled waits for the whole line */
} Param;

typedef struct { uint64_t l1, l2, tlb; } Ev;
typedef struct {
    uint64_t insns, reads, writes, l1r, l2r, l1i, dtlb, itlb, rowhit, rowempty, rowconf, castouts, uncached;
    double dstall, wstall, istall, walkclk, t0;
} Win;
typedef struct { uint32_t tag; uint64_t age; uint8_t dirty; } Way;
typedef struct { uint32_t tag; uint64_t age; } Tlb;

typedef struct {
    char name[32];
    Param p;
    double now;
    int l1sets;
    Way *l1d, *l1i;
    uint32_t *l2tag; uint8_t *l2dirty; uint32_t l2lines;
    Tlb dtlb[256], itlb[256];
    uint64_t clock;
    int64_t row[MAX_BANKS];     /* open row, -1 none */
    double dram_free, l2_free, next_refresh;
    double wbuf[4];             /* times at which the CPU's write buffers drain */
    struct { uint32_t line; int crit; double t, step; } fill[2];
    Win w;
} Model;

static int page_info(uint32_t va, uint32_t *pde_pa, uint32_t *pte_pa);

static const struct { const char *name; size_t off; } pnames[] = {
#define P(x) { #x, offsetof(Param, x) }
    P(mult), P(cpi), P(l1kb), P(l1ways), P(l2kb), P(l2limit), P(l1above), P(tlb), P(dtlb), P(dtlbways),
    P(itlb), P(itlbways), P(pages), P(walk), P(walkl1), P(l2), P(l2burst), P(hit), P(conflict), P(empty),
    P(burst), P(castout), P(wlead), P(wburst), P(refresh), P(reflen), P(rowkb), P(banks), P(bankshift),
    P(dimmshift), P(dirty), P(loadhit),
#undef P
};

static void param_set(Param *p, const char *k, double v) {
    for (size_t i = 0; i < NCOL(pnames); i++)
        if (!strcmp(k, pnames[i].name)) { *(double *)((char *)p + pnames[i].off) = v; return; }
    fprintf(stderr, "p5mem: no parameter %s\n", k);
    exit(1);
}

/* Presets: board tx or hx, with -lo and -hi; see README.md. */
static int preset(Param *p, const char *name) {
    static const Param tx = {
        .mult = 3.5, .cpi = 1, .l1kb = 16, .l1ways = 4, .l2kb = 512, .l2limit = 64, .l1above = 1, .tlb = 1,
        .dtlb = 64, .dtlbways = 64, .itlb = 32, .itlbways = 32, .walk = 2,
        .l2 = 5, .l2burst = 1, .hit = 8.4, .conflict = 6.5, .empty = 3.5, .burst = 1, .castout = 5,
        .wlead = 6, .wburst = 1, .refresh = 1040, .reflen = 8,
        .rowkb = 4, .banks = 4, .bankshift = 12, .dimmshift = 26 };
    int hx = !strncmp(name, "hx", 2);
    if (!hx && strncmp(name, "tx", 2)) return 0;
    *p = tx;
    if (hx) { /* EDO, one row per SIMM pair */
        p->l2limit = 512; p->hit = 11; p->conflict = 5.3; p->empty = 2.3; p->burst = 2; p->castout = 9;
        p->wburst = 2; p->rowkb = 16; p->banks = 1; p->bankshift = 14;
    }
    if (!name[2]) return 1;
    if (!strcmp(name + 2, "-lo")) {
        p->walk = 0; p->castout = 0; p->reflen = 5;
        if (hx) { p->hit = 10; p->conflict = 4.3; p->empty = 1.3; }
        else { p->hit = 8; p->conflict = 5; p->empty = 2; }
    } else if (!strcmp(name + 2, "-hi")) {
        if (hx) { p->dirty = 1; p->castout = 18; } /* the slow state the measured 430HX machine showed */
        else { p->l2 = 6; p->walk = 10; p->loadhit = 1; p->reflen = 12;
               p->hit = 10; p->conflict = 8; p->empty = 5; p->castout = 12; p->wlead = 7; }
    } else return 0;
    return 1;
}

/* spec: name=preset[:key=val...] or preset[:key=val...] */
static Model *model_new(const char *spec) {
    Model *m = calloc(1, sizeof *m);
    char buf[512], *s = buf, *tok;
    snprintf(buf, sizeof buf, "%s", spec);
    tok = strtok(s, ":");
    char *eq = tok ? strchr(tok, '=') : NULL;
    if (!tok) return NULL;
    if (eq) { *eq = 0; snprintf(m->name, sizeof m->name, "%s", tok); tok = eq + 1; }
    else snprintf(m->name, sizeof m->name, "%s", tok);
    if (!preset(&m->p, tok)) { fprintf(stderr, "p5mem: no preset %s\n", tok); return NULL; }
    while ((tok = strtok(NULL, ":"))) {
        eq = strchr(tok, '=');
        if (!eq) { fprintf(stderr, "p5mem: %s?\n", tok); return NULL; }
        *eq = 0;
        param_set(&m->p, tok, atof(eq + 1));
    }
    m->l1sets = (int)(m->p.l1kb * 1024 / 32 / m->p.l1ways);
    m->l1d = calloc((size_t)(m->l1sets * m->p.l1ways), sizeof(Way));
    m->l1i = calloc((size_t)(m->l1sets * m->p.l1ways), sizeof(Way));
    m->l2lines = (uint32_t)(m->p.l2kb * 32);
    if (m->l2lines) { m->l2tag = calloc(m->l2lines, 4); m->l2dirty = calloc(m->l2lines, 1); }
    for (int i = 0; i < MAX_BANKS; i++) m->row[i] = -1;
    m->next_refresh = m->p.refresh * m->p.mult;
    return m;
}

static inline double dmax(double a, double b) { return a > b ? a : b; }

/* ---- DRAM: extra bus clocks for the state of the row, and opens it ---- */
static double dram_row(Model *m, uint32_t pa) {
    const Param *p = &m->p;
    if (p->refresh > 0 && m->now >= m->next_refresh) { /* closes all rows; refreshes missed while idle cost nothing */
        double step = p->refresh * p->mult;
        double at = m->next_refresh + step * (double)(uint64_t)((m->now - m->next_refresh) / step);
        m->dram_free = dmax(m->dram_free, at + p->reflen * p->mult);
        m->next_refresh = at + step;
        for (int i = 0; i < MAX_BANKS; i++) m->row[i] = -1;
    }
    int nb = (int)p->banks;
    int bank = (int)((pa >> (int)p->bankshift) & (uint32_t)(nb - 1)) + nb * (int)((pa >> (int)p->dimmshift) & 7);
    int64_t row = (int64_t)(pa / (uint32_t)(p->rowkb * 1024));
    bank &= MAX_BANKS - 1;
    if (m->row[bank] == row) { m->w.rowhit++; return 0; }
    double x = m->row[bank] < 0 ? p->empty : p->conflict;
    if (m->row[bank] < 0) m->w.rowempty++; else m->w.rowconf++;
    m->row[bank] = row;
    return x;
}

/* A line write to L2 or DRAM starting at t: returns when it is done. */
static double write_mem(Model *m, uint32_t pa, int quads, double t) {
    const Param *p = &m->p;
    uint32_t line = pa >> 5;
    if (m->l2lines && pa < p->l2limit * 1048576.0) {
        uint32_t s = line % m->l2lines;
        if (m->l2tag[s] == line + 1) { /* write-back L2: hit */
            m->l2dirty[s] = 1;
            m->l2_free = dmax(t, m->l2_free) + (2 + quads) * p->mult;
            return m->l2_free;
        }
    }
    double x = dram_row(m, pa);
    m->dram_free = dmax(t, m->dram_free) + (p->wlead + x + (quads - 1) * p->wburst) * p->mult;
    return m->dram_free;
}

/* Fill of a line from L2 or DRAM. Returns the clocks from now to the use of the critical word. */
static double fetch_line(Model *m, uint32_t pa, int *l2miss, double *step) {
    const Param *p = &m->p;
    uint32_t line = pa >> 5;
    double t = m->now;
    int cacheable = m->l2lines && pa < p->l2limit * 1048576.0;
    uint32_t s = cacheable ? line % m->l2lines : 0;
    if (cacheable && m->l2tag[s] == line + 1) {
        *step = p->l2burst * p->mult;
        double r = dmax(t + p->l2 * p->mult, m->l2_free + p->mult);
        m->l2_free = r + 3 * *step;
        return r - t;
    }
    *l2miss = 1;
    if (!cacheable) m->w.uncached++;
    *step = p->burst * p->mult;
    double x = dram_row(m, pa);
    double r = dmax(t + (p->hit + x) * p->mult, m->dram_free + (x > 0 ? x + 2 : p->burst) * p->mult);
    if (cacheable) {
        if (m->l2tag[s] && (m->l2dirty[s] || p->dirty > 0)) { r += p->castout * p->mult; m->w.castouts++; }
        m->l2tag[s] = line + 1;
        m->l2dirty[s] = 0;
    }
    m->dram_free = r + 3 * *step;
    return r - t;
}

/* L1 lookup: 1 on hit. On a miss with allocate the victim's line (if dirty) goes to *wb. */
static int l1_lookup(Model *m, Way *c, uint32_t pa, int store, int allocate, uint32_t *wb) {
    uint32_t line = pa >> 5, tag = line + 1;
    int n = (int)m->p.l1ways;
    Way *w = &c[(line & (uint32_t)(m->l1sets - 1)) * (uint32_t)n];
    m->clock++;
    for (int i = 0; i < n; i++)
        if (w[i].tag == tag) { w[i].age = m->clock; if (store) w[i].dirty = 1; return 1; }
    if (allocate) {
        int v = 0;
        for (int i = 1; i < n; i++) if (w[i].age < w[v].age) v = i;
        if (w[v].tag && w[v].dirty) *wb = w[v].tag - 1;
        w[v].tag = tag; w[v].age = m->clock; w[v].dirty = 0;
    }
    return 0;
}

static int tlb_lookup(Model *m, Tlb *t, int entries, int ways, uint32_t page) {
    int sets = entries / ways;
    uint32_t vpn = page >> 1; /* bit 0 marks a 4 MB page */
    Tlb *w = &t[(vpn % (uint32_t)sets) * (uint32_t)ways];
    int v = 0;
    m->clock++;
    for (int i = 0; i < ways; i++) {
        if (w[i].tag == page + 1) { w[i].age = m->clock; return 1; }
        if (w[i].age < w[v].age) v = i;
    }
    w[v].tag = page + 1; w[v].age = m->clock;
    return 0;
}
static void tlb_flush(Model *m) {
    memset(m->dtlb, 0, sizeof m->dtlb);
    memset(m->itlb, 0, sizeof m->itlb);
}

/* A read of a page-table entry: through L1 (a hit there is used), L2 and DRAM. */
static void walk_read(Model *m, uint32_t pa) {
    uint32_t wb = 0; int l2miss = 0; double step;
    if (l1_lookup(m, m->l1d, pa, 0, m->p.walkl1 > 0, &wb)) { m->now += 1; return; }
    m->now += fetch_line(m, pa, &l2miss, &step) - 2;
    if (wb) write_mem(m, wb << 5, 4, m->now);
}

/* Advances now by the walk if the TLB misses. */
static void translate(Model *m, uint32_t va, int code, Ev *e) {
    const Param *p = &m->p;
    Tlb *t = code ? m->itlb : m->dtlb;
    int n = (int)(code ? p->itlb : p->dtlb), ways = (int)(code ? p->itlbways : p->dtlbways);
    uint32_t pde, pte;
    /* A cheap first try with both sizes, so that the page tables are read on misses only. */
    uint32_t k4 = (va >> 12) << 1, k4m = ((va >> 22) << 1) | 1;
    int sets = n / ways;
    for (int i = 0; i < ways; i++) {
        Tlb *a = &t[((va >> 12) % (uint32_t)sets) * (uint32_t)ways + (uint32_t)i];
        Tlb *b = &t[((va >> 22) % (uint32_t)sets) * (uint32_t)ways + (uint32_t)i];
        if (a->tag == k4 + 1) { a->age = ++m->clock; return; }
        if (b->tag == k4m + 1) { b->age = ++m->clock; return; }
    }
    int big = page_info(va, &pde, &pte);
    if (p->pages == 4096) big = 1;
    else if (p->pages == 4) {
        /* page tables where CWSDPMI puts them, in conventional memory, one per 4 MB */
        if (big) pte = 0x40000 + ((va >> 12) * 4) % 0x40000;
        big = 0;
    }
    tlb_lookup(m, t, n, ways, big ? k4m : k4);
    e->tlb = 1;
    double t0 = m->now;
    m->now += p->walk;
    walk_read(m, pde);
    if (!big) walk_read(m, pte);
    if (code) m->w.itlb++; else m->w.dtlb++;
    m->w.walkclk += m->now - t0;
}

/* A data access of up to 8 bytes in one line. Returns the stall in clocks; advances now. */
static double model_data(Model *m, uint32_t va, uint32_t pa, int store, int paging, Ev *e) {
    const Param *p = &m->p;
    double t0 = m->now;
    uint32_t wb = 0;
    if (paging && p->tlb > 0) translate(m, va, 0, e);
    int above = pa >= p->l2limit * 1048576.0 && !(p->l1above > 0);
    if (store) {
        m->w.writes++;
        if (above || !l1_lookup(m, m->l1d, pa, 1, 0, &wb)) { /* no write allocate: write buffer, then L2 or DRAM */
            e->l1 = 1;
            int k = 0;
            for (int i = 1; i < 4; i++) if (m->wbuf[i] < m->wbuf[k]) k = i;
            m->now = dmax(m->now, m->wbuf[k]);
            double before = m->dram_free;
            m->wbuf[k] = write_mem(m, pa, 1, m->now);
            if (m->dram_free != before) e->l2 = 1;
        }
        m->w.wstall += m->now - t0;
        return m->now - t0;
    }
    m->w.reads++;
    if (!above && l1_lookup(m, m->l1d, pa, 0, 1, &wb)) {
        for (int i = 0; i < 2; i++)
            if (m->fill[i].line == (pa >> 5) + 1) { /* line still arriving */
                int order = (int)((pa >> 3) & 3) ^ m->fill[i].crit; /* Intel burst order */
                if (p->loadhit > 0) order = 3;
                m->now = dmax(m->now, m->fill[i].t + order * m->fill[i].step);
            }
    } else {
        int l2miss = 0; double step;
        e->l1 = 1; m->w.l1r++;
        m->now += fetch_line(m, pa, &l2miss, &step) - 2;
        if (l2miss) { e->l2 = 1; m->w.l2r++; }
        m->fill[1] = m->fill[0];
        m->fill[0].line = (pa >> 5) + 1; m->fill[0].crit = (int)((pa >> 3) & 3);
        m->fill[0].t = m->now; m->fill[0].step = step;
        if (wb) write_mem(m, wb << 5, 4, m->now);
    }
    m->w.dstall += m->now - t0;
    return m->now - t0;
}

/* Instruction fetch of a new line. */
static double model_fetch(Model *m, uint32_t va, uint32_t pa, int paging, Ev *e) {
    double t0 = m->now;
    uint32_t wb = 0;
    if (paging && m->p.tlb > 0) translate(m, va, 1, e);
    if (!l1_lookup(m, m->l1i, pa, 0, 1, &wb)) {
        int l2miss = 0; double step;
        e->l1 = 1; m->w.l1i++;
        m->now += fetch_line(m, pa, &l2miss, &step) - 2;
        if (l2miss) e->l2 = 1;
    }
    m->w.istall += m->now - t0;
    return m->now - t0;
}

static void window_begin(Model *m) { memset(&m->w, 0, sizeof m->w); m->w.t0 = m->now; }
static void window_header(FILE *f) {
    if (f) fprintf(f, "# window cfg paging insns reads writes l1r l2r l1i dtlb itlb rowhit rowempty rowconf castouts uncached "
                      "dstall wstall istall walkclk clocks\n");
}
static void window_end(Model *m, FILE *f, int n, int paging) {
    const Win *w = &m->w;
    if (!f) return;
    fprintf(f, "%d %s %d %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64
               " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %.0f %.0f %.0f %.0f %.0f\n",
            n, m->name, paging, w->insns, w->reads, w->writes, w->l1r, w->l2r, w->l1i, w->dtlb, w->itlb,
            w->rowhit, w->rowempty, w->rowconf, w->castouts, w->uncached, w->dstall, w->wstall, w->istall,
            w->walkclk, m->now - w->t0);
    fflush(f);
}
#endif
