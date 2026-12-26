#!/usr/bin/env python3
"""players.py: how each program is started.  players.py A B JUDGE RULE PAIRS [SEED] plays a match and prints it.
Lists: one file per lexicon, upper case, one word a line; what else a program needs is made from it once, in its own work directory."""
import os, statistics as st, subprocess, sys, time
from referee import *
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); H = os.path.expanduser("~")
LEX = {"TWL98": H + "/sources/nov02-magpie/data/lexica/TWL98.txt"}
load = lambda f: {w.strip().upper() for w in open(f) if w.strip()}
def made(path, make):
    if not os.path.exists(path): os.makedirs(os.path.dirname(path), exist_ok=True); make()
    return path
def crab(lex): return LineBot("Crab", [R + "/engines/fast/work/crab_line", LEX[lex]], list=LEX[lex])
def christopher(lex, name="Christopher", prog="wc_line"):
    f = R + "/engines/wcscrabble/work/lists/%s.lc" % lex.lower(); made(f, lambda: open(f, "w").writelines(w.strip().lower() + "\n" for w in open(LEX[lex])))
    return LineBot(name, [R + "/engines/wcscrabble/work/" + prog, f], list=f)
def quackle(lex, player="Static Player", v="0.97", name=None, prog=None, graph=None):       # graph "own": the release's own word graph, without a gaddag, as it was sent out for TWL98
    q = R + "/engines/quackle"; f = q + "/work/lists/" + lex.lower(); made(f + ".gaddag", lambda: subprocess.check_call([sys.executable, "-I", q + "/mkgraph.py", LEX[lex], f]))
    if graph == "own": f = q + "/work/quackle-%s/data/lexica/%s" % ("1.0.4" if (v, lex) == ("1.1.0", "TWL98") else v, lex.lower())
    return LineBot(name or "Quackle %s %s" % (v, player.split()[0]), [q + "/work/" + (prog or "quackle_line-" + v), q + "/work/quackle-%s/data" % v, lex.lower(), f, player])
PLAYERS = {"crab": crab, "christopher": christopher, "quackle": quackle, "quackle20": lambda lex: quackle(lex, "Twenty Second Championship Player"),
    "christopher-original": lambda lex: christopher(lex, "Christopher, unpatched", "wc_original")}
QUACKLES = "0.91 0.92 0.93 0.94 0.95 0.96 0.97 0.98 1.0 1.0.1 1.0.2 1.0.3 1.0.4 1.1.0".split()
QUACKLE_SIM = {"0.91": "Strong Player", "0.92": "Strong Player", "0.93": "Bogowin", "0.94": "Twenty Second Player"}
for v in QUACKLES:              # as sent out, without a gaddag; 1.1.0 came without TWL98 and gets the word graph of 1.0.4, whose format it still reads
    def add(end, player, prog=None, v=v): PLAYERS["quackle-%s%s" % (v, end)] = lambda lex: quackle(lex, player, v, "Quackle %s%s" % (v, end.replace("-", " ") or " static"), prog and prog + v, "own")
    add("", "Static Player"); add("-speedy", "Speedy Player"); add("-checked", "Speedy Player", "quackle_asan-"); add("-sim", QUACKLE_SIM.get(v, "Twenty Second Championship Player"))
MACONDOS = "0.2.10 0.2.11 0.4.4 0.4.8 0.4.13 0.5.0 0.6.1 0.6.4 0.6.8 0.8.5 0.8.10 0.10.1 0.11.5 0.12.3 0.13.1 0.14.0 1.1.0".split()
def macondo(lex, v, who):       # who: static, endgame, sim; MTHREADS threads and MSECONDS seconds a turn for the last two
    m = R + "/engines/macondo/work/"; made(m + "macondo-1.1.0/data/lexica/gaddag/%s.kwg" % lex, lambda: subprocess.check_call(["bash", R + "/engines/macondo/lexicon.sh", lex, LEX[lex]]))
    return LineBot("Macondo %s %s" % (v, who), ([m + "bin/siu_line", m + "bin/macondo-zig-" + v] if v[0] == "1" else [m + "bin/macondo_line-" + v]) + [m + "macondo-%s/data" % v, lex, who, os.environ.get("MTHREADS", "1"), os.environ.get("MSECONDS", "5")])
