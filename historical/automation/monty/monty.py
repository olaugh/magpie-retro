#!/usr/bin/env python3
"""Play the unmodified Monty / Master Monty firmware from outside, through MAME.

  monty.py --mame MAME --roms ROMDIR --machine mmonty [--script FILE]

Without a script, lines are read from standard input:
  = TEXT        type TEXT key by key ("-" is the Blank key)
  ENTER, ERASE, OPTION, BLANK, UP, DOWN, LEFT, RIGHT, RESTART   one key
  WAIT TEXT     run until TEXT is on the display (or fail)
  RUN N         run N frames (60 a second)
  SHOW          print the display;  ART prints its pixels
  LEARN         learn the letter shapes; use it at the first name prompt
  TEACH N TEXT  tell which characters line N (1-4) shows now, for digits and
                signs that LEARN cannot type; "_" is an empty place
  SNAP FILE     PNG;  SAVE/LOAD NAME  save state
A wrong line ends a script; when typing it is only reported.
Everything is also written to the transcript.
"""
import argparse, os, select, signal, subprocess, sys, tempfile, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lcd

HERE = os.path.dirname(os.path.abspath(__file__))
KEYS = {"ENTER": "Enter", "ERASE": "Erase", "OPTION": "Option", "BLANK": "Blank",
        "UP": "C", "DOWN": "M", "LEFT": "G", "RIGHT": "I", "RESTART": "Z+Option"}


class MontyError(Exception):
    pass


def field(ch):
    if ch == "-":
        return "Blank"
    if "A" <= ch.upper() <= "Z" and len(ch) == 1:
        return ch.upper()
    raise MontyError("no key for %r" % ch)


