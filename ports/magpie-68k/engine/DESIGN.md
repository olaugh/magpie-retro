# MAGPIE's engine for a 68000 with 1 MB

For the Atari ST and the Amiga (st/, amiga/). Both lexica whole, NWL23 and CSW24; static play, simulation, endgame, one tile in the bag, rated players.
Include `src/magpie68.h`: one call of its own, `m68_open`, and the list of what a port supplies. Everything after that is common/'s calls.

Nothing here has run on a real machine. Times are clocks counted by Moira, an instruction-exact 68000, on a bare machine of our own (`tools/r68.cpp`): no ROM, no operating system, no interrupts.

## In short

| | ST 8.02 MHz | Amiga 7.09 MHz, 2 bitplanes |
|---|---|---|
| a turn, no blank (mean / worst) | NWL23 0.30 / 0.85 s, CSW24 0.34 / 0.81 | 0.33 / 0.91, 0.37 / 0.87 |
| one blank | 1.32 / 3.26, 1.60 / 4.34 | 1.42 / 3.51, 1.72 / 4.68 |
| two blanks | 18 / 36, 16 / 41 | 19 / 39, 17 / 44 |

40 games of each lexicon, 915 and 877 turns; two blanks came up only 7 times in each. A turn: setting up the rack (0.04 s), the search, laying the play.

Memory, bytes:

| | NWL23 | CSW24 |
|---|---|---|
| words, `.d68` | 373,724 | 531,350 |
| leaves, `.lv4` | 62,948 | 62,948 |
| work space, `M68_ROOM` | 64,800 | 64,800 |
| engine, code and data | 36,000 | 36,000 |
| its variables | 33,000 | 33,000 |
| rated players, `.wk` | 131,072 | 262,144 |
| **without / with rated players** | **570,000 / 702,000** | **728,000 / 990,000** |

So with 1 MB: both lexica, rated players in NWL23 only. In CSW24 they need 2 MB. The screen, the program around the engine and the system come out of the rest (320 KB for CSW24).

## The words

| | NWL23 | CSW24 | clocks to read an arc and test its letter | to find its child |
|---|---|---|---|---|
| the acdawg (19 bit records) | 355,921 | 499,559 | 92 | 582 |
| the acdawg, smallest | 340,904 | 484,082 | not timed | not timed |
| its idea in 2 or 4 byte arcs, 128 popular lists | 327,694 | 480,438 | not timed | not timed |
| **3 bytes in two planes** | **373,724** | **531,350** | **44** | **117** |
| 4 bytes, a pointer in each | 496,140 | 707,092 | 52 | 61 |
| the consoles' two-way graph | 3.4 MB | 4.4 MB | | |

Timed on whole CSW24 tables, every arc once (`test/formats.s`); the sums of the children were checked against the files for the acdawg only. The acdawg sizes are of files built here with the code of MAGPIE's pull request, unchanged. The 2-or-4-byte row is counted, not built (`tools/sizes.cpp`).

- The acdawg saves 32 KB of CSW24 and following an arc costs five times as much: bit fields across bytes, little endian, and a count of bits for every escape. CSW24 fits without it.
- The 2-or-4-byte form is the smallest of all here and reads at whole words, so it is the one to try if memory gets short. Its search was not written.
- 4 byte arcs: 176 KB more in CSW24, more than 1 MB has to give, to save 56 clocks a child and lose 8 an arc.

**Format.** A DAWG read left to right. Big endian: long n; n letter bytes, and one more if n is odd; n words, the children. Letter byte: 0x80 the child is in the next region, 0x40 last arc of its list, 0x20 a word ends here, 1-26 the letter. A region is 65536 arcs; a child is a place in this region or the next, after the last comes the first; 0 is no child. The first list is at arc 1. Lists share tails, and a placement search puts every child within reach (`tools/mkdawg68.cpp`, which reads every word back).
It is magpie-dos/pc5150's format with the bytes of a word the other way round and the regions joined, so the files are not interchangeable.
The two planes may be in two blocks of memory (`children` in `Tables68`): for an Amiga with 512 KB chip and 512 KB slow, 177,120 + 354,230 for CSW24.

