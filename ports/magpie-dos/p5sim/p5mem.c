/* QEMU TCG plugin: dynamic events and memory-system timing for a Pentium MMX (P55C).
 * Grown from dec18-mmxchess/tools/p5sim/p5trace.c (event counts, branch predictor).
 *
 * Between a start marker (xchg %bx,%bx = 66 87 DB) and a stop marker (xchg %cx,%cx =
 * 66 87 C9) executed by the guest it feeds every instruction and data access to one or
 * more memory models (p5mem.h) at once: TLBs and page walks, L1, L2 with a cacheable
 * limit, DRAM with open rows, writebacks, refresh. Each start/stop pair is one window.
 *
 * Arguments (repeatable cfg=): out=FILE  win=FILE  map=FILE  cfg=name:key=val:key=val...
 * The first cfg is the main one: its events and stall clocks go to out=, by instruction,
 * for p5model.py. win= gets one line per window and configuration, map= the page tables. */
#include <glib.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <qemu-plugin.h>

#include "p5mem.h"

QEMU_PLUGIN_EXPORT int qemu_plugin_version = QEMU_PLUGIN_VERSION;

enum { K_NORMAL, K_COND, K_JMP, K_CALL, K_RET, K_IJMP, K_ICALL, K_OTHER_CF, K_START, K_STOP, K_CRMOV };

typedef struct {
    uint64_t vaddr;
    uint8_t len, kind;
    uint64_t exec, l1d_rmiss, l2d_rmiss, wmiss, l2_wmiss, misalign, reads, writes;
    uint64_t l1i_miss, l2i_miss, mispredict, taken;
    uint64_t dtlb_miss, itlb_miss;
    double dstall, istall;
} Insn;

static GHashTable *insns; /* vaddr -> Insn* */
static GMutex lock;
static int active, done;
static const char *out_path = "p5trace.out";

/* ---- branch prediction ---- */
#define BTB_SETS 64
#define BTB_WAYS 4
typedef struct {
    uint64_t tag, target;
    uint32_t age;
    uint8_t hist, pht[16];
} BtbEntry;
static BtbEntry btb[BTB_SETS][BTB_WAYS];
static uint32_t btb_clock;
static uint64_t rsb[4];
static int rsb_top, rsb_n;

static BtbEntry *btb_find(uint64_t pc) {
    int set = (int)((pc >> 2) & (BTB_SETS - 1));
    for (int w = 0; w < BTB_WAYS; w++)
        if (btb[set][w].tag == pc + 1) { btb[set][w].age = ++btb_clock; return &btb[set][w]; }
    return NULL;
}

static BtbEntry *btb_alloc(uint64_t pc) {
    int set = (int)((pc >> 2) & (BTB_SETS - 1)), v = 0;
    for (int w = 1; w < BTB_WAYS; w++)
        if (btb[set][w].age < btb[set][v].age) v = w;
    BtbEntry *e = &btb[set][v];
    memset(e, 0, sizeof *e);
    e->tag = pc + 1;
    e->age = ++btb_clock;
    e->hist = 0xF;
    memset(e->pht, 2, sizeof e->pht); /* weakly taken: entries exist for taken branches */
    return e;
}

/* returns 1 on misprediction */
static int predict_and_update(Insn *b, int taken, uint64_t target) {
    BtbEntry *e = btb_find(b->vaddr);
    int miss = 0;
    switch (b->kind) {
    case K_COND: {
        int pred = 0;
        uint64_t ptarget = 0;
        if (e) { pred = e->pht[e->hist] >= 2; ptarget = e->target; }
        if (pred != taken || (taken && ptarget != target)) miss = 1;
        if (!e && taken) e = btb_alloc(b->vaddr);
        if (e) {
            uint8_t *ctr = &e->pht[e->hist];
            if (taken && *ctr < 3) (*ctr)++;
            if (!taken && *ctr > 0) (*ctr)--;
            e->hist = (uint8_t)(((e->hist << 1) | taken) & 0xF);
            if (taken) e->target = target;
        }
        break;
    }
    case K_JMP:
    case K_CALL:
    case K_IJMP:
    case K_ICALL:
        if (!e || e->target != target) miss = 1;
        if (!e) e = btb_alloc(b->vaddr);
        e->target = target;
        if (b->kind == K_CALL || b->kind == K_ICALL) {
            rsb_top = (rsb_top + 1) & 3;
            rsb[rsb_top] = b->vaddr + b->len;
            if (rsb_n < 4) rsb_n++;
        }
        break;
    case K_RET:
        if (!rsb_n || rsb[rsb_top] != target) miss = 1;
        if (rsb_n) { rsb_top = (rsb_top + 3) & 3; rsb_n--; }
        break;
    default:
        break;
    }
    return miss;
}

