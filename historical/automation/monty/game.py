#!/usr/bin/env python3
"""game.py --machine mmonty|monty --opponent CMD --seed N [--level E] [--first monty|ref] --out DIR
Whole games against the unmodified Monty.  This program is the referee: it holds the bag, enters every tile, moves the
opponent's words into place, keeps its own score and board, and compares both with Monty's memory and display at every turn.
Monty's memory is only read.  The opponent is a program with the lines of engines/fast/crab_line.c.
Every new screen stops the game with a report: nothing is guessed."""
import argparse, os, random, re, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(R, "automation/monty"))
import lcd, monty
VAL = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ", [1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10]))
CNT = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ?", [9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2]))
PREM = ["T..d...T...d..T", ".D...t...t...D.", "..D...d.d...D..", "d..D...d...D..d", "....D.....D....", ".t...t...t...t.", "..d...d.d...d..",
        "T..d...D...d..T", "..d...d.d...d..", ".t...t...t...t.", "....D.....D....", "d..D...d...D..d", "..D...d.d...D..", ".D...t...t...D.", "T..d...T...d..T"]

class Odd(Exception): pass

def score(board, new):
    """new: {(r, c): letter}, 0-14; board the old one.  Returns points and the words made"""
    at = lambda r, c: new.get((r, c)) or (board[r][c] if 0 <= r < 15 and 0 <= c < 15 and board[r][c] != "." else None)
    val = lambda ch: VAL.get(ch, 0); total, words = 0, []
    def line(r, c, dr, dc):
        while at(r - dr, c - dc): r, c = r - dr, c - dc
        s, m, w = 0, 1, ""
        while at(r, c):
            v = val(at(r, c))
            if (r, c) in new:
                p = PREM[r][c]; v *= {"d": 2, "t": 3}.get(p, 1); m *= {"D": 2, "T": 3}.get(p, 1)
            s += v; w += at(r, c); r, c = r + dr, c + dc
        return s * m, w
    down = len({c for r, c in new}) == 1 and (len(new) > 1 or bool(at(list(new)[0][0] - 1, list(new)[0][1]) or at(list(new)[0][0] + 1, list(new)[0][1])))
    for i, (r, c) in enumerate(sorted(new)):
        for d in ([down, not down] if i == 0 else [not down]):
            s, w = line(r, c, *((1, 0) if d else (0, 1)))
            if len(w) > 1: total += s; words.append(w)
    return total + (50 if len(new) == 7 else 0), words

