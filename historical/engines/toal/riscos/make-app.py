#!/usr/bin/env python3
"""Makes the RISC OS application folder !Scrabble and the 800K ADFS floppy images, in disk-images/toal.

  host/!Scrabble      everything in one folder, for a HostFS directory or a hard disc
  scrabble1.adf       program and part of the word lists; disc name Scrabble
  scrabble2.adf       the other lists; disc name ScrabWords. !Run names it in ScrabbleWords$Path
  scrabbleq.adf       one disc: the author's -DTESTING form with the part of each list that it reads

Needs scrab,ff8 and scrabq,ff8 (build.sh) and the clone emulators/src/risc-os for adfsimg.py."""
import itertools, os, shutil, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
ORIGINAL, BUILD, OUT = f'{R}/original/toal', f'{R}/engines/toal/riscos/build', f'{R}/disk-images/toal'
STAMP = 618364800                       # one date for every file, so that the images can be made again exactly
SPACE = 819200 - 1024 - 2048            # an 800K disc without its map and root directory

RUN = """| Graham Toal's Scrabble, text form. This file was written in 2026; it is not the author's.
WimpSlot -min %dK -max %dK
Set ScrabbleWords$Path %s
Dir <Obey$Dir>
Run <Obey$Dir>.scrab
"""


def put(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f: f.write(data)
    os.utime(path, (STAMP, STAMP))


def words(n): return open(f'{ORIGINAL}/w.{n}', 'rb').read()


def app(folder, program, slot, lists, path):
    put(f'{folder}/!Run,feb', (RUN % (slot, slot, path)).encode())
    put(f'{folder}/scrab,ff8', open(f'{BUILD}/{program},ff8', 'rb').read())
    put(f'{folder}/board/init,fff', open(f'{ORIGINAL}/board.init', 'rb').read())
    for n, data in lists.items(): put(f'{folder}/w/{n},fff', data)


def image(folder, name, disc):
    subprocess.run([sys.executable, '-I', f'{R}/emulators/src/risc-os/adfsimg.py', folder, f'{OUT}/{name}', '--name', disc], check=True)


def room(sizes): return sum(-(-s // 1024) * 1024 for s in sizes)


everything = {n: words(n) for n in range(2, 16)}
parts = f'{OUT}/parts'
for d in parts, f'{OUT}/host': shutil.rmtree(d, ignore_errors=True)
app(f'{OUT}/host/!Scrabble', 'scrab', 2960, everything, '<Obey$Dir>.')

size = {n: len(d) for n, d in everything.items()}
fixed = room([os.path.getsize(f'{BUILD}/scrab,ff8'), 1024, 240, 1024, 0]) + 3 * 2048    # !Run, board.init, board.temp; 3 directories
fits = [c for k in range(1, 6) for c in itertools.combinations(size, k)
        if room([size[n] for n in c]) + 2048 <= SPACE and fixed + room([s for n, s in size.items() if n not in c]) <= SPACE]
second = min(fits, key=lambda c: (len(c), abs(room([size[n] for n in c]) + 2048 - SPACE)))
print('on the second disc: lists', *second)
app(f'{parts}/1/!Scrabble', 'scrab', 2960, {n: d for n, d in everything.items() if n not in second}, 'ADFS::ScrabWords.$.')
for n in second: put(f'{parts}/2/w/{n},fff', everything[n])
quarter = {n: b''.join(d.splitlines(True)[:len(d.splitlines()) >> 2]) for n, d in everything.items()}
app(f'{parts}/q/!Scrabble', 'scrabq', 776, quarter, '<Obey$Dir>.')
image(f'{parts}/1', 'scrabble1.adf', 'Scrabble')
image(f'{parts}/2', 'scrabble2.adf', 'ScrabWords')
image(f'{parts}/q', 'scrabbleq.adf', 'ScrabbleQ')
