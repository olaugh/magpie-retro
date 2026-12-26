#!/usr/bin/env python3
"""Referee for matches between computer players: bag, board, score, clock-free turns and the three challenge rules.
It judges by one word list, the match lexicon, and never tells a player anything that the rules do not give him.

A player is an object with
    move(board, rack, mine, theirs, unseen)  -> ("play", down, row, col, word) | ("exchange", tiles) | ("pass",)
         row, col from 0; the whole word from its first square, letters of the board included; blanks in lower case
    knows(word) -> True | False | None       None: he cannot check words, then only VOID matches
    lost(play)                               told that his play came off the board (optional)
LineBot runs a program with the lines of engines/fast/crab_line.c.

Bag as in MAGPIE: the one who begins draws from the end, the other from the start; exchanged tiles go to random places and the
bag grows at the end of the one who put them back.  So in a pair of games each player gets the stream of tiles that the other had."""
import os, random, select, subprocess, tempfile
VAL = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ", [1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10]))
CNT = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ?", [9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2]))
PREM = ["T..d...T...d..T", ".D...t...t...D.", "..D...d.d...D..", "d..D...d...D..d", "....D.....D....", ".t...t...t...t.", "..d...d.d...d..",
        "T..d...D...d..T", "..d...d.d...d..", ".t...t...t...t.", "....D.....D....", "d..D...d...D..d", "..D...d.d...D..", ".D...t...t...D.", "T..d...T...d..T"]
RULES = ("void", "double", "five")

FAULTS = ("stop", "forfeit")

class Illegal(Exception): pass
class Crash(Exception): pass      # the program ended or answered nothing
class Slow(Exception): pass       # it used up its time for one move

class Bag:
    def __init__(self, seed, order=None):
        self.rng = random.Random(seed); self.t = list(order) if order else [x for x, n in CNT.items() for _ in range(n)]
        if not order: self.rng.shuffle(self.t)
        self.lo, self.hi = 0, len(self.t)
    def __len__(self): return self.hi - self.lo
    def draw(self, second):
        if second: self.lo += 1; return self.t[self.lo - 1]
        self.hi -= 1; return self.t[self.hi]
    def add(self, x, second):
        i = self.lo - (1 if second else 0) + self.rng.randrange(len(self) + 1)
        if second: self.lo -= 1; self.t[self.lo] = self.t[i]
        else:
            if self.hi == len(self.t): self.t.append(None)
            self.t[self.hi] = self.t[i]; self.hi += 1
        self.t[i] = x

def lay(board, rack, down, row, col, word):
    """checks the geometry and the tiles; returns the new tiles {(r, c): letter}, the points and the words made, main word first"""
    n = len(word); dr, dc = (1, 0) if down else (0, 1); at = lambda r, c: board[r][c] if 0 <= r < 15 and 0 <= c < 15 else "."
    if n < 2 or not word.isalpha() or not word.isascii() or min(row, col) < 0 or row + dr * (n - 1) > 14 or col + dc * (n - 1) > 14: raise Illegal("off the board or no word: " + word)
    if at(row - dr, col - dc) != "." or at(row + dr * n, col + dc * n) != ".": raise Illegal("not the whole word: " + word)
    new, left = {}, list(rack); main = 0; mult = 1; side = 0; words = [word.upper()]; touch = False; empty = all(x == "." for r in board for x in r)
    for i, ch in enumerate(word):
        r, c = row + dr * i, col + dc * i; v = VAL.get(ch, 0)
        if board[r][c] != ".":
            if board[r][c].upper() != ch.upper(): raise Illegal("%s does not fit the board" % word)
            main += VAL.get(board[r][c], 0); touch = True; continue
        t = "?" if ch.islower() else ch
        if t not in left: raise Illegal("no %s on the rack %s" % (t, rack))
        left.remove(t); new[r, c] = ch; p = PREM[r][c]; v *= {"d": 2, "t": 3}.get(p, 1); m = {"D": 2, "T": 3}.get(p, 1); main += v; mult *= m
        a, b = 0, 0
        while at(r - dc * (a + 1), c - dr * (a + 1)) != ".": a += 1
        while at(r + dc * (b + 1), c + dr * (b + 1)) != ".": b += 1
        if a or b:
            touch = True; cross = [board[r + dc * k][c + dr * k] if k else ch for k in range(-a, b + 1)]
            words.append("".join(cross).upper()); side += (v + sum(VAL.get(x, 0) for k, x in zip(range(-a, b + 1), cross) if k)) * m
    if not new: raise Illegal("no new tile")
    if empty and (7, 7) not in new: raise Illegal("the first word must cover the centre")
    if not empty and not touch: raise Illegal("%s touches nothing" % word)
    return new, main * mult + side + (50 if len(new) == 7 else 0), words

