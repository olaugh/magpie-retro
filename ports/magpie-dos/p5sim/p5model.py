#!/usr/bin/env python3
"""Pentium MMX (P55C) cycle model: static pairing simulation per basic block plus dynamic
penalties from the p5mem plugin (memory stalls, branch mispredictions, misaligned accesses).
A copy of dec18-mmxchess/tools/p5sim/p5model.py. Changed: data and instruction stalls are the
clocks p5mem.h charged each instruction (first cfg= of the run), page walks included, in
place of the flat l2_hit, mem and write_miss costs, which serve old traces only.

usage: p5model.py <exe> <trace.out> [--mhz 233] [--top N] [--listing FUNC ...] [--nodes N]

Pipeline rules follow Intel's Pentium optimization manual and Agner Fog's "The
microarchitecture of Intel, AMD and VIA CPUs" (Pentium / Pentium MMX chapters):
  - two in-order pipes, U and V; pairing classes UV, PU (U only), PV (V only), NP;
  - the second instruction of a pair may not read or write a register the first writes,
    except flags for a conditional jump and ESP for push/pop/call/ret;
  - an instruction with both a displacement and an immediate, or with a 66/67/segment/
    rep prefix, can only go in U; a prefix costs one clock;
  - MMX: two multiplies or two shift/pack/unpack ops cannot pair; an MMX instruction that
    accesses memory or an integer register goes in U only; multiplies have latency 3 and
    throughput 1; other MMX results are ready the next clock; an MMX register written in
    one clock cannot be stored in the next;
  - AGI: a register written in one clock and used for an address in the next costs a clock;
  - read-modify-write ALU ops take 3 clocks, ALU ops with a memory source 2;
  - mispredicted branches cost 4 clocks in U, 5 in V.
Within a block the simulation starts with an empty pipeline; cross-block pairing and
dependencies are ignored.
"""
import collections
import os
import re
import subprocess
import sys

# ---- memory-system and penalty parameters (233 MHz core, 66 MHz bus, 512 KB L2) ----
P = dict(
    l2_hit=11,        # L1 miss served by pipeline-burst L2: ~3 bus clocks to first word
    mem=40,           # L2 miss to SDRAM/EDO: ~8-10 bus clocks to first word, mixed page hits
    write_miss=1,     # writes that miss L1 go through the write buffers; small average cost
    misalign=3,       # misaligned access
    mispredict_u=4,
    mispredict_v=5,
)

TOOL = os.environ.get("DJ", "/Users/john/sources/dec18-mmxchess/third_party/djgpp-x/djgpp/bin/i586-pc-msdosdjgpp-")

REG32 = {}
for r32, parts in {
    "eax": ["eax", "ax", "al", "ah"], "ebx": ["ebx", "bx", "bl", "bh"], "ecx": ["ecx", "cx", "cl", "ch"],
    "edx": ["edx", "dx", "dl", "dh"], "esi": ["esi", "si"], "edi": ["edi", "di"], "ebp": ["ebp", "bp"],
    "esp": ["esp", "sp"],
}.items():
    for p in parts:
        REG32[p] = r32
for i in range(8):
    REG32[f"mm{i}"] = f"mm{i}"

MMX_MUL = {"pmullw", "pmulhw", "pmaddwd"}
MMX_SHIFT_PREFIXES = ("psll", "psrl", "psra", "pack", "punpck")

ALU2 = {"add", "sub", "and", "or", "xor", "cmp", "test", "adc", "sbb"}
UV_PLAIN = {"mov", "lea", "nop", "inc", "dec", "push", "pop"} | {"add", "sub", "and", "or", "xor", "cmp", "test"}
PU = {"adc", "sbb", "shl", "shr", "sar", "sal", "rol", "ror", "rcl", "rcr"}
NP_CYCLES = {
    "movzb": 3, "movzw": 3, "movsb": 3, "movsw": 3,  # movzx/movsx (AT&T movzbl etc.)
    "imul": 9, "mul": 9, "div": 41, "idiv": 46, "cltd": 2, "cwtl": 3, "cbtw": 3, "cwtd": 2,
    "neg": 1, "not": 1, "xchg": 2, "leave": 3, "ret": 2, "bsf": 20, "bsr": 20, "bswap": 1,
    "bt": 4, "bts": 4, "btr": 4, "btc": 4, "sahf": 2, "lahf": 2, "cld": 2, "std": 2, "clc": 2,
    "stc": 2, "emms": 6, "rdtsc": 20, "cpuid": 50, "shld": 4, "shrd": 4, "in": 20, "out": 20, "set": 2, "stos": 1, "movs": 1, "scas": 1,
    "cmps": 1, "lods": 1, "sar_cl": 4, "shl_cl": 4, "shr_cl": 4, "rol_cl": 4, "ror_cl": 4,
}

