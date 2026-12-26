#!/usr/bin/env python3
"""End-to-end test of automation/monty on real MAME, with OUR test program
(patches/monty/testrom) on a renamed copy of the Monty hardware. NOT Monty: it
proves keys, display, freezing and sleep, nothing about Ritam's firmware.
Needs engines/monty/build_mame.sh test. Pictures go to MONTY_PICTURES if set.

Nothing here asks the Mac's window server or permission system for anything,
unless MONTY_WINDOW_LOOK=1 is set: then ONE test makes ONE look at the window
list. Never put that look in a loop: on 25 December 2026 twenty a second crashed
tccd, froze WindowServer and logged John out."""
import io, json, os, re, shutil, signal, subprocess, sys, tempfile, time, unittest
import xml.etree.ElementTree as ET
T = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(T))
sys.path[:0] = [os.path.join(R, "automation/monty"), os.path.join(R, "engines/monty")]
import check_roms, lcd, monty

BUILD = os.path.join(R, "emulators/build/monty-test")
TEST = os.path.join(R, "emulators/src/mame-monty/mame-test/mtytest")
REAL = os.path.join(R, "emulators/src/mame-monty/mame/monty")
ENV = dict(os.environ, **monty.MAME_ENV)


@unittest.skipUnless(os.path.exists(TEST), "no test build")
class TestMachine(unittest.TestCase):
    @classmethod
    def setUpClass(c):
        c.tmp = tempfile.TemporaryDirectory()
        c.home = os.path.join(c.tmp.name, "home"); os.mkdir(c.home)
        with open(os.path.join(BUILD, "asm/font.json")) as f:
            c.shapes = json.load(f)["glyphs"]

    @classmethod
    def tearDownClass(c):
        c.tmp.cleanup()

    def setUp(self):
        self.log = io.StringIO()
        self.font = os.path.join(self.tmp.name, self._testMethodName + ".json")
        self.m = monty.Monty(monty.mame_command(TEST, os.path.join(BUILD, "roms"), "mtytest", self.home),
                             lcd.Font(self.font), self.log, monty.MAME_ENV)
        self.m.do("run 60")

    def tearDown(self):
        self.m.close()
        self.assertEqual(self.m.proc.returncode, 0)

    @unittest.skipUnless(os.environ.get("MONTY_WINDOW_LOOK") == "1", "one look at the window list; only on request")
    def test_no_mac_window(self):
        exe = os.path.join(self.tmp.name, "winlist")
        subprocess.check_call(["clang", os.path.join(T, "winlist.m"), "-framework", "AppKit", "-o", exe])
        w = subprocess.check_output([exe, str(self.m.proc.pid)], text=True, timeout=10)
        print(w)
        self.assertGreater(int(re.match(r"all windows (\d+)", w).group(1)), 0)  # the list is readable
        self.assertRegex(w, r"windows 0 app (no|background) focus no")

    def known(self):
        self.m.font.glyphs = dict(self.shapes)

    def picture(self, name):
        d = os.environ.get("MONTY_PICTURES")
        if d: self.m.do("snap " + os.path.join(d, name))

    def test_keys_and_text(self):
        m = self.m
        self.assertEqual(m.learn("ABCDEFGHIJKLMNOPQRSTUVWXYZ-"), [])
        self.assertEqual(m.font.glyphs, {s: c for s, c in self.shapes.items() if not c.isdigit()})
        m.type("QUIXOTRY-ZEBRA"); m.settle(40)
        t = m.text()
        self.assertEqual((t[0], t[1], t[2][:6]), ("OUR TEST", "QUIXOTRY", "-ZEBRA"))
        self.picture("typed.png")
        m.press("Erase"); m.press("Erase"); m.settle(40)
        self.assertEqual(m.text()[2][:4], "-ZEB")
        m.press("Enter"); m.wait("DONE")
        self.assertEqual(m.text()[3], "DONE    ")
        log = self.log.getvalue()
        for s in ("key Q", "key Blank", "key Erase", "|OUR TEST|QUIXOTRY|"): self.assertIn(s, log)

    def test_freeze_while_host_thinks(self):
        m = self.m; self.known()
        m.press("Option"); m.do("run 120")
        a, f = m.text()[3], m.frame
        self.assertRegex(a, r"^COUNT \d\d$")
        time.sleep(3)
        self.assertEqual(m.do("run 1"), []); self.assertEqual((m.text()[3], m.frame), (a, f + 1))
        self.picture("count.png")
        m.do("run 60"); b = m.text()[3]
        self.assertIn(int(b[6:]) - int(a[6:]), range(8, 12))   # ten steps a second
        m.wait("DONE")

    def test_changed_pictures_are_whole(self):
        m = self.m; self.known()
        m.press("Option"); seen = [p for _, p in m.do("run 300")]
        self.assertGreater(len(seen), 40)
        n = [int(m.font.text(p)[3][6:]) for p in seen]     # no unknown shape: nothing torn
        self.assertEqual(n, list(range(n[0], n[0] + len(n))))

    def test_flash_sleep_and_wake(self):
        m = self.m; self.known(); m.type("CAT")
        two = m.settle(90)
        self.assertEqual(len(two), 2); self.assertEqual(m.halt, 0)
        diff = [[(y, x) for y in range(4) for x in range(8) if m.font.cells(two[0])[y][x] != m.font.cells(two[1])[y][x]]]
        self.assertEqual(diff, [[(1, 3)]])                  # only the cursor
        m.do("run 700"); self.assertEqual(m.halt, 1)
        self.assertEqual(len(m.settle(90)), 1)
        m.press("S"); self.assertEqual(m.halt, 0)
        m.settle(40); self.assertEqual(m.text()[1][:4], "CATS")  # RAM kept over RESET

    def test_chord_and_teach(self):
        m = self.m; m.press("Z+Option"); m.settle(30)
        m.teach(2, "01234567"); m.teach(3, "89-_____")
        self.assertEqual(m.font.glyphs, {s: c for s, c in self.shapes.items() if c in "0123456789-"})
        self.assertEqual(m.text()[1:3], ["01234567", "89-     "])
        with self.assertRaises(monty.MontyError): m.teach(2, "11")
        with self.assertRaises(monty.MontyError): m.teach(4, "A")

    def test_save_and_load(self):
        m = self.m; self.known(); m.type("SAVED"); m.do("save one"); m.do("run 5")
        m.type("XX"); m.settle(40); self.assertEqual(m.text()[1][:7], "SAVEDXX")
        m.do("load one"); m.do("run 5"); m.settle(40)
        self.assertEqual(m.text()[1][:7].rstrip("?").rstrip(), "SAVED")

    def test_wrong_typed_line_keeps_the_game(self):
        m = self.m; self.known(); out = io.StringIO()
        monty.run_typed(m, ["= CAT", "FOO", "= A1", "RUN x", "TEACH", "LOAD nosuch", "= S", "RUN 40", "SHOW"], out)
        self.assertEqual(out.getvalue().count("error: "), 4); self.assertIn("\nCATA", out.getvalue())
        m.font.glyphs = dict(self.shapes); self.assertEqual(m.text()[1][:5], "CATAS")

    def test_snapshot(self):
        p = os.path.join(self.tmp.name, "s.png"); self.m.do("snap " + p)
        with open(p, "rb") as f: b = f.read(24)
        self.assertEqual(b[:8], b"\x89PNG\r\n\x1a\n")
        self.assertEqual((int.from_bytes(b[16:20], "big"), int.from_bytes(b[20:24], "big")), (49, 33))


