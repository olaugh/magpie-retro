# engine2: the faster forward search for the ST and the Amiga

A replacement for engine/ with the same calls (src/magpie68.h, `m68_open`, and common/'s own). It finds the same plays with the same equities. Among plays of equal equity the order, or which of them is listed, is sometimes another:
in 109 of 44,327 (NWL23) and 153 of 43,425 (CSW24) lists of plays, in both forms alike; never in the timing positions below, where one play is asked for. What engine/DESIGN.md says
about blanks held to some letters, the time they take, think_tick and the keyboard still applies. New are `m68_load`, `m68_plan` and a work space that may be larger than 64 KB.

## Two forms of the words, chosen when the program runs

| | form 3 | form 4 |
|---|---|---|
| an arc | a byte (flags, letter) and a word (child) in two planes, as in the file | 4 bytes: flags and letter in the top byte, the child's address in the other three |
| memory, CSW24 / NWL23 | 531,350 / 373,724 | 708,460 / 498,292 (+128 asked for) |
| used | 1 MB; every 68020 and later | 68000 and 68010 with memory to spare |
| made from the file | the letter bytes are turned in place, once: 0.68 / 0.48 s on the ST | in place, no second copy: 2.9 / 2.1 s on the ST |

`m68_plan` lays everything out in the port's one or two blocks of free memory and says what goes where; what it accepts fits. It takes the first of these that is possible: form 4 with a place for the rated players' table (if the port
can get it); form 3 with it; form 3 without; form 4 without; each with 64,800 bytes of work space at least. Then the last two with 20,000, so as not to refuse a machine that can play. The whole leaves are taken where 120,000 bytes are left beside them. In one block
CSW24 is accepted from 622,496 bytes on and NWL23 from 464,872 (8,192 of them left alone).
**At 1 MB both lexica get form 3 on the disks as they are**: CSW24 is too large, and NWL23 has its rated table on the disk, whose 131,072 bytes are kept free. Without that table NWL23 gets form 4 at 1 MB.

An address with a letter on top is only safe where the processor has 24 address lines. `m68_020()` tells a 68020 or later (by an index scale that a 68000 ignores; no trap), and there form 3 is used, whose addresses are
clean. A port that knows it runs on a 68EC020 may set `only24`; nothing here has timed whether that pays.

Prefixes are 20 bytes: a set of letters (4), then node, sum, square and the tiles (16). Their number is roomsize / 20, no longer tied to 64 KB; more than 21,600 is hardly ever of use. When a level of prefixes does not
fit, it is kept as far as it goes, and the rest is walked from the level before; engine/ gave up the whole level.

## Times

Seconds a turn: mean / median / 95% / worst. The positions of 30 games (100-129: CSW24 974 positions, NWL23 1017), the same for both engines, on tools/r68, with small leaves. "All" weighs the kinds as they come in 1000 games.
Two blanks: only 76 positions in CSW24, so its 95% and worst rest on few.

**ST, 8.02 MHz, wait states**

| | no blank | one | two | all |
|---|---|---|---|---|
| CSW24 engine/ | .34/.33/.58/.81 | 1.54/1.47/3.06/5.14 | 14.90/13.38/30.81/38.93 | .583/.36/1.82/38.93 |
| CSW24 1 MB, form 3, room 139,952 | .31/.30/.51/.69 | 1.30/1.25/2.43/3.37 | 9.01/7.72/14.55/24.57 | .494/.33/1.54/24.57 |
| CSW24 2 MB, form 4, room 432,000 | .30/.29/.49/.66 | 1.22/1.18/2.25/3.17 | 4.76/5.73/6.97/10.01 | .454/.32/1.47/10.01 |
| NWL23 engine/ | .30/.29/.50/.68 | 1.39/1.29/2.76/5.54 | 8.50/6.26/19.75/34.00 | .508/.31/1.66/34.00 |
| NWL23 1 MB, form 3, room 166,504 | .27/.27/.45/.55 | 1.16/1.04/2.36/2.97 | 4.86/3.81/8.84/12.59 | .433/.29/1.39/12.59 |
| NWL23 1 MB without .wk, form 4, 172,880 | .27/.27/.43/.53 | 1.10/.99/2.18/2.79 | 4.42/3.54/7.99/11.33 | .416/.28/1.32/11.33 |
| NWL23 2 MB, form 4, room 432,000 | .27/.27/.43/.53 | 1.10/.99/2.18/2.79 | 3.29/3.54/5.83/6.81 | .409/.28/1.32/6.81 |

**Amiga 500, PAL, 7.09 MHz**, 2 bitplanes unless it says 4

| | no blank | one | two | all |
|---|---|---|---|---|
| CSW24 engine/ | .36/.35/.62/.88 | 1.66/1.59/3.29/5.54 | 16.09/14.46/33.31/41.96 | .628/.38/1.95/41.96 |
| CSW24 512+512 KB, form 3, room 108,232 | .33/.32/.55/.74 | 1.40/1.35/2.62/3.63 | 11.11/10.73/18.00/30.19 | .539/.35/1.66/30.19 |
| CSW24 1+1 MB, form 4, 432,000 | .32/.31/.52/.71 | 1.32/1.28/2.43/3.42 | 5.15/6.21/7.54/10.84 | .490/.34/1.59/10.84 |
| CSW24 engine/, 4 planes | .85/.82/1.47/2.06 | 3.90/3.73/7.75/13.05 | 37.90/34.07/78.46/98.83 | 1.477/.90/4.60/98.83 |
| CSW24 512+512 KB, 4 planes | .78/.76/1.28/1.74 | 3.30/3.19/6.15/8.55 | 26.16/25.28/42.40/71.12 | 1.268/.83/3.92/71.12 |
| CSW24 1+1 MB, 4 planes | .75/.74/1.23/1.67 | 3.11/3.00/5.73/8.06 | 12.12/14.62/17.76/25.53 | 1.151/.80/3.74/25.53 |
| NWL23 engine/ | .32/.32/.54/.73 | 1.49/1.38/2.97/5.98 | 9.17/6.76/21.34/36.67 | .548/.34/1.78/36.67 |
| NWL23 512+512 KB, form 3, 110,848 | .29/.29/.48/.59 | 1.25/1.12/2.55/3.20 | 6.26/4.63/11.28/19.95 | .472/.31/1.51/19.95 |
| NWL23 1+1 MB, form 4, 432,000 | .29/.29/.47/.57 | 1.19/1.07/2.37/3.01 | 3.56/3.83/6.34/7.39 | .441/.30/1.43/7.39 |

So over all turns 14 to 15% less at 1 MB and 19 to 22% at 2 MB; with two blanks 31 to 43% and 61 to 68%. In "4 planes" every access is slowed, also to memory that is not chip.

**These worst cases are not limits.** Other positions, games 2500-2529 (995, of which 76 with two blanks), CSW24:

| | no blank | one | two | all |
|---|---|---|---|---|
| ST engine/ | .32/.31/.53/.88 | 1.70/1.55/3.30/5.31 | 12.68/12.55/31.65/50.27 | .582/.33/1.96/50.27 |
| ST 1 MB, room 139,952 | .29/.28/.48/.72 | 1.38/1.29/2.55/3.69 | 7.20/6.56/14.95/30.85 | .485/.30/1.61/30.85 |
| ST 2 MB, room 432,000 | .28/.28/.46/.68 | 1.30/1.22/2.37/3.44 | 4.48/4.26/10.05/11.40 | .454/.29/1.51/11.40 |
| Amiga engine/, 2 planes | .34/.33/.57/.95 | 1.83/1.69/3.55/5.72 | 13.68/13.53/34.09/54.27 | .627/.35/2.10/54.27 |
| Amiga 512+512 KB, 108,232 | .31/.30/.51/.78 | 1.49/1.40/2.75/3.98 | 9.00/9.12/18.73/37.58 | .528/.32/1.74/37.58 |
| Amiga 1+1 MB, 432,000 | .31/.30/.50/.73 | 1.41/1.32/2.57/3.72 | 4.86/4.62/10.88/12.36 | .489/.32/1.64/12.36 |

**With little memory** (ST, CSW24, form 3): room 57,032: 1.41/1.31/2.95/4.86, 12.71/12.47/27.58/33.48, all .529/.33/1.61/33.48. Room 20,000, the least: 2.47/1.94/6.03/11.90, 14.61/15.76/29.63/37.28, all .692/.33/2.93/37.28: slower than
engine/, which needs 45 KB more. Turns without a blank do not change.

**A simulation iteration of 2 plies, ST, seconds** (mean / median / 95% / worst; 8 iterations in each of 97 and 102 positions; the same wins as engine/ in all of them)

| | engine/ | 1 MB | 2 MB |
|---|---|---|---|
| CSW24 | 1.68/1.04/3.09/16.49 | 1.29/.91/2.41/6.69 | 1.14/.88/2.30/3.51 |
| NWL23 | 1.76/.82/5.59/12.51 | 1.21/.76/3.31/6.95 | 1.08/.74/2.67/3.91 |

Few cases, CSW24 on the ST, engine/ -> 1 MB -> 2 MB, mean and worst: 10 endgames 3.31 (6.00) -> 3.21 (5.40) -> 3.15 (5.21) s; 6 times one tile in the bag 17.0 (24.9) -> 16.2 (25.2) -> 15.6 (23.9) s.

**How much a larger work space brings** (ST, CSW24, all turns / two blanks, mean): measured before the C was made smaller, which adds .002 s to all turns; form 3: 64,800 .518/12.29; 83,512 .506/11.34; 120,000 .495/9.74; 216,000 .478/6.19; 432,000 .473/5.11. Form 4: 64,800 .493/11.26;
120,000 .473/8.97; 216,000 .457/5.75; 432,000 .452/4.75. It is nearly all in turns with two blanks.

**Loading** from the floppy in the Amiga's own program, engine/ against engine2: CSW24 43.6 and 47.3 s (form 4), 43.3 and 44.9 s (form 3, 512+512 KB); NWL23 31.6 and 34.3 s (form 4).

## Memory

- The ST's program is 1.4 KB larger in memory than with engine/, and its file 0.8 KB smaller. Our Makefile compiles engine.c with -O1 and game.c, sim.c, nerf.c and open68.c with -Os. With -O2, as before, the file was 5.5 KB larger than with engine/ and
  **the disk of CSW24 had 8,192 bytes left, too few to save a finished game (12,800 bytes, 13,312 on the disk): two test games did not get to their analysis**, most likely waiting at CANNOT SAVE. Now 14,336 are free, so the program may grow by 1 KB. The price: .002 s a turn, 4% in endgames, 2% with one tile in the bag.
- The Amiga compiles engine.c, game.c and sim.c itself, with -O2: 6.6 KB more than engine/. Its disks have 95 KB free.
- Work space in the real programs, as the ports were at 21:05: ST 1 MB CSW24 140,000, NWL23 166,552; Amiga 512+512 KB CSW24 108,232, NWL23 110,848; ST 2 MB and Amiga 1+1 MB 432,000. engine/ had 64,800.
- Stack: 584 bytes for a search, 720 (ST) or 724 for the endgame and the simulation (engine/: 816), measured below main.

## For the ports

tools/ports.py does all of this to st/ and amiga/ as they were on 24 December, 21:05. **Those directories were being worked on while this was written, so run it on a copy first.** It stops at a text it does not find.

    cp -R st amiga /some/copy/ ; python3 -I engine2/tools/ports.py /some/copy

By hand:

1. **Makefile**: `ENG = ../engine2`, and `load68.o` beside `setup68.o` in the list of objects (Amiga: also in the rule that makes them, and -Os for open68.o). engine2/build/LEX has the files that engine/build/LEX has. bothlex.py and the ST's objcopy of `pegadj` work unchanged.
2. **A reader** `s32 rd(void *to, u32 n)`: the next n bytes of LEX.d68, returning how many. The Amiga has m_read; the ST needs m_openp, m_readp, m_closep in st.c.
3. **Loading a lexicon**: give back the old tables. Open LEX.d68, read its first 4 bytes, the long n. Then

       m68_plan(&p, n, a, b, whole_leaves_available, bytes_of_wk_or_0, keep_free, 0);   /* the largest free piece of each kind of memory; b 0 if there is one kind. p.form 0: too little memory */

   Then take what p says, each part from the block p names (0: a, 1: b): `t.mem[0]` with p.mem[0] bytes from p.wordsb; if p.mem[1] is not 0, `t.mem[1]` with that many from the other block; p.leaves bytes from p.leavesb; if p.know, hold the
   bytes of the rated table in p.knowb; `t.room` with `t.roomsize = p.room` from p.roomb; now let go of the rated table's place. Copy p.mem to t.memsize. Do not let the system choose the block. `m68_load(&t, n, rd)`, close the file, read the leaves, `m68_open(&t)`.
   Of two layouts with as much work space the one with more in a is taken, so give the faster memory as a.
4. **Rated players**: load LEX.wk, set `t.know`, call `m68_open(&t)` again, as before. If the port wants more free than the file's length before it loads it, add that to the bytes of .wk: the Amiga's want_know() asks for 8,192 more, and
   without them no rated game could be started.
5. **The work space** has to be given back and taken again with each lexicon, because its size changes. It is scratch: nothing in it has to survive.
6. **The referees**: engine2 instead of engine in test/build.sh, games.sh, ref.sh. The ST's referee compares the words in memory with the file; they are no longer the same bytes. ports.py makes it compute what they should be.

The old way, reading the file whole and calling `m68_open`, still works with form 3 and `roomsize` 0. **But the file's letter bytes are changed in memory**, so nobody else may read them there.

**nerf.o and LEX.wk must come from the same common/.** common/build/NWL23.wk and nerf_NWL23.h were made anew at 18:18 on 24 December. engine/build and engine2/build have the ones from before, from the frozen copy that the ports are built with
(`COMMON=/private/tmp/claude-501/dossnap/common`). Since 24 December 2026, 21:18, the ports use engine2, and engine2/build is made from the same frozen copy as they are,
`COMMON=/private/tmp/claude-501/m68k-next/common`. For another common/: `rm -rf build/NWL23 build/CSW24`, then `make COMMON=... DICT=NWL23` and `DICT=CSW24`. The Amiga's Makefile takes both from COMMON.

## What was checked

"Frozen" is the consoles' engine in common/.

- On the Mac, the C (before the last changes to m68_plan and the compiler options; 3,327 and 3,267 again after them, in four settings, 0 different): 50,395 searches in NWL23 and 48,723 in CSW24 against the frozen engine, 0 different: form 3 and form 4, one block and two, 700 to 21,600 prefixes (not every combination in both lexica). No, one, two blanks, empty bag, 1 to 8 tiles in the bag, a blank as 1, 4 or 8 letters, rated players.
- The assembly, on an emulated 68000: 3,327 (NWL23) and 3,267 (CSW24) of those searches in each form, 0 different. As a 68020 and a 68030, form 3: 1,278 each, no address above 24 bits. Form 4 forced on a 68020 stopped at once with a bad address, so the test does see it.
- Each search routine beside its C, both lexica in both forms, whole and partial levels: 0 wrong.
- Equities of all timing positions equal to engine/'s, in every row of the tables above. Memory ended at 1 MB or 2 MB with 126,976 bytes for screen and system that stopped the test if touched.
- test/plan.c: m68_plan for every size of one and two blocks in steps of 4 KB, with and without the whole leaves and the rated table: what it accepts fits, with the table in one piece; it refuses nothing that a plain way of laying things
  out could take. In one block it chooses what it did before. (Before, it added the two blocks together: an Amiga with 390 KB of chip and 850 of other memory free and the whole leaves at hand did not start with NWL23.)
- test/again.c: changing the lexicon back and forth, every way of loading, short files and too little memory refused.
- **The real programs**, copies made by ports.py of the ports of 21:05, one whole game each against the referee, 0 wrong. ST in Hatari (EmuTOS): 1 MB CSW24, 1 MB NWL23 rated, 2 MB CSW24, 4 MB NWL23 from a hard disk with the whole leaves. Amiga in vAmiga (AROS), free chip + other KB before the start:

  | | leaves | form, room |
  |---|---|---|
  | NWL23 390+850, MAGPIE2 in the second drive | whole | 4, 153,616 |
  | NWL23 330+860, the same, rated | small | 4, 432,000 |
  | NWL23 455+305, rated | small | 3, 110,848 |
  | CSW24 455+255 | small | 3, 57,032 |
  | CSW24 455+305 | small | 3, 108,232 |
  | CSW24 455+560 | small | 4, 192,112 |
  | CSW24, one piece of 940 KB in all | small | 4, 87,688 |
  | CSW24 1+1 MB | small | 4, 432,000 |
  | CSW24 1+1 MB, MAGPIE2, rated | whole | 4, 297,216 |

## What was not

- No real machine, no original TOS or Kickstart. No timing on a 68020 or later.
- Form 4 is taken as soon as it fits, also where form 3 would leave much more work space. Around there form 3 may be the better one with two blanks: CSW24 with form 4 and 83,512 bytes was not compared with form 3 and the 260,000 it could then have.
- No accessories in the ST's memory, and no 1 MB ST with less free than EmuTOS leaves; m68_plan's sizes there are calculated.
- The times are of small leaves; with the whole leaves in 2 MB the ST's "all" is .456 (CSW24) and .410 (NWL23).
- Smaller prefixes (14 or 16 bytes) would hold more of them at 1 MB. From the table above perhaps 2% over all turns, more with two blanks: an estimate, not tried.

## Tests

`make plan`, `check`, `check68`, `checkasm`, `again`, `bench`, with DICT=, GAMES=, COMMON=; one at a time in one directory, they share files. Outputs: build/b_NAME/out.