COND_JUMPS = re.compile(r"^j(n?[ozscpe]|n?[abgl]e?|mp|e?cxz|pe|po)$")


def base_mnemonic(m):
    """Strip AT&T size suffixes: addl -> add, movzbl -> movzb (kept distinct)."""
    if m.startswith(("movzb", "movzw", "movsb", "movsw")) and len(m) == 6:
        return m[:5]
    if m.startswith("set") and len(m) <= 6:
        return "set"
    if m.startswith(("stos", "movs", "scas", "cmps", "lods")) and len(m) == 5:
        return m[:4]
    for suf in ("l", "w", "b"):
        if m.endswith(suf) and m[:-1] in UV_PLAIN | PU | ALU2 | {"neg", "not", "imul", "mul", "div", "idiv", "xchg", "bt", "bts", "btr", "btc"}:
            return m[:-1]
    return m


def split_operands(s):
    out, depth, cur = [], 0, ""
    for ch in s:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


class Op:
    def __init__(self, text):
        self.text = text
        self.reg = None
        self.imm = False
        self.mem = False
        self.addr_regs = []
        self.disp = False
        t = text
        if t.startswith("*"):
            t = t[1:]
        if t.startswith("%"):
            self.reg = REG32.get(t[1:])
            if t[1:].startswith("st"):
                self.reg = "st"
        elif t.startswith("$"):
            self.imm = True
        else:
            self.mem = True
            m = re.match(r"(?:%\w+:)?([^()]*)(?:\(([^)]*)\))?$", t)
            if m:
                self.disp = bool(m.group(1).strip()) and m.group(1).strip() not in ("0", "0x0")
                if m.group(2):
                    for r in m.group(2).split(","):
                        r = r.strip()
                        if r.startswith("%"):
                            self.addr_regs.append(REG32.get(r[1:], r[1:]))
            else:
                self.disp = True


