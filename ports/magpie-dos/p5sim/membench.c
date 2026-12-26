/* Memory microbenchmarks and WMP-like lookups for the p5mem QEMU plugin (DJGPP).
 *   MEMBENCH [mb=122] [wmp=FILE] [quick]
 * Every measured window prints "W n unit label": the plugin numbers its windows the same
 * way, and report.py joins the two. unit is what the clocks are divided by. */
#include <dos.h>
#include <dpmi.h>
#include <sys/segments.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* one start and one stop marker in the program, as p5model.py wants */
static void __attribute__((noinline)) win_start(void) { __asm__ volatile("xchgw %%bx,%%bx" ::: "memory"); }
static void __attribute__((noinline)) win_stop(void) { __asm__ volatile("xchgw %%cx,%%cx" ::: "memory"); }

static int window;
/* The model sees only what happens inside windows, so the caches are warmed in one too. */
static void warm(void) { printf("W %d 0 warm-up\n", window++); fflush(stdout); win_start(); }
static void label(uint32_t units, const char *fmt, int a, const char *b) {
    printf("W %d %lu ", window++, (unsigned long)units);
    printf(fmt, a, b);
    printf("\n");
    fflush(stdout);
}

static uint32_t seed = 12345;
static inline uint32_t rnd(void) { /* xorshift */
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed;
}
static uint32_t below(uint32_t n) { return (uint32_t)(((uint64_t)rnd() * n) >> 32); }

static uint8_t *mem; /* 32-byte aligned */
static uint32_t mem_size;

/* 16 dependent loads: mov (%eax),%eax */
static void *__attribute__((noinline)) chase(void *p, uint32_t n) {
    __asm__ volatile("1:\n\t"
        ".rept 16\n\tmovl (%0),%0\n\t.endr\n\t"
        "subl $16,%1\n\tjnz 1b" : "+a"(p), "+c"(n) :: "memory", "cc");
    return p;
}

/* One random cycle through every line of size bytes (Sattolo). The shuffle lives in the
 * lines themselves: word 0 the next pointer, word 1 the permutation. */
static void build_chain(uint32_t size) {
    uint32_t n = size / 32;
#define PERM(i) (*(uint32_t *)(mem + (i) * 32 + 4))
    for (uint32_t i = 0; i < n; i++) PERM(i) = i;
    for (uint32_t i = n - 1; i; i--) {
        uint32_t j = below(i), x = PERM(i);
        PERM(i) = PERM(j); PERM(j) = x;
    }
    for (uint32_t i = 0; i < n; i++)
        *(uint8_t **)(mem + PERM(i) * 32) = mem + PERM(i + 1 == n ? 0 : i + 1) * 32;
}

static void bench_chase(int kb) {
    uint32_t size = (uint32_t)kb << 10, n = size / 32, loads = n < 32768 ? 32768 : 65536;
    if (size > mem_size) return;
    build_chain(size);
    warm();
    void *p = chase(mem, 65536);
    win_stop();
    label(loads, "chase %d KB%s", kb, "");
    win_start(); p = chase(p, loads); win_stop();
    if (!p) printf("?\n");
}

static uint32_t __attribute__((noinline)) sum_seq(const uint32_t *p, uint32_t lines) {
    uint32_t s = 0;
    for (; lines; lines--, p += 8) {
        s += p[0]; s += p[1]; s += p[2]; s += p[3]; s += p[4]; s += p[5]; s += p[6]; s += p[7];
    }
    return s;
}
static void bench_seq(int kb, uint32_t base_mb) {
    uint32_t lines = (uint32_t)kb * 32;
    if ((base_mb << 20) + ((uint32_t)kb << 10) > mem_size) return;
    const uint32_t *p = (uint32_t *)(mem + (base_mb << 20));
    warm();
    volatile uint32_t s = sum_seq(p, lines);
    win_stop();
    label(lines, "sequential %d KB, per line%s", kb, "");
    win_start(); s += sum_seq(p, lines); win_stop();
    (void)s;
}

#define N 20000
static uint32_t idx[N + 1], idx2[N + 1];