class Game:
    def __init__(self, a, seed):
        self.a, self.rng, self.log = a, random.Random(seed), []
        self.home = os.path.join(a.out, "state-%s-%d" % (a.machine, seed)); os.makedirs(self.home, exist_ok=True)
        self.m = monty.Monty(monty.mame_command(R + "/emulators/src/mame-monty/mame/monty", R + "/disk-images/monty/roms", a.machine, self.home),
                             lcd.Font(R + "/disk-images/monty/%s-font.json" % a.machine), open(os.path.join(a.out, "%s-%d.transcript" % (a.machine, seed)), "w"), monty.MAME_ENV)
        self.base = 0x7800 if a.machine == "mmonty" else 0xF800
        self.op = subprocess.Popen(a.opponent.split(), stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.bag = [t for t, n in CNT.items() for _ in range(n)]; self.rng.shuffle(self.bag)
        self.board = [["."] * 15 for _ in range(15)]; self.rack = {"M": [], "R": []}; self.sc = {"M": 0, "R": 0}; self.zero = 0; self.times = []; self.notes = []
        self.fill("M"); self.fill("R")
    def fill(self, p):
        got = []
        while len(self.rack[p]) < 7 and self.bag: got.append(self.bag.pop()); self.rack[p].append(got[-1])
        return got
    def ask(self, s): self.op.stdin.write(s + "\n"); self.op.stdin.flush(); return self.op.stdout.readline().strip()
    def screens(self):
        out = []
        for p in self.m.settle(60):
            t = "|".join(self.m.font.text(p, "#"))
            if t not in out: out.append(t)
        self.m.note("display " + " / ".join(out)); return out
    def key(self, k):
        self.m.press(monty.KEYS.get(k, k)); self.cur = self.screens(); return self.cur
    def word(self, s):
        for ch in s: self.m.press("Blank" if ch == "?" else ch)
        self.cur = self.screens()
    def expect(self, *w):
        t = " / ".join(self.cur).replace(" ", "")
        if not any(x.replace(" ", "") in t for x in w): raise Odd("expected %s, the display is %s" % (" or ".join(w), " / ".join(self.cur)))
    def think(self):
        """until Monty has stopped thinking; returns the machine's seconds"""
        t0 = self.m.frame
        while True:
            t = "|".join(self.m.font.text(self.m.picture(), "#"))
            if "<" in t and "LEVEL" not in t: break         # remarks such as YOU'RE A GENIUS go by themselves
            self.m.do("quiet 30")
            if self.m.frame - t0 > 60 * 3600: raise Odd("an hour of thinking")
        s = (self.m.frame - t0) / 60; self.cur = self.screens(); return s
    def memory(self):
        """the board as Monty holds it"""
        b = self.m.peek(self.base, 256); return [[b[16 * r + c] for c in range(1, 16)] for r in range(1, 16)]
    def start(self):
        m = self.m; m.do("run 300"); self.cur = self.screens(); self.expect("WHO SITS"); self.word("REF"); self.key("ENTER"); self.expect("LEFT OF"); self.key("ENTER"); self.expect("GOES")
        if self.a.first == "monty": self.key("OPTION")
        else: self.word("REF"); self.key("ENTER")
        self.expect("DRAW"); self.key("Y"); self.turn = "M" if self.a.first == "monty" else "R"
    def level(self): self.expect("SKILL"); self.key(self.a.level)
    def enter_tiles(self, got):
        self.expect("TILES"); self.word("".join(got)); self.key("ENTER")
    def approve(self):
        """Monty shows every word made with its points, "..." while there are more, and wants a Y for each; returns the sum"""
        total, self.shown = 0, []
        while True:
            for _ in range(60):
                if "<" in self.cur[-1]: break
                self.m.do("run 30"); self.cur = self.screens()
            s = self.cur[-1]; t = re.match(r" *TOTAL *\| *SCORE *\| *([\dO]+) *\| *<Y", s)
            if t: more = False; total = int(t.group(1).replace("O", "0"))
            else:
                m = re.match(r"([A-Z.-]+) *\|([A-Z]*) *\| *([\dO]+)( *\.\.\.)? *\| *<Y", s)
                if not m: raise Odd("a word to approve: " + s)
                self.shown.append((m.group(1) + m.group(2), int(m.group(3).replace("O", "0")))); total += self.shown[-1][1]; more = bool(m.group(4))
            self.m.press("Y"); self.m.do("run 90")
            if t and total != sum(x[1] for x in self.shown): self.shown = [x for i, x in enumerate(self.shown) if i == 0 or x != self.shown[i - 1]]   # one screen read twice
            if t and total != sum(x[1] for x in self.shown): self.notes.append("total %d for %s" % (total, self.shown)); self.say("  ! " + self.notes[-1])
            if not more and (t or len(self.shown) == 1): self.cur = ["|".join(self.m.font.text(self.m.picture(), "#"))]; self.m.note("display " + self.cur[0]); return total
            self.cur = self.screens()
    def monty_turn(self):
        t = self.think(); s = " / ".join(self.cur)
        if re.search(r"WILL *\| *PASS", s):
            self.key("ENTER"); self.zero += 1; self.say("Monty pass %37.0f s" % t); self.log.append(("M", "pass", "", 0, self.sc["M"], t)); return
        m = re.search(r"USING: *\| *([A-Z-]+) *\|", s)
        if not m: raise Odd("Monty's move: " + s)
        tiles = m.group(1).replace("-", "?"); old = self.memory(); self.key("ENTER"); view = self.cur
        for _ in range(4):
            if "<Y" in " ".join(self.cur): break
            self.key("ENTER")
        shown = self.approve(); now = self.memory()
        new = {}; blanks = 0
        for r in range(15):
            for c in range(15):
                if now[r][c] != old[r][c]:
                    if old[r][c]: raise Odd("Monty changed %s: %02x to %02x" % ((r, c), old[r][c], now[r][c]))
                    v = now[r][c]; ch = chr(64 + (v & 31)); bl = v > 31; new[r, c] = ch.lower() if bl else ch; self.codes = getattr(self, "codes", set()) | {v >> 5}
        order = sorted(new)
        if len(order) == len(tiles):
            for q, x in zip(order, tiles):
                if x == "?": new[q] = new[q].lower()
        used = sorted("?" if x.islower() else x for x in new.values())
        if used != sorted(tiles): raise Odd("tiles %s shown, %s on the board; codes %s" % (tiles, used, [hex(now[r][c]) for r, c in new]))
        self.play("M", new, t, shown); return
    def play(self, p, new, secs, shown=None):
        pts, words = score(self.board, new)
        for x in new.values(): self.rack[p].remove("?" if x.islower() else x)
        before = self.sc[p]; self.sc[p] += pts; self.zero = 0 if pts else self.zero + 1
        for (r, c), x in new.items(): self.board[r][c] = x
        (r, c) = min(new); down = len({k[1] for k in new}) == 1 and len(words[0]) > 1 and self.isdown(new)
        dr, dc = (1, 0) if down else (0, 1)
        while r - dr >= 0 and c - dc >= 0 and self.board[r - dr][c - dc] != ".": r, c = r - dr, c - dc
        pos = "%s%d" % ("ABCDEFGHIJKLMNO"[c], r + 1) if down else "%d%s" % (r + 1, "ABCDEFGHIJKLMNO"[c])
        self.log.append((p, pos, words[0], pts, self.sc[p], secs)); self.say("%s %-4s %-15s %3d %4d  %.0f s" % (("Monty" if p == "M" else "Opp  "), pos, words[0], pts, self.sc[p], secs))
        bad = [w for w in words if self.ask("?" + w.upper()) != "1"]
        if bad: self.notes.append("not in the list: " + " ".join(bad))
        if shown is not None and shown != pts: self.notes.append("%s %s: Monty shows %d %s, the rules give %d" % (pos, words[0], shown, self.shown, pts)); self.say("  ! " + self.notes[-1])
        self.lastdown = down
    def isdown(self, new):
        if len(new) > 1: return True
        (r, c), = new; h = (c > 0 and self.board[r][c - 1] != ".") or (c < 14 and self.board[r][c + 1] != "."); return not h
    def say(self, s): print(s, file=self.outf); self.outf.flush()
    def check(self):
        now = self.memory()
        for r in range(15):
            for c in range(15):
                v = now[r][c]; x = self.board[r][c]
                if (x == ".") != (v == 0) or (v and chr(64 + (v & 31)) != x.upper()): raise Odd("board differs at row %d column %d: %s and %02x" % (r + 1, c + 1, x, v))
    def opp_turn(self):
        self.expect("TURN"); ans = self.ask("".join("".join(r) for r in self.board) + " " + "".join(self.rack["R"]))
        if ans == "pass":
            self.key("OPTION"); self.expect("OPTION"); self.key("P"); self.expect("PASS"); self.m.press("Y"); self.m.do("run 30"); self.zero += 1; self.say("Opp   pass"); self.log.append(("R", "pass", "", 0, self.sc["R"], 0)); return
        d, r, c, w, pts = ans.split(); d, r, c, pts = int(d), int(r), int(c), int(pts); new = {}
        for i, ch in enumerate(w):
            q = (r - 1 + i, c - 1) if d else (r - 1, c - 1 + i)
            if self.board[q[0]][q[1]] == ".": new[q] = ch
        typed = "".join("-" if ch.islower() and ((r - 1 + i, c - 1) if d else (r - 1, c - 1 + i)) in new else ch.upper() for i, ch in enumerate(w))
        for ch in typed: self.m.press(monty.field(ch))
        self.cur = self.screens(); self.key("ENTER")
        for ch in [x for x, t in zip(w, typed) if t == "-"]:
            self.say("  blank screen: " + " / ".join(self.cur)); self.key(ch.upper())
        self.expect("ACROSS"); self.key("D" if d else "A"); hi = self.base + (0x66b if self.a.machine == "mmonty" else 0x677)
        for _ in range(60):
            k = self.m.peek(hi, 2); col, row = k[0], k[1]
            if (row, col) == (r, c): break
            self.m.press(monty.KEYS["LEFT" if col > c else "RIGHT" if col < c else "UP" if row > r else "DOWN"]); self.m.do("run 20")
        else: raise Odd("the word does not reach row %d column %d; memory says %d %d" % (r, c, row, col))
        self.cur = self.screens(); self.key("ENTER"); shown = self.approve(); self.play("R", new, 0, shown)
        if pts != self.log[-1][3]: self.notes.append('opponent counts %d, the referee %d' % (pts, self.log[-1][3]))
    def run(self):
        self.outf = open(os.path.join(self.a.out, "%s-%d.txt" % (self.a.machine, self.a.seed)), "w"); self.start(); first = True
        while True:
            if self.turn == "M":
                if first: self.enter_tiles(self.rack["M"]); self.level(); first = False
                self.monty_turn(); self.check(); got = self.fill("M"); self.cur = self.screens()
                if got: self.enter_tiles(got)
                self.turn = "R"
            else:
                if first and self.a.first == "ref": self.enter_tiles(self.rack["M"]); self.level(); first = False
                self.opp_turn(); self.fill("R"); self.turn = "M"
            if not self.rack["M"] or not self.rack["R"]: break
            if self.zero >= 2 and self.turn == "R":         # neither side can move; Monty would pass for ever, so Option E as the manual says
                self.key("OPTION"); self.expect("OPTION"); self.key("E"); self.say("both pass: Option E: " + " / ".join(self.cur)); self.key("Y"); self.say("  then " + " / ".join(self.cur)); break
            if self.zero:
                self.m.do("run 120"); self.cur = self.screens(); t = " / ".join(self.cur)
                if self.turn == "R" and "TURN" not in t or self.turn == "M" and ("OVER" in t or "UNUSED" in t): self.say("after a pass: " + t); break
        self.finish()
    def finish(self):
        """leftover tiles and Monty's own final scores"""
        final = {}; left = {p: sum(VAL.get(x, 0) for x in self.rack[p]) for p in "MR"}
        self.cur = self.screens(); asked = False
        for _ in range(80):
            t = self.cur[-1]; m = re.match(r"(MONTY|REF) *\| *([\dO]+) *\|.*<ENTER>", t)
            if m: final["M" if m.group(1) == "MONTY" else "R"] = int(m.group(2).replace("O", "0"))
            if len(final) == 2: break
            if "UNUSED" in t and "REF" in t and not asked:
                asked = True; self.word("".join(self.rack["R"])); self.key("ENTER")
            elif "<ENTER>" in t: self.key("ENTER")
            else: self.m.do("run 60"); self.cur = self.screens()
        else: raise Odd("the end: " + " / ".join(self.cur))
        for a, b in ("MR", "RM"):
            if not self.rack[a]: self.sc[a] += left[b]
            self.sc[a] -= left[a]                       # the rule in the box, and Monty's
        th = [x[5] for x in self.log if x[0] == "M"]
        self.say("unused: Monty %s, opponent %s" % ("".join(self.rack["M"]) or "-", "".join(self.rack["R"]) or "-"))
        self.say("RESULT Monty %d opponent %d; Monty's own count %d %d%s" % (self.sc["M"], self.sc["R"], final["M"], final["R"], "" if (self.sc["M"], self.sc["R"]) == (final["M"], final["R"]) else "  DIFFERENT"))
        self.say("Monty's thinking: %d moves, %.0f s in all, mean %.0f, longest %.0f" % (len(th), sum(th), sum(th) / len(th), max(th)))
        for n in self.notes: self.say("note: " + n)

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--machine", default="mmonty"); ap.add_argument("--opponent", required=True); ap.add_argument("--seed", type=int, default=1); ap.add_argument("--level"); ap.add_argument("--first", default="monty"); ap.add_argument("--out", required=True)
    a = ap.parse_args(); a.level = a.level or ("E" if a.machine == "mmonty" else "D"); os.makedirs(a.out, exist_ok=True); g = Game(a, a.seed)
    try: g.run()
    except (Odd, monty.MontyError) as e: g.say("STOPPED: %s" % e); g.say("racks %s %s bag %d" % ("".join(g.rack["M"]), "".join(g.rack["R"]), len(g.bag)))
    finally: g.m.close(); g.op.kill()

if __name__ == "__main__": main()
