"""Plays Graham Toal's scrab against itself with this program as the operator: it holds the bag, types what
the program asks for and keeps the official score. The program itself has no bag, no score total and no end
of game, as its README says.

  play.py --engine 'command' [--check 'other command'] --seed N [--games N] [--record DIR]

  play.py --engine '.../automation/toal/riscos.sh -d floppy %d' ...   the same on an emulated Archimedes with a
  RISC OS; no --appdir. --shots DIR saves the screen after each move and --record also writes the times of the
  searches on the emulated clock.

With --check every input is also typed to a second build and the two outputs must be the same, line by line."""
import argparse, atexit, os, pty, random, re, shlex, shutil, signal, subprocess, sys, tempfile, tty

FREQ = dict(zip('abcdefghijklmnopqrstuvwxyz ', [9, 2, 2, 4, 12, 2, 3, 2, 9, 1, 1, 4, 2, 6, 8, 2, 1, 6, 4, 6, 4, 2, 2, 1, 2, 1, 2]))
VALUE = dict(zip('abcdefghijklmnopqrstuvwxyz', [1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10]))
ROWS = ['T..d...T...d..T', '.D...t...t...D.', '..D...d.d...D..', 'd..D...d...D..d', '....D.....D....', '.t...t...t...t.', '..d...d.d...d..', 'T..d...D...d..T']
PREMIUM = ROWS + ROWS[-2::-1]
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WORDS = {w.strip() for n in range(2, 16) for w in open(f'{ROOT}/original/toal/w.{n}')}


class Program:
    """one running copy, in its own directory"""
    def __init__(self, command, appdir):
        self.dir = tempfile.mkdtemp(prefix='toal')
        if appdir: shutil.copytree(appdir, self.dir, dirs_exist_ok=True)
        atexit.register(self.stop)      # also after an error: scrab does not look for the end of its input and would run for ever
        self.riscos = 'riscos.sh' in command
        out, slave = pty.openpty()
        tty.setraw(slave)
        self.p = subprocess.Popen([a.replace('%d', self.dir) for a in shlex.split(command)], cwd=self.dir, stdin=subprocess.PIPE, stdout=slave,
                                  stderr=None if self.riscos else slave)     # messages of riscos.sh are not the program's output
        os.close(slave)
        self.out, self.log, self.echo = out, '', 'target.sh' in command or 'arcem.sh' in command or self.riscos

    def wait(self, *ends):
        text = ''
        while not any(text.endswith(e) for e in ends):
            try: piece = os.read(self.out, 65536)
            except OSError: piece = b''
            if not piece: raise SystemExit(f'the program stopped:\n{self.log}{text}')
            text += piece.decode('latin-1')
        self.log += text
        return text.replace('---------------- cls\n', '').replace('\f', '')

    def type(self, line):
        self.p.stdin.write(line.encode() + b'\n')
        self.p.stdin.flush()
        if self.echo:
            got = b''
            while len(got) < len(line) + 1: got += os.read(self.out, len(line) + 1 - len(got))
            assert got.decode() == line + '\n', got
        self.log += line + '\n'

    def shot(self, path):
        if self.riscos:
            self.p.stdin.write(f'@shot {os.path.abspath(path)}\n'.encode())
            self.p.stdin.flush()

    def last_time(self):
        """emulated seconds from the last line typed to this prompt"""
        return float(open(f'{self.dir}/times.txt').read().split('\n')[-2].split()[0])

    def close(self):
        if self.riscos:
            try: self.p.stdin.write(b'@quit\n'); self.p.stdin.flush(); self.p.wait(20)
            except (BrokenPipeError, subprocess.TimeoutExpired): print('the emulator did not end by itself')
        self.stop()
        os.close(self.out)

    def stop(self):
        atexit.unregister(self.stop)
        if hasattr(self, 'p'): self.p.kill(); self.p.wait()
        shutil.rmtree(self.dir, ignore_errors=True)


