#!/usr/bin/env python3
"""Every rule of referee.py on made-up games.  python3 test_referee.py"""
import collections, random
from referee import *
class Script:
    """plays a list of moves, then passes; knows the words of `own`"""
    def __init__(self, moves, own=None): self.m, self.own, self.back, self.seen = list(moves), own, [], []
    def move(self, board, rack, mine, theirs, unseen): self.seen.append((rack, mine, theirs, unseen)); return self.m.pop(0) if self.m else ("pass",)
    def knows(self, w): return None if self.own is None else w in self.own
    def lost(self, m): self.back.append(m[4])
def order(a, b, rest="E" * 40): return list(b) + list(rest) + list(a)[::-1]       # a: the one who begins (from the end), b: the other (from the start)
LEX = {"CAT", "CATS", "DOG", "SO", "AA", "AT", "TA", "CATSUIT"}; ALL = LEX | {"CAZ"}
def game(a, b, rule, ra="CATSZOG", rb="DOGSSUI", **k): return Game([a, b], 0, LEX, rule, 1, order(ra, rb), **k)
cat = ("play", False, 7, 7, "CAT"); caz = ("play", False, 7, 7, "CAZ"); n = 0
def ok(x, what):
    global n; n += 1; assert x, what
# good word, nobody doubts
g = game(Script([cat], ALL), Script([], ALL), "double"); ok(not g.turn(0) and g.score == [10, 0], g.score); ok(g.log[-1][2] == "8H CAT", g.log)
# double: a phony that is challenged comes off, the tiles stay, the challenger keeps his turn
a = Script([caz], ALL); g = game(a, Script([], LEX), "double"); ok(not g.turn(0) and g.score == [0, 0] and g.board[7][7] == "." and len(g.rack[0]) == 7 and a.back == ["CAZ"] and g.stat[0]["caught"] == 1 and g.zero == 1, g.log)
# a phony that the other believes in stays
g = game(Script([caz], ALL), Script([], ALL), "double"); g.turn(0); ok(g.score[0] == 28 and g.stat[0]["phonies"] == 1 and not g.stat[0]["caught"], g.score)
# double: a wrong challenge costs the next turn
b = Script([], LEX - {"CAT"}); a = Script([cat], ALL); g = game(a, b, "double", zeros=3); g.run(); ok([x[:2] for x in g.log[:3]] == [(0, "play"), (1, "miss"), (0, "pass")] and g.stat[1]["lost"] == 1 and g.stat[1]["wrong"] == 1, g.log)
# five: 5 points for each challenged word, no lost turn.  CAT, then DOG in column K does not touch; SO/CATS makes two words
s = ("play", True, 7, 10, "SO"); 
for own, bonus in ((LEX, 0), (LEX - {"SO"}, 5), (LEX - {"SO", "CATS"}, 10)):
    g = game(Script([cat], own), Script([s], ALL), "five"); g.turn(0); miss = g.turn(1); base = g.score[1] - bonus; ok(not miss and g.stat[1]["bonus"] == bonus and base == 2 + 6, (g.score, g.log))
# five: a caught phony gives no bonus even if a good word was challenged with it
g = game(Script([caz], ALL), Script([], LEX - {"AT"}), "five"); g.turn(0); ok(g.score == [0, 0], g.score)
# only the challenged words are judged: a phony cross word that the other believes in stands, though he doubts the good one
g = Game([Script([cat], ALL), Script([("play", True, 7, 10, "SO")], ALL)], 0, LEX - {"CATS"}, "double", 1, order("CATSZOG", "DOGSSUI")); g.p[0].own = ALL - {"SO"}; g.turn(0); ok(g.turn(1) and g.board[8][10] == "O" and g.stat[1]["phonies"] == 1 and g.stat[0]["wrong"] == 1, g.log)
# void: refused, he finds another; nothing but refused plays is a pass; a player who cannot check words may play
a = Script([caz, cat]); g = game(a, Script([]), "void"); g.turn(0); ok(g.score[0] == 10 and g.stat[0]["refused"] == 1 and a.back == ["CAZ"], g.log)
g = game(Script([caz] * 9), Script([]), "void"); g.turn(0); ok(g.score[0] == 0 and g.stat[0]["passes"] == 1 and g.stat[0]["refused"] == 4 and g.zero == 1, g.log)
for r in ("double", "five"):
    try: game(Script([]), Script([], ALL), r); ok(False, "a player without words let in")
    except AssertionError as e: ok("VOID" in str(e), e)
