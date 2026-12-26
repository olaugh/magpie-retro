#!/usr/bin/env python3
"""Verify dumps of the Ritam Monty ROMs and lay them out for MAME.

  check_roms.py DUMP_OR_DIRECTORY...            only report
  check_roms.py --install ROMDIR DUMP...        also copy verified files
  check_roms.py --machine monty|mmonty ...      exit code for this machine only
  check_roms.py --empty-modules --install ...   a missing module 1 or 2 counts as
                an empty socket: a 16 KB file full of FF is put in its place,
                because MAME does not start while a file is missing. That an
                empty socket reads FF is an assumption.

Files are recognised by content (size, CRC-32, SHA-1), never by name. The sums
are those of src/mame/handheld/monty.cpp in MAME 0.289. Dumps are only copied.
Exit code: 0 at least one machine (or the one of --machine) complete, 1 not, 2 bad usage.
"""
import argparse, hashlib, os, shutil, sys, zlib

ROMS = {  # name in the driver: (size, crc32, sha1, chip)
    "monty_main.bin": (0x4000, "720b4f55", "0106eb88d3fbbf25a745b9b6ee785ba13689d095", "27128"),
    "master_monty_main.bin": (0x8000, "bb5ef4d4", "ba2c759e429f8740df419f9abb60832eddfba8ab", "27C256"),
    "monty_module1.bin": (0x4000, "2725d8c3", "8273b9779c0915f9c7c43ea4fb460f43ce036358", "27128"),
    "monty_module2.bin": (0x4000, "db672e47", "bb14fe86df06cfa4b19625ba417d1a5bc8eae155", "27128"),
}
SETS = {
    "monty": ["monty_main.bin", "monty_module1.bin", "monty_module2.bin"],
    "mmonty": ["master_monty_main.bin", "monty_module1.bin", "monty_module2.bin"],
}
MODULES = ("monty_module1.bin", "monty_module2.bin")
LIMIT = 1 << 20  # nothing larger can be one of these chips


def identify(data, roms=ROMS):
    crc, sha = "%08x" % zlib.crc32(data), hashlib.sha1(data).hexdigest()
    for name, (size, c, s, _) in roms.items():
        if len(data) == size and crc == c and sha == s:
            return name, "verified"
    for name, (size, c, s, _) in roms.items():
        if len(data) > size and len(data) % size == 0:
            parts = {data[i:i + size] for i in range(0, len(data), size)}
            if len(parts) == 1 and hashlib.sha1(parts.pop()).hexdigest() == s:
                return None, "overdump: %s repeated; keep the first %d bytes" % (name, size)
        if crc == c or sha == s:
            return None, "only one of the two sums fits %s" % name
    if data and len(set(data)) == 1:
        return None, "every byte is %02x: empty chip or reader fault" % data[0]
    sizes = sorted({v[0] for v in roms.values()})
    if len(data) not in sizes:
        return None, "%d bytes; expected one of %s" % (len(data), sizes)
    return None, "right size, unknown content: crc %s sha1 %s" % (crc, sha)


def collect(paths):
    for p in paths:
        if os.path.isdir(p):
            for root, _, names in os.walk(p):
                for n in sorted(names):
                    yield os.path.join(root, n)
        else:
            yield p


def main(argv=None, roms=ROMS):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--install", metavar="ROMDIR")
    ap.add_argument("--machine", choices=sorted(SETS))
    ap.add_argument("--empty-modules", action="store_true")
    ap.add_argument("paths", nargs="+")
    a = ap.parse_args(argv)
    found = {}
    for p in collect(a.paths):
        try:
            if os.path.getsize(p) > LIMIT:
                print("skip      %s: larger than any of the chips" % p)
                continue
            with open(p, "rb") as f:
                name, why = identify(f.read(), roms)
        except OSError as e:
            print("error     %s: %s" % (p, e))
            continue
        print("%-9s %s: %s" % ("ok" if name else "no", p, name or why))
        if name:
            found.setdefault(name, p)
    complete = 0
    for machine, need in SETS.items():
        missing = [n for n in need if n not in found]
        empty = [n for n in missing if a.empty_modules and n in MODULES]
        missing = [n for n in missing if n not in empty]
        if missing:
            print("%s: incomplete, missing %s" % (machine, ", ".join(missing)))
            continue
        complete += a.machine in (None, machine)
        print("%s: %s" % (machine, "main ROM complete; EMPTY SOCKET for " + ", ".join(empty) if empty else "complete"))
        if a.install:
            d = os.path.join(a.install, machine)
            os.makedirs(d, exist_ok=True)
            for n in need:
                dst = os.path.join(d, n)
                if n in empty:
                    with open(dst, "wb") as f:
                        f.write(b"\xff" * roms[n][0])
                    continue
                if not (os.path.exists(dst) and os.path.samefile(found[n], dst)):
                    shutil.copyfile(found[n], dst)
            print("  installed in %s" % d)
    return 0 if complete else 1


if __name__ == "__main__":
    sys.exit(main())