/* ---- callbacks ---- */
static Insn *pending_branch;
static uint64_t last_iline = ~0ull;

static void write_results(void) {
    FILE *f = fopen(out_path, "w");
    if (!f) return;
    GHashTableIter it;
    gpointer k, v;
    g_hash_table_iter_init(&it, insns);
    fprintf(f, "# vaddr len kind exec l1d_rmiss l2d_rmiss wmiss l2_wmiss misalign reads writes "
               "l1i_miss l2i_miss mispredict taken dtlb_miss itlb_miss dstall istall\n");
    while (g_hash_table_iter_next(&it, &k, &v)) {
        Insn *in = v;
        if (!in->exec && in->kind != K_START) continue;
        fprintf(f, "%" PRIx64 " %u %u %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64
                   " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64
                   " %" PRIu64 " %" PRIu64 " %.1f %.1f\n",
                in->vaddr, in->len, in->kind, in->exec, in->l1d_rmiss, in->l2d_rmiss, in->wmiss, in->l2_wmiss,
                in->misalign, in->reads, in->writes, in->l1i_miss, in->l2i_miss, in->mispredict, in->taken,
                in->dtlb_miss, in->itlb_miss, in->dstall, in->istall);
    }
    fclose(f);
}

static struct qemu_plugin_register *reg_cr3, *reg_cr0;
static int regs_done;
static uint32_t read_reg(struct qemu_plugin_register *r) {
    uint32_t v = 0;
    GByteArray *b = g_byte_array_new();
    if (r && qemu_plugin_read_register(r, b) && b->len >= 4) memcpy(&v, b->data, 4);
    g_byte_array_free(b, TRUE);
    return v;
}
static void find_regs(void) {
    GArray *regs = qemu_plugin_get_registers();
    for (guint i = 0; i < regs->len; i++) {
        qemu_plugin_reg_descriptor *d = &g_array_index(regs, qemu_plugin_reg_descriptor, i);
        if (!strcmp(d->name, "cr3")) reg_cr3 = d->handle;
        if (!strcmp(d->name, "cr0")) reg_cr0 = d->handle;
    }
    g_array_free(regs, TRUE);
    regs_done = 1;
}
/* page tables, read from guest physical memory */
static uint32_t cr3;
static int paging;
static GByteArray *pbuf;
static uint32_t phys32(uint64_t pa) {
    uint32_t v = 0;
    if (qemu_plugin_read_memory_hwaddr(pa, pbuf, 4) == QEMU_PLUGIN_HWADDR_OPERATION_OK) memcpy(&v, pbuf->data, 4);
    return v;
}
/* what the page tables say of va: PDE and PTE addresses, 1 if a 4 MB page */
static int page_info(uint32_t va, uint32_t *pde_pa, uint32_t *pte_pa) {
    *pde_pa = (cr3 & ~0xfffu) + (va >> 22) * 4;
    uint32_t pde = phys32(*pde_pa);
    *pte_pa = (pde & ~0xfffu) + ((va >> 12) & 0x3ff) * 4;
    return (pde >> 7) & 1;
}

static Model *models[MAX_MODELS];
static int n_models, window;
static FILE *win_f;

/* map=FILE: the page directory at the first window, runs of alike entries in one line */
static FILE *map_f;
static void write_map(void) {
    uint32_t run = 0, first = 0, firstpa = 0; int kind = 0;
    fprintf(map_f, "cr3 %08x paging %d\n", cr3, paging);
    for (uint32_t d = 0; d <= 1024; d++) {
        uint32_t pde = d < 1024 ? phys32((cr3 & ~0xfffu) + d * 4) : 0;
        int k = !(pde & 1) ? 0 : (pde & 0x80) ? 2 : 1;
        uint32_t pa = k == 2 ? pde & 0xffc00000u : 0;
        if (run && k == kind && k != 1 && (k == 0 || pa == firstpa + run * 0x400000u)) { run++; continue; }
        if (run && kind) {
            if (kind == 2) fprintf(map_f, "linear %08x..%08x: %u pages of 4 MB at physical %08x\n", first << 22,
                                   ((first + run) << 22) - 1, run, firstpa);
        }
        if (k == 1) {
            uint32_t n = 0, lo = ~0u, hi = 0;
            for (uint32_t i = 0; i < 1024; i++) {
                uint32_t pte = phys32((pde & ~0xfffu) + i * 4);
                if (pte & 1) { uint32_t a = pte & ~0xfffu; n++; if (a < lo) lo = a; if (a > hi) hi = a; }
            }
            fprintf(map_f, "linear %08x..%08x: table at physical %08x, %u pages of 4 KB at physical %08x..%08x%s\n",
                    d << 22, ((d + 1) << 22) - 1, pde & ~0xfffu, n, lo, hi + 4095, pde & 0x10 ? ", uncached" : "");
        }
        run = k == 1 ? 0 : 1; kind = k; first = d; firstpa = pa;
    }
    fclose(map_f);
    map_f = NULL;
}

