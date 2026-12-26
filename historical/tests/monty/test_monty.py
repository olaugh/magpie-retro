#!/usr/bin/env python3
"""Tests that need neither ROMs nor MAME. The machine here is mock_mame.lua
under LuaJIT, a toy display: it proves the link, not Monty."""
import hashlib, io, os, re, shutil, subprocess, sys, tempfile, unittest, zlib
T = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(T))
sys.path[:0] = [os.path.join(R, "automation/monty"), os.path.join(R, "engines/monty")]
import check_roms, lcd, monty

LUA = shutil.which("luajit") or shutil.which("lua")


class Roms(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.TemporaryDirectory(); self.addCleanup(self.d.cleanup)
        self.data = {n: bytes((i * k + 13 * k + (i >> 8)) & 255 for i in range(v[0]))
                     for k, (n, v) in enumerate(check_roms.ROMS.items(), 3)}
        self.fake = {n: (len(b), "%08x" % zlib.crc32(b), hashlib.sha1(b).hexdigest(), "test")
                     for n, b in self.data.items()}

    def put(self, name, b):
        p = os.path.join(self.d.name, "in", name); os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "wb") as f: f.write(b)
        return p

    def run_check(self, *a):
        old, sys.stdout = sys.stdout, io.StringIO()
        try: return check_roms.main(list(a), self.fake), sys.stdout.getvalue()
        finally: sys.stdout = old

    def test_install_by_content(self):
        for i, b in enumerate(self.data.values()): self.put("dump%d" % i, b)
        out = os.path.join(self.d.name, "roms")
        rc, _ = self.run_check("--install", out, os.path.join(self.d.name, "in"))
        self.assertEqual(rc, 0)
        for m, names in check_roms.SETS.items():
            for n in names:
                with open(os.path.join(out, m, n), "rb") as f: self.assertEqual(f.read(), self.data[n])

    def test_bad_dumps(self):
        b = self.data["monty_module1.bin"]
        self.assertIn("overdump", check_roms.identify(b * 2, self.fake)[1])
        self.assertIsNone(check_roms.identify(b[:-1] + bytes([b[-1] ^ 1]), self.fake)[0])
        self.assertIn("every byte", check_roms.identify(b"\xff" * 0x4000)[1])
        rc, text = self.run_check(self.put("x", b))
        self.assertEqual(rc, 1); self.assertIn("missing monty_main.bin", text)

    def test_empty_modules(self):
        d = os.path.join(self.d.name, "in"); out = os.path.join(self.d.name, "roms")
        self.put("a", self.data["master_monty_main.bin"]); self.put("b", self.data["monty_module2.bin"])
        self.assertEqual(self.run_check("--install", out, d)[0], 1); self.assertFalse(os.path.exists(out))
        rc, text = self.run_check("--empty-modules", "--install", out, d)
        self.assertEqual(rc, 0); self.assertIn("EMPTY SOCKET for monty_module1.bin\n", text)
        self.assertIn("monty: incomplete, missing monty_main.bin\n", text)
        def got(n):
            with open(os.path.join(out, "mmonty", n), "rb") as f: return f.read()
        self.assertEqual(got("monty_module1.bin"), b"\xff" * 0x4000)
        self.assertEqual(got("monty_module2.bin"), self.data["monty_module2.bin"])

    def test_exit_code_of_one_machine(self):
        for n in check_roms.SETS["monty"]: self.put(n, self.data[n])
        d = os.path.join(self.d.name, "in")
        self.assertEqual([self.run_check(*x, d)[0] for x in ((), ("--machine", "monty"), ("--machine", "mmonty"))], [0, 0, 1])

    def test_same_sums_as_driver(self):
        src = os.path.join(R, "emulators/src/mame-monty/mame/src/mame/handheld/monty.cpp")
        if not os.path.exists(src): self.skipTest("no MAME source")
        with open(src) as f: s = f.read()
        for n, (size, c, h, _) in check_roms.ROMS.items():
            self.assertRegex(s, r'"%s",\s+0x[0-9a-f]+, 0x%04x, CRC\(%s\) SHA1\(%s\)' % (n, size, c, h))


    def test_key_matrix_same_as_driver(self):
        src = os.path.join(R, "emulators/src/mame-monty/mame/src/mame/handheld/monty.cpp")
        if not os.path.exists(src): self.skipTest("no MAME source")
        with open(src) as f: ports = f.read().split('PORT_START("IN.')[1:]
        with open(os.path.join(R, "automation/monty/monty_link.lua")) as f:
            rows = re.findall(r'"([^"]+)"', re.search(r"MATRIX = \{(.*?)\}", f.read()).group(1))
        self.assertEqual((len(ports), len(rows)), (6, 6))
        for port, row in zip(ports, rows):
            keys = [(n or c).upper() for n, c in re.findall(
                r"PORT_BIT\( 0x\d\d.*?(?:PORT_NAME\(\"(\w+)\"\)|PORT_CHAR\('(\w)'\))", port)]
            self.assertEqual(keys, row.split())