for v in MACONDOS:              # 0.2.10 has neither solver nor simulation, 0.2.11 no simulation
    for who in ("static", "endgame", "sim")[:1 if v == "0.2.10" else 2 if v == "0.2.11" else 3]: PLAYERS["macondo-" + v + ("" if who == "static" else "-" + who)] = lambda lex, v=v, who=who: macondo(lex, v, who)
def woogles(name, number):       # the weakened bots of Woogles up to December 2026 (engines/macondo/WOOGLES-BOTS.md 3a), engine 0.14.0; their chance has no seed, so games do not repeat
    def f(lex):
        m = R + "/engines/macondo/work/"; made(m + "macondo-0.14.0/data/lexica/gaddag/ECWL.kwg", lambda: subprocess.check_call(["bash", R + "/engines/macondo/lexicon.sh", "ECWL", m + "cel/ECWL.txt"])); made(m + "macondo-1.1.0/data/lexica/gaddag/%s.kwg" % lex, lambda: subprocess.check_call(["bash", R + "/engines/macondo/lexicon.sh", lex, LEX[lex]]))
        return LineBot(name, [m + "bin/macondo_line-0.14.0", m + "macondo-0.14.0/data", lex, "bot%d" % number, "1", "0"])
    return f
PLAYERS.update({"beginnerbot": woogles("BeginnerBot", 1), "basicbot": woogles("BasicBot", 2), "betterbot": woogles("BetterBot", 4), "steebot-walk": woogles("STEEBot, walk", 8)})
MV = R + "/engines/maven/work/sim/"; ML = MV + "lists/"
def maven(name, prog, arg, data=None): return lambda lex: LineBot(name, ["env"] + (["DICT=" + ML + data] if data else []) + [MV + prog, "line"] + arg)
PLAYERS.update({"maven-mac": maven("Mac Maven", "maven-mac", ["NA"]), "maven-mac-uk": maven("Mac Maven, UK words", "maven-mac", ["UK"]), "maven-mac-both": maven("Mac Maven, both lists", "maven-mac", ["both"]),
    "maven-windows": maven("Windows Maven, maventwl.exe", "maven-win", [], "maventwl.data"), "maven-windows-osw": maven("Windows Maven, MAVEN2.EXE", "maven-win", [], "MAVEN2.data"), "maven-windows-dd": maven("Windows Maven, MAVENDD.EXE", "maven-win", [], "MAVENDD.data"),
    "maven-windows-mac-words": maven("Windows Maven with the Mac's NA words", "maven-win", [])})      # the last is no release: it compares the play alone
if __name__ == "__main__":
    a, b, lex, rule, pairs = sys.argv[1:6]; seed = sys.argv[6] if len(sys.argv) > 6 else "1"; p = [PLAYERS[a](lex), PLAYERS[b](lex)]; J = load(LEX[lex]); t = time.time()
    for x in p: n, k, wrong = exam(x, J, J); print("%s: word exam %d of %d %s" % (x.name, n, k, wrong or ""))
    out, tot = match(p, J, rule, int(pairs), seed, faults=os.environ.get("FAULTS", "forfeit")); full = [x for x in out if not (x[0].forfeit or x[1].forfeit)] or [[(0, 0)] * 2] * 2; d = [(x[0] - x[1] + y[0] - y[1]) / 2 for x, y in full]; full = full * (2 if len(full) < 2 else 1); d = d * (2 if len(d) < 2 else 1); g = [z for x in full for z in x]; w = sum(z.win() for x in out for z in x)
    print("%s - %s, %s, %s: %g of %d, %+.1f +- %.1f points a game (one standard error), average %.0f - %.0f, %.0f s" % (p[0].name, p[1].name, lex, rule, w, 2 * len(out), st.mean(d), st.stdev(d) / len(d) ** .5, st.mean(x for x, _ in g), st.mean(y for _, y in g), time.time() - t))
    for x, k in zip(p, tot): print("   %-20s %s" % (x.name, " ".join("%s %d" % z for z in k.items() if z[1])))
    lost = [z.forfeit for x in out for z in x if z.forfeit]; print("   forfeits: %d%s" % (len(lost), "; points only from pairs without one" if lost else "")); [print("      %s: %s, %s" % (p[q].name, k, e[:300])) for q, k, e in lost[:3]]
    [x.close() for x in p]