class Monty:
    HOLD, GAP = 6, 12  # frames

    def __init__(self, command, font, log=None, env=None, start_timeout=60):
        self.font, self.log, self.pics, self.halt, self.frame = font, log, [], 0, 0
        self.dir = tempfile.mkdtemp(prefix="monty-")
        c, r = os.path.join(self.dir, "cmd"), os.path.join(self.dir, "reply")
        os.mkfifo(c); os.mkfifo(r)
        self.proc = subprocess.Popen(command, stdin=subprocess.DEVNULL,
                                     env=dict(os.environ, MONTY_CMD=c, MONTY_REPLY=r, **(env or {})))
        self.rfd = os.open(r, os.O_RDONLY | os.O_NONBLOCK)
        self.buf, self.wfd = b"", None
        end = time.time() + start_timeout
        while self.wfd is None:
            try:
                self.wfd = os.open(c, os.O_WRONLY | os.O_NONBLOCK)
            except OSError:
                if self.proc.poll() is not None or time.time() > end:
                    self.close()
                    raise MontyError("the emulator did not start")
                time.sleep(0.05)

    def _line(self, timeout):
        end = time.time() + timeout
        while b"\n" not in self.buf:
            if select.select([self.rfd], [], [], 0.2)[0]:
                d = os.read(self.rfd, 65536)
                if d:
                    self.buf += d
                    continue
                time.sleep(0.02)
            if self.proc.poll() is not None or time.time() > end:
                raise MontyError("the emulator stopped answering")
        l, self.buf = self.buf.split(b"\n", 1)
        return l.decode()

    def do(self, command, timeout=600):
        """Run one command; returns the pictures shown meanwhile."""
        os.write(self.wfd, (command + "\n").encode())
        seen = []
        while True:
            w = self._line(timeout).split()
            if w[0] == "lcd":
                seen.append((int(w[1]), lcd.rows(w[3])))
            elif w[0] == "mem":
                self.mem = bytes.fromhex(w[1])
            elif w[0] == "ok":
                self.frame, self.halt = int(w[1]), int(w[2])
                self.pics = (self.pics + seen)[-64:]
                return seen
            else:
                raise MontyError(" ".join(w))

    def peek(self, address, length):
        """The machine's memory, for the referee only. Nothing is written."""
        self.do("peek %x %d" % (address, length))
        return self.mem

    def note(self, s):
        if self.log:
            self.log.write("[%8.2f s] %s\n" % (self.frame / 60, s)); self.log.flush()

    def press(self, name):
        self.note("key " + name)
        return self.do("press %s %d %d" % (name, self.HOLD, self.GAP))

    def type(self, s):
        for ch in s:
            self.press(field(ch))

    def picture(self):
        for _ in range(60):
            if self.pics:
                break
            self.do("run 1")
        return self.pics[-1][1]

    def settle(self, quiet=90, limit=1800):
        """Run until no NEW picture came for `quiet` frames. A flashing display
        never stands still, so the result is the list of distinct pictures of
        the last quiet period: one if steady, two or more if something flashes."""
        known, since, ran = {tuple(self.picture())}, 0, 0
        while since < quiet:
            if ran >= limit:
                raise MontyError("the display keeps changing")
            new = {tuple(p) for _, p in self.do("run 10")} - known
            ran += 10
            since = 0 if new else since + 10
            known |= new
        shown = [tuple(self.picture())]
        for _, p in self.do("run %d" % quiet):
            if tuple(p) not in shown:
                shown.append(tuple(p))
        return shown

    def text(self):
        return self.font.text(self.picture())

    def show(self):
        t = self.text()
        self.note("display |" + "|".join(t) + "|")
        return "\n".join(t)

    def wait(self, words, frames=60 * 600, step=6):
        want = "".join(words.upper().split())
        for _ in range(0, frames, step):
            for _, p in self.do("run %d" % step) or [(0, self.picture())]:
                if want in "".join("".join(self.font.text(p)).split()):
                    self.show()
                    return
        raise MontyError("never saw %r; the display is\n%s" % (words, self.show()))

    def learn(self, chars="ABCDEFGHIJKLMNOPQRSTUVWXYZ"):
        """At an empty name prompt: type each letter, see which tile it makes,
        erase it. Works with a flashing cursor. Returns characters not learned."""
        failed = []
        for ch in chars:
            before = self.settle(30)
            self.press(field(ch))
            after = self.settle(30)
            got = set()
            nb = [self.font.cells(p) for p in before]
            for p in after:
                for y, line in enumerate(self.font.cells(p)):
                    for x, c in enumerate(line):
                        if c.strip("0") and all(b[y][x] != c for b in nb):
                            got.add((y, x, c))
            # the cursor moves on by one tile; the letter is the leftmost change
            shapes = {c for y, x, c in got if (y, x) == min((g[0], g[1]) for g in got)}
            if len(shapes) == 1 and self.font.glyphs.get(min(shapes), ch) == ch:
                self.font.glyphs[shapes.pop()] = ch
            else:
                failed.append(ch)
            self.press("Erase")
        return failed

    def teach(self, line, text):
        """The operator reads line `line` (1 is the top) from ART or SNAP."""
        cells = self.font.cells(self.picture())[line - 1]
        if len(text) > len(cells):
            raise MontyError("a line has %d characters" % len(cells))
        new = {}
        for c, ch in zip(cells, text):
            empty = not c.strip("0")
            if empty != (ch == "_"):
                raise MontyError("empty places do not fit %r" % text)
            if not empty and new.setdefault(c, self.font.glyphs.get(c, ch)) != ch:
                raise MontyError("%r contradicts a shape already known" % ch)
        self.font.glyphs.update(new)

    def close(self):
        if self.wfd is not None:
            try:
                os.write(self.wfd, b"quit\n")
            except OSError:
                pass
            os.close(self.wfd)
            self.wfd = None
        try:
            self.proc.wait(10)
        except subprocess.TimeoutExpired:
            # our own child; MAME ignores a mere SIGTERM when it hangs (seen)
            self.proc.kill()
            self.proc.wait()
        os.close(self.rfd)
        for n in ("cmd", "reply"):
            os.unlink(os.path.join(self.dir, n))
        os.rmdir(self.dir)