def place(down, row, col): L = "ABCDEFGHIJKLMNO"[col]; return "%s%d" % (L, row + 1) if down else "%d%s" % (row + 1, L)

class Game:
    """players: two; first: index of the one who begins; lexicon: set of upper case words; rule: void, double or five.
    faults: "stop" raises an error when a player crashes, breaks the rules or is too slow, for work on the players; "forfeit" is for
    matches: he loses that game, forfeit = (player, kind, what), the scores stay as they were and must not go into an average"""
    def __init__(self, players, first, lexicon, rule, seed, order=None, retries=3, zeros=6, limit=400, faults="stop"):
        assert rule in RULES and faults in FAULTS; self.faults, self.forfeit = faults, None
        if rule != "void":
            for p in players: assert p.knows("AA") is not None, "%s cannot check words: VOID only" % getattr(p, "name", "a player")
        self.p, self.first, self.lex, self.rule, self.retries, self.zeros, self.limit = players, first, lexicon, rule, retries, zeros, limit
        self.bag = Bag(seed, order); self.board = [["."] * 15 for _ in range(15)]; self.rack = [[], []]; self.score = [0, 0]; self.log = []; self.zero = 0
        self.stat = [dict(phonies=0, caught=0, wrong=0, bonus=0, lost=0, refused=0, passes=0, exchanges=0, bingos=0, miscounted=0, crash=0, illegal=0, slow=0) for _ in "ab"]
        for q in (first, 1 - first): self.fill(q)
        for p in players: getattr(p, "new_game", lambda: 0)()
    def fill(self, q):
        while len(self.rack[q]) < 7 and len(self.bag): self.rack[q].append(self.bag.draw(q != self.first))
    def phonies(self, words): return [w for w in words if w not in self.lex]
    def note(self, q, kind, what, pts, rack): self.log.append((q, kind, what, pts, self.score[q], "".join(sorted(rack))))
    def asked(self, o, w): self.turning = o; return self.p[o].knows(w)       # a crash while he checks a word is his own
    def turn(self, q):
        """one turn; returns True if the opponent must miss the next one"""
        rack = "".join(self.rack[q]); st = self.stat[q]; o = 1 - q; unseen = len(self.bag) + len(self.rack[o])
        for tries in range(self.retries + 1):
            self.turning = q; m = self.p[q].move([r[:] for r in self.board], rack, self.score[q], self.score[o], unseen)
            if m[0] == "pass": st["passes"] += 1; self.zero += 1; self.note(q, "pass", "", 0, rack); return False
            if m[0] == "exchange":
                left = self.rack[q][:]
                if len(self.bag) < 7 or not m[1]: raise Illegal("exchange with %d in the bag" % len(self.bag))
                for x in m[1]:
                    if x not in left: raise Illegal("exchange of %s from %s" % (m[1], rack))
                    left.remove(x)
                self.rack[q] = left; self.fill(q)
                for x in m[1]: self.bag.add(x, q != self.first)
                st["exchanges"] += 1; self.zero += 1; self.note(q, "exchange", m[1], 0, rack); return False
            new, pts, words = lay(self.board, rack, *m[1:]); bad = self.phonies(words); where = place(*m[1:4]) + " " + m[4]
            if self.rule == "void" and bad:                             # refused before it counts, and he must find another
                st["refused"] += 1; self.note(q, "refused", where + " (" + " ".join(bad) + ")", 0, rack); getattr(self.p[q], "lost", lambda m: 0)(m); continue
            break
        else: st["passes"] += 1; self.zero += 1; self.note(q, "pass", "nothing but refused plays", 0, rack); return False
        if bad: st["phonies"] += 1
        doubt = [] if self.rule == "void" else [w for w in dict.fromkeys(words) if not self.asked(o, w)]
        self.turning = q
        if doubt:
            if any(w in bad for w in doubt):                            # only the words that were challenged are judged
                st["caught"] += 1; self.zero += 1; self.note(q, "off", where + " (challenged " + " ".join(doubt) + ")", 0, rack); getattr(self.p[q], "lost", lambda m: 0)(m); return False
            self.stat[o]["wrong"] += 1
        st["miscounted"] += getattr(self.p[q], "said", pts) != pts      # what he thinks his play is worth
        for (r, c), x in new.items(): self.board[r][c] = x; self.rack[q].remove("?" if x.islower() else x)
        self.score[q] += pts; self.zero = 0 if pts else self.zero + 1; st["bingos"] += len(new) == 7; self.note(q, "play", where, pts, rack); self.fill(q)
        if doubt and self.rule == "five": b = 5 * len(doubt); self.score[q] += b; st["bonus"] += b; self.note(q, "bonus", "good: " + " ".join(doubt), b, "")
        if doubt and self.rule == "double" and self.rack[q]: self.note(o, "miss", "good: " + " ".join(doubt), 0, self.rack[o]); return True
        return False
    def run(self):
        try: return self.play()
        except (Illegal, Crash, Slow) as e:
            if self.faults == "stop" or self.turning is None: raise
            q = self.turning; self.forfeit = (q, type(e).__name__.lower(), str(e)); self.stat[q][self.forfeit[1]] = 1; self.note(q, "forfeit", self.forfeit[1] + ": " + str(e), 0, "".join(self.rack[q])); return self.score
    def play(self):
        q = self.first
        for _ in range(self.limit):
            miss = self.turn(q)
            if not self.rack[q]:
                b = 2 * sum(VAL.get(x, 0) for x in self.rack[1 - q]); self.score[q] += b; self.note(q, "end", "2 x " + "".join(self.rack[1 - q]), b, ""); return self.score
            if miss: self.stat[1 - q]["lost"] += 1; self.zero += 1
            if self.zero >= self.zeros:
                for k in (0, 1): b = sum(VAL.get(x, 0) for x in self.rack[k]); self.score[k] -= b; self.note(k, "end", "".join(self.rack[k]), -b, "")
                return self.score
            q = q if miss else 1 - q
        self.turning = None; raise Illegal("the game does not end")
    def text(self):
        N = [getattr(p, "name", "ab"[i]) for i, p in enumerate(self.p)]
        return "\n".join("%-12s %-8s %-7s %-34s %4d %4d" % (N[q], r, k, w, s, t) for q, k, w, s, t, r in self.log)