class Insn:
    def __init__(self, addr, raw, text):
        self.addr, self.raw, self.text = addr, raw, text
        parts = text.split(None, 1)
        self.mn = parts[0] if parts else ""
        if self.mn in ("rep", "repz", "repnz", "lock") and len(parts) > 1:
            sub = parts[1].split(None, 1)
            self.mn = sub[0]
            parts = [self.mn] + sub[1:]
        operand_text = parts[1] if len(parts) > 1 else ""
        operand_text = re.sub(r"\s*<[^>]*>", "", operand_text)
        self.ops = [Op(o) for o in split_operands(operand_text)] if operand_text else []
        if self.mn == "xchg" and len(self.ops) == 2 and self.ops[0].text == self.ops[1].text:
            self.mn = "nop"  # padding (66 90 and similar)
        if self.mn == "lea" and len(self.ops) == 2 and re.match(r"^0x0\(%(\w+),%eiz,1\)$|^0x0\(%(\w+)\)$", self.ops[0].text):
            self.mn = "nop"
        self.prefix = any(b in (0x66, 0x67, 0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65, 0xF2, 0xF3) for b in self.leading_prefixes())
        self.classify()

    def leading_prefixes(self):
        out = []
        for b in self.raw:
            if b in (0x66, 0x67, 0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65, 0xF2, 0xF3, 0xF0):
                out.append(b)
            else:
                break
        return out

    def classify(self):
        mn = self.mn
        b = base_mnemonic(mn)
        ops = self.ops
        self.base = b
        self.reads, self.writes = set(), set()
        self.addr_regs = set()
        self.mem_read = self.mem_write = False
        self.cycles = 1
        self.pair = "NP"
        self.mmx = mn.startswith("p") and any(o.reg and o.reg.startswith("mm") for o in ops) or mn in ("movq", "movd", "emms")
        self.mmx_mul = mn in MMX_MUL
        self.mmx_shift = mn.startswith(MMX_SHIFT_PREFIXES)
        self.is_branch = bool(COND_JUMPS.match(mn)) or mn in ("call", "calll", "ret", "retl", "jmp")
        self.cond_branch = bool(COND_JUMPS.match(mn)) and mn not in ("jmp",)
        for o in ops:
            self.addr_regs.update(o.addr_regs)
        mem_ops = [o for o in ops if o.mem and not self.is_branch and b != "lea"]
        has_imm = any(o.imm for o in ops)
        has_disp_mem = any(o.mem and o.disp for o in ops)
        src = ops[0] if ops else None
        dst = ops[-1] if ops else None

        def r(o):
            if o is not None and o.reg:
                self.reads.add(o.reg)

        def w(o):
            if o is not None and o.reg:
                self.writes.add(o.reg)

        if self.mmx:
            for o in ops:
                r(o)
            if mn not in ("emms",):
                w(dst)
            if mn in ("movq", "movd"):
                self.reads.discard(dst.reg if dst and dst.reg else None)
            self.mem_read = any(o.mem for o in ops[:-1]) or (dst is not None and dst.mem and False)
            self.mem_write = dst is not None and dst.mem
            if mn != "movq" and mn != "movd" and any(o.mem for o in ops):
                self.mem_read = True
            int_reg = any(o.reg and not o.reg.startswith("mm") for o in ops)
            self.pair = "PU" if (self.mem_read or self.mem_write or int_reg) else "UV"
            if mn == "emms":
                self.pair, self.cycles = "NP", NP_CYCLES["emms"]
            self.latency = 3 if self.mmx_mul else 1
            return
        self.latency = 1
        if b in ("mov",):
            r(src)
            w(dst)
            self.mem_read = src is not None and src.mem
            self.mem_write = dst is not None and dst.mem
            self.pair = "UV"
            if has_imm and has_disp_mem:
                self.pair = "PU"
        elif b == "nop":
            self.pair = "UV"
        elif b == "lea":
            w(dst)
            self.pair = "UV"
        elif b in ALU2:
            r(src)
            r(dst)
            if b not in ("cmp", "test"):
                w(dst)
            self.writes.add("flags")
            self.mem_read = any(o.mem for o in ops)
            self.mem_write = dst is not None and dst.mem and b not in ("cmp", "test")
            self.pair = "PU" if b in ("adc", "sbb") else "UV"
            if b in ("adc", "sbb"):
                self.reads.add("flags")
            if b == "test" and has_imm and not (dst and dst.reg == "eax"):
                self.pair = "NP"
            if has_imm and has_disp_mem and self.pair == "UV":
                self.pair = "PU"
            if self.mem_write:
                self.cycles = 3
            elif self.mem_read:
                self.cycles = 2
        elif b in ("inc", "dec"):
            r(dst)
            w(dst)
            self.writes.add("flags")
            self.mem_read = self.mem_write = dst is not None and dst.mem
            self.pair = "UV"
            if self.mem_write:
                self.cycles = 3
        elif b in ("push",):
            r(src)
            self.reads.add("esp")
            self.writes.add("esp")
            self.mem_write = True
            self.mem_read = src is not None and src.mem
            self.pair = "UV" if not self.mem_read else "NP"
            if self.mem_read:
                self.cycles = 2
        elif b in ("pop",):
            w(dst)
            self.reads.add("esp")
            self.writes.add("esp")
            self.mem_read = True
            self.pair = "UV" if (dst and dst.reg) else "NP"
            if self.pair == "NP":
                self.cycles = 3
        elif b in ("shl", "shr", "sar", "sal", "rol", "ror", "rcl", "rcr"):
            r(dst)
            w(dst)
            self.writes.add("flags")
            by_cl = len(ops) == 2 and ops[0].reg == "ecx"
            if by_cl:
                self.reads.add("ecx")
                self.pair, self.cycles = "NP", 4
            elif b in ("rcl", "rcr") and not (len(ops) == 1 or (ops[0].text in ("$1", "$0x1"))):
                self.pair, self.cycles = "NP", 8
            else:
                self.pair = "PU"
            if dst is not None and dst.mem:
                self.mem_read = self.mem_write = True
                self.cycles = max(self.cycles, 3)
        elif self.cond_branch:
            self.reads.add("flags")
            self.pair = "PV"
        elif mn in ("jmp",):
            if ops and (ops[0].text.startswith("*")):
                self.pair, self.cycles = "NP", 2
                for o in ops:
                    r(o)
            else:
                self.pair = "PV"
        elif mn in ("call", "calll"):
            self.reads.add("esp")
            self.writes.add("esp")
            self.mem_write = True
            if ops and ops[0].text.startswith("*"):
                self.pair, self.cycles = "NP", 2
                r(ops[0])
            else:
                self.pair = "PV"
        elif mn in ("ret", "retl"):
            self.reads.add("esp")
            self.writes.add("esp")
            self.mem_read = True
            self.pair, self.cycles = "NP", 2
        else:
            key = b
            if b in ("shl", "shr", "sar", "rol", "ror"):
                key = b + "_cl"
            self.pair = "NP"
            self.cycles = NP_CYCLES.get(key, None)
            if self.cycles is None:
                self.cycles = 2
                self.unknown = True
            for o in ops:
                r(o)
            if len(ops) >= 1:
                w(dst)
            if b in ("imul", "mul") and len(ops) == 1:
                self.reads.add("eax")
                self.writes.update({"eax", "edx"})
            if b in ("div", "idiv"):
                self.reads.update({"eax", "edx"})
                self.writes.update({"eax", "edx"})
            if b in ("cltd", "cwtd"):
                self.reads.add("eax")
                self.writes.add("edx")
            if b in ("cwtl", "cbtw"):
                self.reads.add("eax")
                self.writes.add("eax")
            if b in ("stos", "movs", "scas", "cmps", "lods"):
                self.reads.update({"ecx", "edi", "esi", "eax"})
                self.writes.update({"ecx", "edi", "esi"})
            if b == "set":
                self.reads.add("flags")
            if b in ("neg", "not") and dst is not None and dst.mem:
                self.cycles = 3
            self.mem_read = any(o.mem for o in ops)
            self.mem_write = dst is not None and dst.mem
            self.writes.add("flags")
        if self.prefix and self.pair in ("UV", "PV"):
            self.pair = "PU"
        self.reads.discard(None)
        self.writes.discard(None)