class Pair:
    """the engine, and if asked a second build that is typed the same and must answer the same"""
    def __init__(self, commands): self.all = [Program(*c) for c in commands]
    def wait(self, *ends):
        texts = [p.wait(*ends) for p in self.all]
        if len(set(texts)) > 1: raise SystemExit('DIFFERENT OUTPUT\n' + '\n=====\n'.join(texts))
        return texts[0]
    def type(self, line):
        for p in self.all: p.type(line)
    def shot(self, path): self.all[0].shot(path)
    def close(self):
        for p in self.all: p.close()


def score(board, tiles):
    """the rules' score of tiles {(x, y): letter, upper case for a blank}, and the words formed"""
    def value(c): return VALUE.get(c, 0)
    new = {**board, **tiles}
    words, total = [], 0
    for dx, dy in (1, 0), (0, 1):
        for start in sorted({run_start(new, x, y, dx, dy) for x, y in tiles}):
            x, y = start
            word, s, times = '', 0, 1
            while (x, y) in new:
                c, p = new[x, y], PREMIUM[y][x] if (x, y) in tiles else '.'
                word += c
                s += value(c) * {'d': 2, 't': 3}.get(p, 1)
                times *= {'D': 2, 'T': 3}.get(p, 1)
                x, y = x + dx, y + dy
            if len(word) > 1: words.append((word, start, 'across' if dx else 'down')); total += s * times
    return total + (50 if len(tiles) == 7 else 0), words


def run_start(new, x, y, dx, dy):
    while (x - dx, y - dy) in new: x, y = x - dx, y - dy
    return x, y


PLAY = re.compile(r'My move: place ([a-zA-Z]+) at (\d+),(\d+) (across|down) to make ([a-z]+) \(scoring (\d+)\)')


def take(rack, placed):
    """takes the tiles of a move off the rack exactly as placebest() and remove_played_tiles() do, and says
    which letters it did not have: the program can use a tile it does not hold, and then loses its last one"""
    rack, missing = list(rack), []
    for c in placed:
        want = ' ' if c.isupper() else c
        if want in rack: rack[rack.index(want)] = None
        else: missing.append(c); rack[-1] = None
    return ''.join([c for c in rack if c][:len(rack) - len(placed)]), missing