static void start_exec(unsigned int vcpu, void *udata) {
    (void)vcpu; (void)udata;
    if (!regs_done) find_regs();
    cr3 = read_reg(reg_cr3);
    paging = (int)(read_reg(reg_cr0) >> 31);
    if (map_f) write_map();
    for (int i = 0; i < n_models; i++) window_begin(models[i]);
    active = 1;
}

static void insn_exec(unsigned int vcpu, void *udata) {
    Insn *in = udata;
    (void)vcpu;
    if (!active) return;
    if (in->kind == K_STOP) {
        active = 0;
        pending_branch = NULL;
        for (int i = 0; i < n_models; i++) window_end(models[i], win_f, window, paging);
        window++;
        return;
    }
    double extra = 0;
    if (pending_branch) {
        int taken = in->vaddr != pending_branch->vaddr + pending_branch->len;
        if (taken) pending_branch->taken++;
        if (predict_and_update(pending_branch, taken, in->vaddr)) { pending_branch->mispredict++; extra = 4; }
        pending_branch = NULL;
    }
    in->exec++;
    for (int i = 0; i < n_models; i++) {
        models[i]->now += models[i]->p.cpi + extra;
        models[i]->w.insns++;
    }
    /* instruction fetch: each new 32-byte line touched */
    for (uint64_t line = in->vaddr >> 5; line <= (in->vaddr + in->len - 1) >> 5; line++) {
        if (line == last_iline) continue;
        last_iline = line;
        uint64_t pa = line << 5;
        if (paging) qemu_plugin_translate_vaddr(line << 5, &pa);
        for (int i = 0; i < n_models; i++) {
            Ev e = {0};
            double st = model_fetch(models[i], (uint32_t)(line << 5), (uint32_t)pa, paging, &e);
            if (!i) { in->istall += st; in->l1i_miss += e.l1; in->l2i_miss += e.l2; in->itlb_miss += e.tlb; }
        }
    }
    if (in->kind == K_CRMOV) /* cr0 or cr3 written: TLBs flushed */
        for (int i = 0; i < n_models; i++) tlb_flush(models[i]);
    if (in->kind != K_NORMAL && in->kind != K_OTHER_CF && in->kind != K_CRMOV) pending_branch = in;
}

static void mem_cb(unsigned int vcpu, qemu_plugin_meminfo_t info, uint64_t vaddr, void *udata) {
    Insn *in = udata;
    (void)vcpu;
    if (!active) return;
    unsigned size = 1u << qemu_plugin_mem_size_shift(info);
    int store = qemu_plugin_mem_is_store(info);
    uint64_t pa = vaddr;
    struct qemu_plugin_hwaddr *hw = qemu_plugin_get_hwaddr(info, vaddr);
    if (hw) {
        if (qemu_plugin_hwaddr_is_io(hw)) return; /* video memory and devices: not modeled */
        pa = qemu_plugin_hwaddr_phys_addr(hw);
    }
    if (size > 1 && (vaddr & (size - 1)) && ((vaddr & 7) + size > 8 || size <= 4)) in->misalign++;
    if (store) in->writes++;
    else in->reads++;
    int lines = (int)(((vaddr + size - 1) >> 5) - (vaddr >> 5)) + 1;
    for (int k = 0; k < lines; k++) {
        uint64_t va = k ? ((vaddr >> 5) + k) << 5 : vaddr;
        uint64_t p = pa + (va - vaddr);
        if (k && !(va & 0xfff) && paging) qemu_plugin_translate_vaddr(va, &p);
        for (int i = 0; i < n_models; i++) {
            Ev e = {0};
            double st = model_data(models[i], (uint32_t)va, (uint32_t)p, store, paging, &e);
            if (!i) {
                in->dstall += st;
                in->dtlb_miss += e.tlb;
                if (store) { in->wmiss += e.l1; in->l2_wmiss += e.l2; }
                else { in->l1d_rmiss += e.l1; in->l2d_rmiss += e.l2; }
            }
        }
    }
}