# going out: twice the other's tiles; a wrong challenge of the last play does not prolong the game under double, and pays under five
for r, own, want in (("double", LEX, 10 + 2 * 4), ("double", LEX - {"CAT"}, 18), ("five", LEX - {"CAT"}, 23)):
    g = Game([Script([cat], ALL), Script([("play", False, 0, 0, "DOG")], own)], 0, LEX, r, 1, list("DOGCAT")); g.rack = [list("CAT"), list("DO") + ["U"]]; g.bag.lo = g.bag.hi; ok(g.run() == [want, 0], (r, g.score, g.log))
# a last play that is a phony comes off and the game goes on
g = Game([Script([caz], ALL), Script([], LEX)], 0, LEX, "double", 1, list("DOGCAT")); g.rack = [list("CAZ"), list("DOU")]; g.bag.lo = g.bag.hi; ok(g.run() == [-14, -4], (g.score, g.log))
# six turns without points
g = game(Script([], ALL), Script([], ALL), "five"); g.run(); ok(len([x for x in g.log if x[1] == "pass"]) == 6, g.log)
# scoring: bingo with a premium, blank, cross words on premiums
B = [["."] * 15 for _ in range(15)]; ok(lay(B, "CATSUIT", False, 7, 7, "CATSUIT")[1] == (3 + 1 + 1 + 1 + 2 + 1 + 1) * 2 + 50, lay(B, "CATSUIT", False, 7, 7, "CATSUIT")); ok(lay(B, "CAT?UIT", False, 7, 7, "CATsUIT")[1] == 68, "blank")
for bad in ((False, 0, 0, "CAT"), (False, 7, 7, "DOG"), (False, 7, 13, "CAT")):
    try: lay(B, "CATSUIT", *bad); ok(False, bad)
    except Illegal: ok(True, "")
# bag: both ends, and MAGPIE's exchange.  All tiles are kept through random draws and returns; the other side's next tiles move only where a returned tile fell
for sd in range(300):
    r = random.Random(sd); b = Bag(sd); full = collections.Counter(b.t[b.lo:b.hi]); out = [[], []]
    for q in (0, 1):
        for _ in range(7): out[q].append(b.draw(q))
    for _ in range(40):
        q = r.randrange(2)
        if r.random() < .5 and len(b) > 7: out[q].append(b.draw(q))
        elif out[q]: x = out[q].pop(r.randrange(len(out[q]))); b.add(x, q)
        ok(collections.Counter(b.t[b.lo:b.hi]) + collections.Counter(out[0]) + collections.Counter(out[1]) == full, "tiles lost")
x = Bag(5); y = Bag(5); ok([x.draw(0) for _ in range(7)] == y.t[-1:-8:-1] and [y.draw(1) for _ in range(7)] == x.t[:7], "ends")
# where a returned tile lands is even, from both ends
for q in (0, 1):
    c = collections.Counter()
    for sd in range(20000): b = Bag(sd, list("abcde")); b.draw(q); b.add("X", q); c[b.t[b.lo:b.hi].index("X")] += 1
    ok(len(c) == 5 and all(abs(v - 4000) < 250 for v in c.values()), (q, c))
# forfeits: a crash, an illegal play and a slow answer lose the game for the one who made them, and the next game is played
import sys
for body, kind in (("raise SystemExit(3)", "crash"), ("print('0 1 1 CAT 9')", "illegal"), ("import time; time.sleep(9)", "slow")):
    for q in (0, 1):
        bad = LineBot("bad", [sys.executable, "-uc", "import sys\nfor l in sys.stdin:\n    if l[0] == '?': print(1)\n    else: " + body], seconds=.5); good = LineBot("good", [sys.executable, "-uc", "import sys\nfor l in sys.stdin: print(1 if l[0] == '?' else 'pass')"])
        out, tot = match([bad, good] if q == 0 else [good, bad], {"AA"}, "double", 1, faults="forfeit"); ok(all(x.forfeit[:2] == (q, kind) and x.win() == q for x in out[0]), (kind, q, [x.forfeit for x in out[0]])); ok(tot[q][kind] == 2, tot)
        try: match([bad, good], {"AA"}, "double", 1); ok(False, "no stop")
        except (Illegal, Crash, Slow): ok(True, "")
        bad.close(); good.close()
print(n, "checks, all right")