## The search

Searches a turn makes, in arcs read (NWL23, counted on the host):

| | no blank | a blank |
|---|---|---|
| anchor by anchor, no bounds | 33,959 | 358,442 |
| the consoles' two-way graph, best anchor first | 21,642 | 191,762 |
| **by starting square, best bound first** | **8,137** | **68,846** |

After pc5150's search86.h. Words are looked for by the square they start on, the most promising start first, until no start's bound beats the best play. What a rack can spell on open squares is worked out once a turn, up to 5,400 prefixes (`M68_ROOM`), and shared by all starts. Each square a word could end on has a bound of its own. A set of tiles used is one number, so nothing is undone on the way back.

In clocks, without wait states at 7.67 MHz, six games: this search 0.31 s a turn without a blank and 1.25 with one; the consoles' engine with the Genesis assembly 0.63 and 4.21. **The big graph is therefore of no use on a 4 MB ST**: it is slower, and NWL23's 3.4 MB would leave little room beside it, CSW24's 4.4 none. Anchor by anchor was counted, not timed.

Assembly: `search68.s` (following a list, levels of prefixes, bounds of ends, letters for a square), `setup68.s` (lines and racks), `leaves4.s`, `leaves68.s` (the Genesis' own, with the table behind a pointer). In C only it is about twice as slow (0.58 and 2.56 s).

## Leaves

The whole table is 402,750 bytes. `.lv4` keeps the leaves of 1 to 4 tiles exactly and works out those of 5 and 6 from weighted sums over their parts; the weights are fitted for each lexicon.

| CSW24 unless said | bytes | points a turn lost |
|---|---|---|
| **.lv4** | 62,948 | **0.023** (NWL23 0.025), 33,365 and 34,529 turns |
| 1 to 3 tiles only (NWL23) | 8,118 | 0.059 |
| MAGPIE's compact leaves, 16 KB | 16,382 | 0.24, only 676 turns |
| the same, 4 KB | 4,096 | 0.36, only 676 turns |

`m68_open` takes either file and tells them apart by length. With 2 MB or more give it `.lvs`: 340 KB for the last fortieth of a point, and then the plays have the consoles' equities.

## Checked

- **Against the frozen engine, same leaves** (`test/pos.c`): the equity and score of the best plays, in order. Host: NWL23 50,395 searches, CSW24 48,723, **0 different**. Of those: a blank 7,062 + 6,905; two blanks 1,198 + 1,150; a blank as 1, 4 or 8 letters 24,224; bag empty 7,920; 1-8 tiles in it 7,299; rated players 12,112. A play is compared by equity and score: of equal ones either may come first.
- **The same test in assembly on the emulated 68000**: 12,643 + 12,157 searches, 0 different.
- **Each assembly routine beside its C** (`make checkasm`), in games of both lexica: 0 wrong. The small leaves in assembly match the C on 624 racks of NWL23 and 1,576 of CSW24.
- Runs in 1 MB: the timings are with memory ending at $100000, tables included.

The big test found a mistake in itself, not in the engine: it dealt a bag of 7 with nothing unseen, where `rack_set` divides by zero. That cannot come up in a game. A port that sets `inbag` by hand should know: the host's processor (ARM) divides by 0 quietly, a 68000 traps.

## Wait states, as modelled

- ST: every access waits for a multiple of 4 clocks. 5% slower.
- Amiga, high resolution, 256 lines: 2 bitplanes cost nothing, **3 a third more time, 4 make it 2.4 times as long** (CSW24 without a blank 0.37, 0.49, 0.87 s). Slow memory ($C00000) waits as chip memory does; fast memory does not.
- Not in the model: interrupts, sprites, blitter, copper, disk, and refresh. The models are ours, from the documented timing, and were not compared with a whole-machine emulator.

## Longer jobs, on the ST

| | mean | worst | |
|---|---|---|---|
| a simulation, one iteration of 2 plies | NWL23 1.3 s, CSW24 1.0 | 5.1 | average of 24 each, 20 positions |
| the endgame, budget 16 | 3.6, 2.9 | 6.7 | 10 positions |
| one tile in the bag, 5 plays | 19, 17 | 36 | 8 and 6 positions |

A simulation of 8 plays wants some 100 iters to say anything: two minutes. Show it running (SIMMING., iters) and let a key stop it.

**Two blanks** take up to 40 s. `blanks = n` tries only the n letters the leaves like best, and costs points:

| ST | one blank: s, points lost | two: s, points lost |
|---|---|---|
| all | 1.3-1.6, 0 | 16-18, 0 |
| 12 | 1.1-1.3, 0.6-0.7 | 3-8, 0.8-1.5 |
| 8 | 0.9-1.1, 1.4 | 2-3.4, 2.2-3.6 |

So: never for one blank unless the clock is short; for two, 12 in a timed game and all otherwise, with a key to stop it (`simcut`).

## 512 KB

CSW24 does not fit in any form above. NWL23 needs 570 KB as it is. With the smallest graph (328-341), leaves of 1 to 3 tiles (8), a third of the work space (22) and the engine (69) it is about 430-440 KB before a screen (32), the game's own program and the system: on the edge, without rated players or room to review a game, and slower by an amount not measured. Not worth a version: ask for 1 MB.

## 2 to 4 MB, fast memory

Whole leaves (+340 KB), rated players in CSW24 (+262 KB), both lexica at once (+437 KB). All of it comes to about 2.2 MB with the system aside. Nothing gets faster by being bigger. On the Amiga put the tables and `room` in fast memory: by the model 4 bitplanes then cost the search nothing.

## Disks

CSW24's two files are 594,298 bytes, NWL23's 436,672 and 567,744 with rated players. Together they exceed a 720 KB and an 880 KB disk. deflate brings them to 506 KB (CSW24), 360 and 480 KB (NWL23), so packed they still need two disks on the ST; on the Amiga 866 KB of an 880 KB disk leaves no room for a program. One disk for each lexicon, unpacked, is simplest.

## What is changed of common/

Only read, never written: `tools/patch.py` makes the changed copy when building and stops if a place is not where it was.

1. engine.c: reading the word graph and `word_ok`, now `words68.h`
2. engine.c: cross sets, `cross68.h`
3. engine.c: the letters a limited blank tries come from leaves of 3 tiles and not 4 with the small table (`LIKEN`)
4. engine.c: the search itself, `search68.h`
5. engine.c: the small leaves in C, in test builds only

game.c, nerf.c, sim.c and the headers are used as they are. The live common/ and the frozen copy are the same in the four files used, as of this build.

## Building

    make DICT=CSW24 WORDS=dir        tables and libmagpie68.a, in build/CSW24. dir holds CSW24.txt, one word a line
    make check GAMES=300             the host against common/'s engine
    make check68 GAMES=25            the same in assembly, emulated
    make checkasm                    each routine beside its C
    make bench jobs R68=-st          clocks. R68="-am 2" HZ=7093790 for an Amiga with 2 bitplanes
    make loss GAMES=1500             what the small leaves cost

COMMON=dir uses another common/ (default ../../common, with its own build/ made). Needs m68k-elf-gcc, and tools-dl/m68k-moira for the emulated ones.

## READ THIS TOO: keyboard and mouse
The user wants keyboard and mouse on every desktop computer and no pad buttons (A, B, C, START) anywhere. The rules, keys, mouse actions and faults to repair are in `/Users/john/sources/dec24-consoles/DESKTOP.md`; they are binding for the ports and for reviewers.