static int classify(const uint8_t *b, int len) {
    int i = 0;
    while (i < len && (b[i] == 0x66 || b[i] == 0x67 || b[i] == 0xF0 || b[i] == 0xF2 || b[i] == 0xF3 ||
                       b[i] == 0x2E || b[i] == 0x36 || b[i] == 0x3E || b[i] == 0x26 || b[i] == 0x64 || b[i] == 0x65))
        i++;
    if (len >= 3 && b[0] == 0x66 && b[1] == 0x87 && b[2] == 0xDB) return K_START;
    if (len >= 3 && b[0] == 0x66 && b[1] == 0x87 && b[2] == 0xC9) return K_STOP;
    if (i >= len) return K_NORMAL;
    uint8_t op = b[i];
    if (op == 0x0F && i + 2 < len && b[i + 1] == 0x22 && (((b[i + 2] >> 3) & 7) == 3 || ((b[i + 2] >> 3) & 7) == 0))
        return K_CRMOV;
    if (op >= 0x70 && op <= 0x7F) return K_COND;
    if (op >= 0xE0 && op <= 0xE3) return K_COND;
    if (op == 0x0F && i + 1 < len && b[i + 1] >= 0x80 && b[i + 1] <= 0x8F) return K_COND;
    if (op == 0xEB || op == 0xE9) return K_JMP;
    if (op == 0xE8) return K_CALL;
    if (op == 0xC3 || op == 0xC2) return K_RET;
    if (op == 0xFF && i + 1 < len) {
        int reg = (b[i + 1] >> 3) & 7;
        if (reg == 2) return K_ICALL;
        if (reg == 4) return K_IJMP;
        if (reg == 3 || reg == 5) return K_OTHER_CF;
    }
    if (op == 0xCD || op == 0xCF || op == 0xEA || op == 0x9A || op == 0xCA || op == 0xCB || op == 0xCC)
        return K_OTHER_CF;
    return K_NORMAL;
}

static void tb_trans(qemu_plugin_id_t id, struct qemu_plugin_tb *tb) {
    (void)id;
    size_t n = qemu_plugin_tb_n_insns(tb);
    for (size_t i = 0; i < n; i++) {
        struct qemu_plugin_insn *qi = qemu_plugin_tb_get_insn(tb, i);
        uint64_t va = qemu_plugin_insn_vaddr(qi);
        g_mutex_lock(&lock);
        Insn *in = g_hash_table_lookup(insns, &va);
        if (!in) {
            in = g_new0(Insn, 1);
            in->vaddr = va;
            uint8_t bytes[16];
            size_t len = qemu_plugin_insn_data(qi, bytes, sizeof bytes);
            in->len = (uint8_t)qemu_plugin_insn_size(qi);
            in->kind = (uint8_t)classify(bytes, (int)len);
            g_hash_table_insert(insns, &in->vaddr, in);
        }
        g_mutex_unlock(&lock);
        if (in->kind == K_START) {
            qemu_plugin_register_vcpu_insn_exec_cb(qi, start_exec, QEMU_PLUGIN_CB_R_REGS, in);
            continue;
        }
        qemu_plugin_register_vcpu_insn_exec_cb(qi, insn_exec, QEMU_PLUGIN_CB_NO_REGS, in);
        qemu_plugin_register_vcpu_mem_cb(qi, mem_cb, QEMU_PLUGIN_CB_NO_REGS, QEMU_PLUGIN_MEM_RW, in);
    }
}

static void at_exit(qemu_plugin_id_t id, void *p) {
    (void)id;
    (void)p;
    if (!done) write_results();
    if (win_f) fclose(win_f);
}

QEMU_PLUGIN_EXPORT int qemu_plugin_install(qemu_plugin_id_t id, const qemu_info_t *info, int argc, char **argv) {
    (void)info;
    for (int i = 0; i < argc; i++)
        if (!strncmp(argv[i], "out=", 4)) out_path = g_strdup(argv[i] + 4);
        else if (!strncmp(argv[i], "win=", 4)) win_f = fopen(argv[i] + 4, "w");
        else if (!strncmp(argv[i], "map=", 4)) map_f = fopen(argv[i] + 4, "w");
        else if (!strncmp(argv[i], "cfg=", 4) && n_models < MAX_MODELS) {
            models[n_models] = model_new(argv[i] + 4);
            if (!models[n_models++]) return -1;
        } else { fprintf(stderr, "p5mem: bad argument %s\n", argv[i]); return -1; }
    if (!n_models) models[n_models++] = model_new("tx");
    pbuf = g_byte_array_new();
    window_header(win_f);
    insns = g_hash_table_new(g_int64_hash, g_int64_equal);
    qemu_plugin_register_vcpu_tb_trans_cb(id, tb_trans);
    qemu_plugin_register_atexit_cb(id, at_exit, NULL);
    return 0;
}