@unittest.skipUnless(os.path.exists(REAL), "no MAME build")
class UnmodifiedDriver(unittest.TestCase):
    def test_same_roms_as_listxml(self):
        root = ET.fromstring(subprocess.check_output([REAL, "-listxml"], env=ENV))
        for name in ("monty", "mmonty"):
            m = root.find("machine[@name='%s']" % name)
            self.assertTrue(m.get("sourcefile").endswith("monty.cpp"))
            self.assertEqual({r.get("name"): (int(r.get("size")), r.get("crc"), r.get("sha1")) for r in m.iter("rom")},
                             {n: check_roms.ROMS[n][:3] for n in check_roms.SETS[name]})
        self.assertIsNone(root.find("machine[@name='mtytest']"))

    def test_sdl_driver_is_dummy(self):
        with tempfile.TemporaryDirectory() as d:
            r = subprocess.run(monty.mame_command(REAL, d, "mmonty", d) + ["-verbose"], env=ENV, text=True,
                               timeout=60, stdin=subprocess.DEVNULL, capture_output=True)
        self.assertIn("Current Videodriver: dummy\n", r.stdout + r.stderr)

    def own_program(self, d):
        """OUR program and empty modules under the driver's file names; the sums do not fit."""
        os.makedirs(os.path.join(d, "mmonty"))
        shutil.copyfile(os.path.join(BUILD, "asm/mtytest.bin"), os.path.join(d, "mmonty/master_monty_main.bin"))
        for i in "12":
            with open(os.path.join(d, "mmonty/monty_module%s.bin" % i), "wb") as f: f.write(b"\xff" * 0x4000)

    @unittest.skipUnless(os.path.exists(TEST), "no test program")
    def test_link_on_unmodified_driver(self):
        with tempfile.TemporaryDirectory() as d:
            self.own_program(d)
            m = monty.Monty(monty.mame_command(REAL, d, "mmonty", d), lcd.Font(os.path.join(BUILD, "asm/font.json")),
                            None, monty.MAME_ENV)
            try:
                m.do("run 60"); m.type("QUIZ"); m.settle(40)
                self.assertEqual(m.text(), ["OUR TEST", "QUIZ    ", " " * 8, " " * 8])
            finally: m.close()

    @unittest.skipUnless(os.path.exists(TEST), "no test program")
    def test_nothing_left_running(self):
        with tempfile.TemporaryDirectory() as d:
            self.own_program(d)
            # an error in the link script ends MAME; it used to spin and print for ever
            r = subprocess.run(monty.mame_command(REAL, d, "mmonty", d), text=True, timeout=30, capture_output=True,
                               stdin=subprocess.DEVNULL, env=dict(ENV, MONTY_CMD=d + "/none", MONTY_REPLY=d + "/none"))
            self.assertIn("monty_link: ", r.stderr); self.assertLess(len(r.stderr), 5000)
            # SIGTERM to monty.py ends MAME too: both hold the output pipe, so it closes only then
            p = subprocess.Popen([sys.executable, os.path.join(R, "automation/monty/monty.py"), "--mame", REAL, "--roms", d,
                                  "--machine", "mmonty", "--home", d + "/h", "--font", d + "/f.json"], text=True,
                                 stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            p.stdin.write("SHOW\n"); p.stdin.flush()
            for line in p.stdout:
                if line.startswith("?"): break
            p.send_signal(signal.SIGTERM)
            p.communicate(timeout=30)
            self.assertEqual(p.returncode, 128 + signal.SIGTERM)

    def test_names_missing_roms(self):
        with tempfile.TemporaryDirectory() as d:
            for name, need in check_roms.SETS.items():
                r = subprocess.run(monty.mame_command(REAL, d, name, d), env=ENV, text=True, timeout=60,
                                   stdin=subprocess.DEVNULL, capture_output=True)
                self.assertNotEqual(r.returncode, 0)
                self.assertEqual(sorted(re.findall(r"^(\S+\.bin) NOT FOUND", r.stdout + r.stderr, re.M)), sorted(need))


if __name__ == "__main__":
    unittest.main()