def game(args, seed, record):
    rng = random.Random(seed)
    bag = [c for c, n in FREQ.items() for _ in range(n)]
    rng.shuffle(bag)
    commands = [(args.engine, args.appdir)] + ([(args.check, args.checkdir)] if args.check else [])
    sides = [Pair(commands), Pair(commands)]
    HOW, MAY = 'How many tiles are you playing: ', 'please?\n'
    for i, s in enumerate(sides):
        s.wait('Are you going to play first? ')
        s.type('ny'[i])
    racks, totals, board = ['', ''], [0, 0], {}
    lines, positions, passes, turn, notes, seconds = [], 0, 0, 0, [], []
    if args.shots: os.makedirs(args.shots, exist_ok=True)
    sides[1].wait(HOW)
    while True:
        me, she = sides[turn % 2], sides[1 - turn % 2]
        who = turn % 2
        text = me.wait(HOW, MAY)
        if text.endswith(MAY):
            n = int(re.search(r'May I have (\d) tile', text).group(1))
            assert n == 7 - len(racks[who]), (n, racks)
            drawn = ''.join(bag.pop() for _ in range(min(n, len(bag))))
            racks[who] += drawn
            me.type(drawn)
            text = me.wait(HOW)
        positions += 1
        if me.all[0].riscos: seconds.append((me.all[0].last_time(), racks[who].replace(' ', '?')))
        if args.shots: me.shot(f'{args.shots}/seed{seed}-move{turn + 1:02}.png')
        # the program can put this complaint in the middle of its move
        m = PLAY.search(re.sub(r'\nToo many copies of: .\n\n', '', text))
        rack = ''.join(sorted(racks[who])).replace(' ', '?')
        if m:
            placed, x, y, way, word, said = m.group(1), int(m.group(2)) - 1, int(m.group(3)) - 1, m.group(4), m.group(5), int(m.group(6))
            tiles, cx, cy = {}, x, y
            for c in placed:
                while (cx, cy) in board: cx, cy = (cx + 1, cy) if way == 'across' else (cx, cy + 1)
                tiles[cx, cy] = c
                cx, cy = (cx + 1, cy) if way == 'across' else (cx, cy + 1)
            racks[who], missing = take(racks[who], placed)
            if missing: notes.append(f'move {turn + 1}: ILLEGAL, the program lays {", ".join(missing)}, which it does not hold')
            true, words = score(board, tiles)
            for w, *_ in words:
                if w.lower() not in WORDS: notes.append(f'move {turn + 1}: {w} is not in the list')
            if true != said: notes.append(f'move {turn + 1}: the program says {said}, the rules give {true}')
            board.update(tiles)
            totals[who] += true
            passes = 0
            shown = next(w for w, at, d in words if d == way) if any(d == way for _, _, d in words) else words[0][0]
            where = f'{y + 1}{"ABCDEFGHIJKLMNO"[x]}' if way == 'across' else f'{"ABCDEFGHIJKLMNO"[x]}{y + 1}'
            lines.append(f'{turn + 1:3} {"AB"[who]}  {rack:7}  {where:4}{shown:16}{true:4}  {totals[who]:4}' + ('' if true == said else f'   (it says {said})'))
            typed = [f'{c} {"abcdefghijklmno"[tx]}{ty + 1}' for (tx, ty), c in tiles.items()]
        else:
            assert "Couldn't move" in text, text
            passes += 1
            lines.append(f'{turn + 1:3} {"AB"[who]}  {rack:7}  cannot move{"":13}0  {totals[who]:4}')
            typed = []
        if not racks[who] and not bag or passes == 4: break
        she.type(str(len(typed)))
        for t in typed:
            she.wait('c f8: ')
            she.type(t)
        turn += 1
    left = [sum(VALUE.get(c, 0) for c in r) for r in racks]
    final = [totals[i] - left[i] + (left[1 - i] if not racks[i] else 0) for i in (0, 1)]
    lines.append(f'\nLeft on the racks: A {racks[0] or "-"} ({left[0]}), B {racks[1] or "-"} ({left[1]}).  Final score: A {final[0]}, B {final[1]}.')
    for s in sides: s.close()
    if record and seconds:
        os.makedirs(record, exist_ok=True)
        with open(f'{record}/game{seed}-times.txt', 'w') as f:
            f.write('Emulated seconds from the last line typed (the tiles, or the opponent\'s last tile) to the next question, and the rack\n')
            f.writelines(f'{i + 1:3} {t:8.3f}  {r}\n' for i, (t, r) in enumerate(seconds))
    if record:
        os.makedirs(record, exist_ok=True)
        with open(f'{record}/game{seed}.txt', 'w') as f:
            f.write(f'Seed {seed}. A and B are two copies of the program; upper case is a blank. Engine: {args.name}\n\n' + '\n'.join(lines) + '\n\n')
            f.write('\n'.join('  ' + ' '.join(board.get((x, y), '.') for x in range(15)) for y in range(15)) + '\n\n' + '\n'.join(notes) + '\n')
        for i in (0, 1): open(f'{record}/game{seed}-screen-{"AB"[i]}.txt', 'w').write(sides[i].all[0].log)
    print(f'seed {seed}: {positions} positions, {final[0]}-{final[1]}' + (', both builds the same' if args.check else ''), *notes, sep='\n   ', flush=True)
    return positions, final


if __name__ == '__main__':
    a = argparse.ArgumentParser()
    a.add_argument('--engine', required=True); a.add_argument('--appdir'); a.add_argument('--shots')
    a.add_argument('--check'); a.add_argument('--checkdir')
    a.add_argument('--seed', type=int, default=1); a.add_argument('--games', type=int, default=1)
    a.add_argument('--record'); a.add_argument('--name', default='')
    args = a.parse_args()
    for sig in signal.SIGTERM, signal.SIGHUP: signal.signal(sig, lambda *_: sys.exit(1))     # so that atexit runs
    done = [game(args, args.seed + i, args.record) for i in range(args.games)]
    print(f'{len(done)} games, {sum(p for p, _ in done)} positions')