# "-video none" alone still opens and raises a window on a Mac; SDL's dummy driver
# does not. It must be in the environment from the start: SDL3 copies the
# environment on its first call, and MAME sets -videodriver only after that.
MAME_ENV = {"SDL_VIDEO_DRIVER": "dummy", "SDL_VIDEODRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}


def mame_command(mame, roms, machine, home):
    return [mame, machine, "-noreadconfig", "-rompath", roms, "-video", "none",
            "-videodriver", "dummy", "-window", "-sound", "none", "-nothrottle",
            "-skip_gameinfo", "-snapview", "native", "-frameskip", "0", "-keyboardprovider", "none", "-mouseprovider", "none",
            "-joystickprovider", "none", "-cfg_directory", home, "-nvram_directory", home,
            "-state_directory", os.path.join(home, "sta"), "-snapshot_directory", os.path.join(home, "snap"),
            "-autoboot_delay", "0", "-autoboot_script", os.path.join(HERE, "monty_link.lua")]


def run_script(m, lines, out=sys.stdout):
    for raw in lines:
        s = raw.strip()
        if not s or s.startswith("#"):
            continue
        w, _, rest = s.partition(" ")
        w = w.upper(); rest = rest.strip()
        if w == "=":
            m.type(rest.replace(" ", ""))
        elif w in KEYS:
            m.press(KEYS[w])
        elif w == "WAIT":
            m.wait(rest)
        elif w == "RUN":
            m.do("run %d" % int(rest))
        elif w == "SHOW":
            print(m.show(), file=out)
        elif w == "ART":
            print(lcd.ascii_art(m.picture()), file=out)
        elif w == "LEARN":
            print("not learned: %s" % (" ".join(m.learn()) or "none"), file=out)
            if m.font.path:
                m.font.save()
        elif w == "TEACH":
            n, _, t = rest.partition(" ")
            if n not in ("1", "2", "3", "4") or not t:
                raise MontyError("TEACH needs a line number, 1-4, and the text")
            m.teach(int(n), t.strip().upper())
            if m.font.path:
                m.font.save()
        elif w in ("SNAP", "SAVE", "LOAD"):
            m.do("%s %s" % (w.lower(), rest))
        else:
            raise MontyError("unknown line: " + s)
        out.flush()


def run_typed(m, lines, out=sys.stdout):
    """Typed lines: a wrong one is reported and the game goes on. It must not end
    the session, because the machine's RAM is lost with it."""
    for s in lines:
        try:
            run_script(m, [s], out)
        except (MontyError, ValueError, OSError) as e:
            if m.proc.poll() is not None:
                raise
            print("error: %s" % e, file=out, flush=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--mame", required=True); ap.add_argument("--roms", required=True)
    ap.add_argument("--machine", choices=["monty", "mmonty", "mtytest"], default="mmonty")
    ap.add_argument("--home", required=True, help="directory for save states, snapshots and settings")
    ap.add_argument("--font", required=True, help="JSON file of learned letter shapes")
    ap.add_argument("--transcript"); ap.add_argument("--script")
    a = ap.parse_args()
    os.makedirs(a.home, exist_ok=True)
    for s in (signal.SIGTERM, signal.SIGHUP):  # end the emulator too, never leave it behind
        signal.signal(s, lambda n, _: sys.exit(128 + n))
    log = open(a.transcript, "a") if a.transcript else None
    m = Monty(mame_command(a.mame, a.roms, a.machine, a.home), lcd.Font(a.font), log,
              MAME_ENV)
    try:
        if a.script:
            with open(a.script) as f:
                run_script(m, f)
        else:
            run_typed(m, sys.stdin)
    finally:
        m.close()


if __name__ == "__main__":
    try:
        main()
    except MontyError as e:
        sys.exit("error: %s" % e)