class LineBot:
    """a program with the lines of crab_line.c; words: his own list, for a program that cannot be asked "?WORD".
    list: the file of words in cmd.  With it, a word that came off the board is taken out of his list until the next game: a program
    that always gives the same answer would offer it again and again"""
    def __init__(self, name, cmd, words=None, list=None, seconds=None):
        self.seconds, self.crashes = seconds, 0             # seconds: for one answer, by the clock
        self.said = None; self.name, self.words, self.cmd, self.list, self.known, self.out, self.tmp, self.op = name, words, cmd, list, {}, set(), None, None; self.start(cmd)
    def start(self, cmd):
        if self.op: self.op.kill(); self.op.wait(); self.op.stdin.close(); self.op.stdout.close()
        self.now = cmd; self.op = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    def lost(self, m):
        if not self.list: return
        self.out.add(m[4].upper()); self.tmp = self.tmp or tempfile.mkstemp(suffix=".words")[1]
        with open(self.list) as f, open(self.tmp, "w") as g: g.writelines(w for w in f if w.strip().upper() not in self.out)
        self.start([self.tmp if x == self.list else x for x in self.cmd])
    def new_game(self):
        if self.out: self.out = set(); self.start(self.cmd)
    def ask(self, s):
        a = ""
        try:
            self.op.stdin.write(s + "\n"); self.op.stdin.flush()
            if self.seconds and not select.select([self.op.stdout], [], [], self.seconds)[0]: self.crashes += 1; self.start(self.now); raise Slow("no answer in %g s to %s" % (self.seconds, s))
            a = self.op.stdout.readline().strip()
        except BrokenPipeError: pass
        if not a: c = self.op.wait(); self.crashes += 1; self.start(self.now); raise Crash("exit code %d at %s" % (c, s))
        return a
    def move(self, board, rack, mine, theirs, unseen):
        a = self.ask("%s %s %d %d" % ("".join("".join(r) for r in board), rack, mine, theirs)).split()
        if a[0] == "pass": return ("pass",)
        if a[0] == "exchange": return ("exchange", a[1])
        if a[0] not in "01": raise Illegal("%s answers %s" % (self.name, a))
        self.said = int(a[4])
        return ("play", a[0] == "1", int(a[1]) - 1, int(a[2]) - 1, a[3])
    def knows(self, w):
        if self.words is not None: return w in self.words
        if w in self.out: return False
        if w not in self.known: self.known[w] = self.ask("?" + w) == "1"
        return self.known[w]
    def close(self):
        self.op.kill()
        if self.tmp: os.unlink(self.tmp)