/* random reads of 1, 2 or 4 whole lines (8 words each); the next address waits for the data */
static uint32_t __attribute__((noinline)) random_lines(const uint8_t *base, const uint32_t *ix, uint32_t n, int lines) {
    uint32_t s = 0;
    while (n--) {
        const uint32_t *p = (const uint32_t *)(base + *ix++);
        __asm__ volatile("" : "+r"(p) : "r"(s));
        s = sum_seq(p, (uint32_t)lines) | 1;
    }
    return s;
}
static void bench_random_lines(int lines, uint32_t mb) {
    for (int i = 0; i < 2 * N; i++) (i < N ? idx : idx2)[i % N] = below((mb << 20) / 32 - (uint32_t)lines) * 32;
    warm();
    volatile uint32_t s = random_lines(mem, idx2, N, lines);
    win_stop();
    label(N, "random reads of %d lines in 122 MB%s", lines, "");
    win_start(); s += random_lines(mem, idx, N, lines); win_stop();
    (void)s;
}

/* WMP-like lookup. As in MAGPIE's wmp.h: an array of 4-byte bucket starts (15% of the file),
 * then 32-byte entries (16 bytes of words, 16 of bit rack). bucket start -> entries e and,
 * if two are asked for, the next one; compares the 16-byte rack, reads the first word bytes.
 * off = 0: entries on line boundaries; 8: they straddle two lines, as in a file read in one piece. */
static uint32_t __attribute__((noinline)) lookup(const uint32_t *starts, const uint8_t *entries, const uint32_t *ix,
                                                uint32_t n, int nent, const uint32_t *rack) {
    uint32_t found = 0;
    while (n--) {
        uint32_t b = *ix++;
        __asm__ volatile("" : "+r"(b) : "r"(found)); /* wait for the last answer */
        uint32_t e = starts[b], end = e + (uint32_t)nent;
        for (; e < end; e++) {
            const uint32_t *w = (const uint32_t *)(entries + e * 32);
            if (((w[4] ^ rack[0]) | (w[5] ^ rack[1]) | (w[6] ^ rack[2]) | (w[7] ^ rack[3])) == 0) { found += w[0]; break; }
        }
    }
    return found;
}
static void bench_lookup(uint32_t mb, int nent, int off) {
    static const uint32_t rack[4] = {0xffffffffu, 1, 2, 3}; /* never found: all entries read */
    uint32_t total = mb << 20, nb = total / 100 * 15 / 4, ne = (total - nb * 4) / 32 - 4;
    uint32_t *starts = (uint32_t *)mem;
    uint8_t *entries = mem + ((nb * 4 + 31) & ~31u) + off;
    for (int i = 0; i < 2 * N; i++) {
        uint32_t b = below(nb);
        (i < N ? idx : idx2)[i % N] = b;
        starts[b] = (uint32_t)(((uint64_t)b * ne) / nb);
    }
    warm();
    volatile uint32_t s = lookup(starts, entries, idx2, N, nent, rack);
    win_stop();
    label(N, "WMP-like lookup, %d entr%s", nent, off ? "ies, straddling lines" : "ies, aligned");
    win_start(); s += lookup(starts, entries, idx, N, nent, rack); win_stop();
    (void)s;
}