def can_pair(u, v):
    if u.pair not in ("UV", "PU") or v.pair not in ("UV", "PV"):
        return False
    if v.prefix:
        return False
    deps = u.writes & (v.reads | v.writes)
    if "flags" not in v.reads or v.cond_branch:
        deps.discard("flags")  # flag WAW does not block pairing; cmp/jcc pairs
    if u.base in ("push", "pop") and v.base in ("push", "pop", "call"):
        deps.discard("esp")
    if v.base in ("push", "pop") and u.base in ("push", "pop"):
        deps.discard("esp")
    if deps:
        return False
    if u.mmx and v.mmx:
        if u.mmx_mul and v.mmx_mul:
            return False
        if u.mmx_shift and v.mmx_shift:
            return False
    if v.mmx and (v.mem_read or v.mem_write):
        return False
    if u.cycles > 1 and v.cycles > 1:
        pass
    return True


def simulate_block(insns):
    """Returns (cycles, per-insn (issue cycle, pipe)) for one execution of the block."""
    ready = collections.defaultdict(int)     # register -> first clock its value can be read
    written_at = collections.defaultdict(lambda: -10)  # register -> clock it was last written
    mmx_written_at = collections.defaultdict(lambda: -10)
    t = 0
    sched = []
    i = 0
    n = len(insns)

    def earliest(x):
        e = t
        for r in x.reads:
            e = max(e, ready[r])
        for r in x.addr_regs:
            e = max(e, ready[r])
            if written_at[r] == e - 1 or written_at[r] >= e:  # AGI: written in the previous clock
                e = max(e, written_at[r] + 2)
        if x.mmx and x.mem_write:
            for r in x.reads:
                if r.startswith("mm") and mmx_written_at[r] >= e - 1:
                    e = max(e, mmx_written_at[r] + 2)
        return e

    while i < n:
        u = insns[i]
        tu = earliest(u)
        extra = 1 if u.prefix else 0
        tu += extra
        paired = None
        if i + 1 < n and u.pair in ("UV", "PU"):
            v = insns[i + 1]
            if can_pair(u, v) and earliest(v) <= tu:
                paired = v
        occ = u.cycles
        if paired is not None:
            occ = max(occ, paired.cycles)
        for x, pipe in ((u, "U"), (paired, "V")):
            if x is None:
                continue
            sched.append((tu, pipe))
            done = tu + (x.latency if x.mmx else x.cycles)
            for r in x.writes:
                ready[r] = max(ready[r], done)
                written_at[r] = tu + x.cycles - 1
                if r.startswith("mm"):
                    mmx_written_at[r] = tu + x.latency - 1
        t = tu + (1 if (u.mmx and paired is None and u.mmx_mul) else occ)
        i += 2 if paired is not None else 1
    return t, sched