class Result(tuple):
    """(points of a, points of b), and forfeit"""
    def __new__(c, score, forfeit): x = super().__new__(c, score); x.forfeit = forfeit; return x
    def win(self): return float(self.forfeit[0] == 1) if self.forfeit else (self[0] > self[1]) + .5 * (self[0] == self[1])

def match(players, lexicon, rule, pairs, seed=1, keep=None, **kw):
    """pairs of games; returns [(score with a first, score with b first)], summed statistics"""
    out, tot = [], [dict(), dict()]
    for k in range(pairs):
        two = []
        for first in (0, 1):
            g = Game(players, first, lexicon, rule, "%s/%d" % (seed, k), **kw); g.run(); two.append(Result(g.score, g.forfeit))
            for i in (0, 1):
                for x, v in g.stat[i].items(): tot[i][x] = tot[i].get(x, 0) + v
            if keep: keep(k, first, g)
        out.append(two)
    return out, tot

def check_lists(lexicon, lists, official=()):
    """before a match.  lists: {name: words he can play}; official: every official dictionary at hand.
    Returns {name: (valid words that the judge would refuse, words that are in no official dictionary)}; the first must be empty:
    no program is judged by a list smaller than its own valid words"""
    known = set().union(lexicon, *official); return {n: (sorted((w & known) - lexicon), sorted(w - known)) for n, w in lists.items()}

def exam(player, own, official, seed=1, n=20):
    """can he check words?  n words of his own list and n near misses that no official list holds; returns (right, asked, mistakes)"""
    g = random.Random(seed); ok = g.sample(sorted(w for w in own if 2 <= len(w) <= 8), n); no = []
    while len(no) < n:
        w = list(g.choice(ok)); w[g.randrange(len(w))] = g.choice("ABCDEFGHIJKLMNOPQRSTUVWXYZ"); w = "".join(w)
        if w not in own and w not in official and w not in no: no.append(w)
    q = [(w, True) for w in ok] + [(w, False) for w in no]; g.shuffle(q); wrong = [(w, t) for w, t in q if player.knows(w) is not t]
    return len(q) - len(wrong), len(q), wrong