/* The real file: random buckets of its biggest parts, read as wfl_get_word_entry does. */
static void bench_file(const char *name) {
    FILE *f = fopen(name, "rb");
    if (!f) { printf("no %s\n", name); return; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    if ((uint32_t)size + 64 > mem_size) { printf("%s: %ld bytes do not fit\n", name, size); return; }
    for (int align = 0; align < 2; align++) {
        /* walk the format, moving each entry array to a line boundary if align */
        struct part { uint32_t *starts, nb; uint8_t *ent; uint32_t w; } part[45];
        int np = 0;
        uint8_t *to = mem;
        rewind(f);
        fread(to, 1, 6, f); to += 6;
        if (align) to = mem + 32;
        for (int len = 2; len <= 15; len++)
            for (int k = 0; k < 3; k++) {
                uint32_t n;
                fread(&n, 4, 1, f);
                if (!align) to += 4;
                part[np].nb = n; part[np].starts = (uint32_t *)to;
                fread(to, 4, n + 1, f); to += (n + 1) * 4;
                fread(&n, 4, 1, f);
                if (!align) to += 4; else to = (uint8_t *)(((uintptr_t)to + 31) & ~31u);
                part[np].ent = to; part[np].w = k;
                fread(to, 32, n, f); to += n * 32;
                if (!k) {
                    fread(&n, 4, 1, f);
                    if (!align) to += 4;
                    fread(to, (size_t)len, n, f); to += n * (uint32_t)len;
                    if (align) to = (uint8_t *)(((uintptr_t)to + 31) & ~31u);
                }
                np++;
            }
        for (int all = 0; all < 2; all++) {
            /* all: any part in proportion to its buckets; else the words without blanks */
            static uint32_t *st[2 * N]; static uint8_t *en[2 * N];
            uint32_t tot = 0;
            for (int i = 0; i < np; i++) if (all || !part[i].w) tot += part[i].nb;
            for (int i = 0; i < 2 * N; i++) {
                uint32_t b = below(tot); int j = 0;
                for (;; j++) { if (!all && part[j].w) continue; if (b < part[j].nb) break; b -= part[j].nb; }
                st[i] = part[j].starts + b; en[i] = part[j].ent;
            }
            uint32_t s = 0;
            for (int pass = 0; pass < 2; pass++) {
                if (pass) { label(N, "real WMP of %d MiB, random buckets, %s", (int)(size >> 20),
                                  all ? (align ? "all parts, entries aligned" : "all parts, file as it is")
                                      : (align ? "blankless part, entries aligned" : "blankless part, file as it is"));
                            win_start(); }
                else warm();
                for (int i = 0; i < N; i++) {
                    uint32_t **sp = &st[pass ? i : N + i]; uint32_t *p = *sp;
                    __asm__ volatile("" : "+r"(p) : "r"(s));
                    uint32_t e = p[0], end = p[1];
                    const uint8_t *base = en[pass ? i : N + i];
                    for (; e < end; e++) {
                        const uint32_t *w = (const uint32_t *)(base + e * 32);
                        if (((w[4] ^ 0xffffffffu) | (w[5] ^ 1) | (w[6] ^ 2) | (w[7] ^ 3)) == 0) { s += w[0]; break; }
                    }
                }
                win_stop();
            }
            if (s == 1) printf("?\n");
        }
    }
    fclose(f);
}

int main(int argc, char **argv) {
    uint32_t mb = 122;
    const char *wmp = NULL;
    int quick = 0;
    for (int i = 1; i < argc; i++) {
        if (!strncmp(argv[i], "mb=", 3)) mb = (uint32_t)atoi(argv[i] + 3);
        else if (!strncmp(argv[i], "wmp=", 4)) wmp = argv[i] + 4;
        else if (!strcmp(argv[i], "quick")) quick = 1;
    }
    __dpmi_free_mem_info fm;
    __dpmi_get_free_memory_information(&fm);
    printf("free %lu KB\n", fm.total_number_of_free_pages * 4);
    mem_size = (wmp ? 180u : 130u) << 20;
    uint8_t *raw = malloc(mem_size + 64);
    if (!raw) { printf("no memory\n"); return 1; }
    mem = (uint8_t *)(((uintptr_t)raw + 31) & ~31u);
    unsigned long base = 0;
    __dpmi_get_segment_base_address(_my_ds(), &base);
    printf("table at linear %08lx\n", base + (unsigned long)mem);
    if (wmp) { bench_file(wmp); return 0; }
    for (uint32_t i = 0; i < mem_size; i += 4096) mem[i] = 1; /* pages in, in order */
    static const int kb[] = {8, 128, 1024, 16384, 65536, 131072};
    for (unsigned i = 0; i < (quick ? 4 : 6); i++) bench_chase(kb[i]);
    bench_seq(8, 0); bench_seq(128, 0); bench_seq(4096, 0); bench_seq(4096, 100);
    for (int l = 1; l <= 4; l *= 2) bench_random_lines(l, mb);
    for (int off = 0; off <= 8; off += 8)
        for (int e = 1; e <= 2; e++) bench_lookup(mb, e, off);
    return 0;
}