class NoWindow(unittest.TestCase):
    """SDL alone, not MAME: the environment monty.py gives selects a driver
    that makes no Mac window, and -videodriver by itself does not."""
    def test_dummy_driver(self):
        pc = shutil.which("pkg-config"); cc = shutil.which("clang")
        if sys.platform != "darwin" or not pc or not cc or subprocess.call([pc, "--exists", "sdl3"]):
            self.skipTest("needs a Mac with SDL3")
        flags = subprocess.check_output([pc, "--cflags", "--libs", "sdl3"], text=True).split()
        clean = {k: v for k, v in os.environ.items() if not k.startswith("SDL_")}
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "t")
            subprocess.check_call([cc, os.path.join(T, "sdl_dummy.c"), "-o", exe] + flags)
            self.assertEqual(subprocess.check_output([exe], env=clean, text=True), "driver default\n")
            out = subprocess.check_output([exe, "window"], env=dict(clean, **monty.MAME_ENV), text=True)
        self.assertEqual(out, "driver dummy\ndisplays 1, Mac window no\n")

    def test_command(self):
        c = monty.mame_command("mame", "r", "mmonty", "h")
        self.assertEqual(c[c.index("-videodriver") + 1], "dummy"); self.assertIn("-window", c)


class Lcd(unittest.TestCase):
    def test_pixel_order(self):
        pic = lcd.rows("0000000001" + "8000000000" + "0" * 300)
        a = lcd.ascii_art(pic).split("\n")
        self.assertEqual((a[0][0], a[0][39], a[1][0], a[1][39]), ("#", ".", ".", "#"))
        with self.assertRaises(ValueError): lcd.rows("00")


@unittest.skipUnless(LUA, "no Lua")
class Link(unittest.TestCase):
    def setUp(self):
        d = tempfile.TemporaryDirectory(); self.addCleanup(d.cleanup)
        self.path = os.path.join(d.name, "font.json"); self.log = io.StringIO()
        self.m = monty.Monty([LUA, os.path.join(T, "mock_mame.lua"),
                              os.path.join(R, "automation/monty/monty_link.lua")],
                             lcd.Font(self.path), self.log)
        self.addCleanup(self.m.close)

    def test_learn_read_wait(self):
        m = self.m
        self.assertEqual(m.learn(), [])
        self.assertEqual(len(m.font.glyphs), 26)
        m.font.save()
        self.assertEqual(lcd.Font(self.path).glyphs, m.font.glyphs)
        m.type("QUIXOTRY")
        m.settle(30)
        self.assertIn("QUI", m.text()[0]); self.assertEqual(m.text()[1][:5], "XOTRY")
        m.press("Enter"); m.wait("DONE")
        self.assertIn("key Q", self.log.getvalue())

    def test_flash_halt_chord_errors(self):
        m = self.m
        self.assertEqual(len(m.settle(30)), 2)          # flashing cursor: two phases
        m.do("run 700"); self.assertEqual(m.halt, 1)
        self.assertEqual(len(m.settle(30)), 1)
        m.press("A"); self.assertEqual(m.halt, 0)       # a key wakes it
        n = len(m.font.unknown(m.picture()))
        m.press("Z+Option"); m.settle(30)
        self.assertLess(len(m.font.unknown(m.picture())), n + 1)
        with self.assertRaises(monty.MontyError): m.do("press Nokey 1 1")
        m.do("run 1")                                    # still usable after an error
        with self.assertRaises(monty.MontyError): monty.field("7")

    def test_script(self):
        out = io.StringIO()
        monty.run_script(self.m, ["LEARN", "= HELLO", "SHOW", "ENTER", "WAIT DONE", "ART"], out)
        self.assertIn("not learned: none", out.getvalue()); self.assertIn("#", out.getvalue())


if __name__ == "__main__":
    unittest.main()