def main():
    exe, trace = sys.argv[1], sys.argv[2]
    args = sys.argv[3:]
    mhz = float(args[args.index("--mhz") + 1]) if "--mhz" in args else 233.0
    top = int(args[args.index("--top") + 1]) if "--top" in args else 25
    nodes = int(args[args.index("--nodes") + 1]) if "--nodes" in args else 0
    listings = [args[i + 1] for i, a in enumerate(args) if a == "--listing"]

    # disassembly
    dis = subprocess.run([TOOL + "objdump", "-d", "--no-addresses" if False else "-d", exe],
                         capture_output=True, text=True).stdout
    insns = {}
    order = []
    func_of = {}
    cur_func = None
    last = None
    for line in dis.splitlines():
        m = re.match(r"^([0-9a-f]+) <([^>]+)>:", line)
        if m:
            cur_func = m.group(2).lstrip("_")
            continue
        m = re.match(r"^\s+([0-9a-f]+):\t([0-9a-f ]+)\t?(.*)$", line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        raw = bytes.fromhex(m.group(2).replace(" ", ""))
        text = m.group(3).strip()
        if not text and last is not None:  # continuation of a long instruction's bytes
            last.raw += raw
            continue
        ins = Insn(addr, raw, text)
        insns[addr] = ins
        order.append(addr)
        func_of[addr] = cur_func
        last = ins

    # trace
    tr = {}
    start_vaddr = None
    for line in open(trace):
        if line.startswith("#"):
            continue
        f = line.split()
        va = int(f[0], 16)
        vals = [float(x) if '.' in x else int(x) for x in f[1:]]
        kind = vals[1]
        if kind == 8:
            start_vaddr = va
        tr[va] = vals
    marker = [a for a in order if insns[a].raw[:3] == b"\x66\x87\xdb"]
    if start_vaddr is None or len(marker) != 1:
        sys.exit("cannot locate the start marker in trace and binary")
    delta = start_vaddr - marker[0]

    stat = collections.defaultdict(lambda: collections.Counter())
    per_insn = {}
    unknown = collections.Counter()
    executed = []
    for va, vals in tr.items():
        a = va - delta
        if a in insns and vals[2] > 0:
            executed.append(a)
    executed.sort()
    outside = sum(vals[2] for va, vals in tr.items() if (va - delta) not in insns and vals[1] != 8)

    # basic blocks: split after control flow, at count changes and address gaps
    blocks = []
    cur = []
    prev = None
    for a in executed:
        cnt = tr[a + delta][2]
        if cur:
            p = insns[prev]
            pc = tr[prev + delta][2]
            # counts can differ by a few where an interrupt restarted an instruction
            if p.is_branch or tr[prev + delta][1] != 0 or abs(cnt - pc) > max(2, pc // 1000) or a != prev + len(p.raw):
                blocks.append(cur)
                cur = []
        cur.append(a)
        prev = a
    if cur:
        blocks.append(cur)

    total = collections.Counter()
    for blk in blocks:
        cnt = tr[blk[0] + delta][2]
        cyc, sched = simulate_block([insns[a] for a in blk])
        fn = func_of[blk[0]]
        stat[fn]["pipe"] += cyc * cnt
        stat[fn]["insns"] += len(blk) * cnt
        for a, (tissue, pipe) in zip(blk, sched):
            per_insn[a] = (tissue, pipe, cnt)
            if getattr(insns[a], "unknown", False):
                unknown[insns[a].mn] += cnt
        for a in blk:
            v = tr[a + delta]
            _len, kind, ex, l1r, l2r, wm, l2w, mis, rd, wr, l1i, l2i, mp, tk = v[:14]
            ins = insns[a]
            pipe = per_insn[a][1]
            pen = collections.Counter()
            pen["dcache"] = (l1r - l2r) * P["l2_hit"] + l2r * (P["l2_hit"] + P["mem"]) + wm * P["write_miss"]
            pen["icache"] = (l1i - l2i) * P["l2_hit"] + l2i * (P["l2_hit"] + P["mem"])
            if len(v) >= 18:
                pen["dcache"], pen["icache"] = v[16], v[17]
            pen["branch"] = mp * (P["mispredict_v"] if pipe == "V" else P["mispredict_u"])
            pen["misalign"] = mis * P["misalign"]
            for k, x in pen.items():
                stat[fn][k] += x
                total[k] += x
            per_insn[a] = per_insn[a] + (sum(pen.values()),)
        total["pipe"] += cyc * cnt
        total["insns"] += len(blk) * cnt

    cycles = sum(total[k] for k in ("pipe", "dcache", "icache", "branch", "misalign"))
    print(f"P55C model: {cycles / 1e6:.1f}M cycles = {cycles / mhz / 1e6:.3f} s at {mhz:.0f} MHz; "
          f"{total['insns'] / 1e6:.1f}M instructions, {cycles / max(total['insns'], 1):.2f} CPI")
    if nodes:
        print(f"nodes {nodes}: {nodes / (cycles / mhz / 1e6):.0f} nodes/s, {cycles / nodes:.0f} cycles/node")
    print("  breakdown: " + ", ".join(f"{k} {100 * total[k] / cycles:.1f}%" for k in ("pipe", "dcache", "icache", "branch", "misalign")))
    if outside:
        print(f"  ({outside / 1e6:.2f}M instructions executed outside the binary were not modeled)")
    if unknown:
        print("  unmodeled mnemonics (2 clocks assumed): " + ", ".join(f"{m}:{c}" for m, c in unknown.most_common(8)))
    print(f"\n{'%':>6} {'Mcyc':>8} {'pipe':>6} {'dcache':>6} {'branch':>6} {'CPI':>5}  function")
    rows = sorted(stat.items(), key=lambda kv: -sum(kv[1][k] for k in ("pipe", "dcache", "icache", "branch", "misalign")))
    for fn, s in rows[:top]:
        c = sum(s[k] for k in ("pipe", "dcache", "icache", "branch", "misalign"))
        print(f"{100 * c / cycles:5.1f}% {c / 1e6:8.1f} {100 * s['pipe'] / c:5.0f}% {100 * s['dcache'] / c:5.0f}% "
              f"{100 * s['branch'] / c:5.0f}% {c / max(s['insns'], 1):5.2f}  {fn}")

    for fn in listings:
        print(f"\n---- {fn} (issue clock within block, pipe, executions, penalty clocks) ----")
        for a in order:
            if func_of[a] != fn:
                continue
            if a in per_insn:
                tissue, pipe, cnt, pen = per_insn[a]
                print(f"{a:8x} {tissue:3d} {pipe} {cnt:10d} {pen:9.0f}  {insns[a].text}")
            else:
                print(f"{a:8x}   -   {'':10} {'':9}  {insns[a].text}")


if __name__ == "__main__":
    main()
