# MAGPIE on the IBM PC 5150

8088 at 4.77 MHz, 640 KB, no coprocessor. 24 December 2026.

**It can play at the consoles' strength, choosing a play in about 1.1 seconds, or 5 to 6 with a blank, with the whole of NWL23 or the whole of CSW24 in memory.**
That comes from three things, all built and run in 86Box: a word graph of 296 KB (NWL23) or 413 KB (CSW24), 31 KB of leaves instead of 400, and a new search that reads a third as many arcs as the consoles'.

**Section 10 describes the engine as it is now and was written last; where sections 1 to 9 give other times or sizes, they are the first round's.**

KB is 1024 bytes throughout. "Measured on the 5150" means 86Box 6.0's `ibmpc82` (8088, October 1982 BIOS), never a real machine.

## 1. Recommendation

| | 640 KB, NWL23 | 640 KB, CSW24 | 256 KB |
|---|---|---|---|
| words | all 196,601: 296 KB | all 280,887: 413 KB | 2 to 8 letters: NWL23 141 KB, CSW24 185 KB |
| leaves | 1 to 4 tiles, a byte each: 31 KB | the same | 1 to 3 tiles: 8 KB |
| table of beginnings | 64 KB | 32 KB | 8 to 16 KB |
| engine, bench and C library as built (30 KB of them data and stack) | 61 KB | 61 KB | |
| **left for everything else, under FreeDOS** | **123 KB (measured)** | **40 KB (measured)** | very little |
| strength against the consoles' tables | -0.4 +-0.4 points a game (leaves; the words are complete) | not played; 0.04 points a turn lost | -2.3 +-0.6 points a game (NWL23) |
| time a turn, no blank | 1.7 s | 1.8 s | not run |
| time a turn, one blank | 5.6 s | 5.1 s | roughly 2 to 3 times slower than with 64 KB of beginnings |

* **NWL23 on 640 KB is comfortable. CSW24 is tight:** the game, panel, review and endgame search are 38 KB of code on the 68000, and drawing and fonts come on top of that. If they do not fit in 40 KB, in this order: a DOS smaller than FreeDOS, 16 KB of beginnings (blank turns get slower), overlays. CSW24 cut to 9 letters (253 KB) loses 0.02 points a turn and is the last resort.
* **256 KB** needs the program held to about 65 KB, so overlays and probably no postmortem. Cutting to 7 letters to gain room is not worth it: -42.6 +-1.4 points a game. 320 KB would do for 8 letters without strain. With a short list, the person's long words have to be checked on disk.
* **Floppies (360 KB):** three hold both dictionaries: (1) program, both leaf tables, the last 71 KB of CSW24; (2) NWL23; (3) the rest of CSW24. NWL23 alone takes two. Loading took 42 s (NWL23) and 56 s (CSW24) from two drives; a hard disk was not tried.
* **Endgame search: yes.** +3.4 +-0.5 points a game with up to 24 searches, +2.7 with 10 (console engine, 600 pairs). A search there takes about half a second to a second, so 10 to 20 s a turn (estimate, not run on the 5150).
* **Simulation of a few samples: no**, neither to choose plays nor to judge them (section 6).
* **Two blanks:** try the 12 likeliest letters, not 26 (0.004 points a turn lost). Then 12 s on average, 21 s at most in six such turns (form A). Without it 60 to 90 s.
* **A limit on time is needed for the rare bad turn.** Turns with a blank: 99 in 100 under 20 s for NWL23, under 49 s for CSW24; the worst extrapolate to 45 s and 150 s. Best plays come early, so stopping is cheap: at 100,000 arcs 78 of 11,472 turns change, 0.09 points a turn. The C reference has the stop inside the search; the assembly only looks between starting squares and needs it added.
* EMS is not needed for any of this.

## 2. The words

Lists taken out of the frozen console graphs; they equal MAGPIE's own text files. `host/size.cpp`, `mkdawg.cpp`, `mkpack.cpp` give the exact sizes, and the two makers spell every word back out of the file.

| candidate | NWL23 | CSW24 | |
|---|---|---|---|
| consoles' GADDAG | 3345 KB | 4312 KB | |
| minimal DAWG, arcs | 137,691 | 191,153 | 59,101 and 79,151 lists |
| the same, lists sharing ends | 124,035 | 172,182 | any list that is a subset of another may be its end |
| **A. two planes, 3 bytes an arc** | 363 KB | no room (17 bit places) | one letter byte, 16 bit child, 1 bit in the letter byte |
| **B. two planes, packed children** | **296 KB** | **413 KB** | recommended |
| bound by entropy, unshared arcs | 310 KB | 434 KB | B is below it because lists share ends |
| A, deflated | 312 KB | | what a packed floppy could save |
| split by first letter, form A | 479 KB, largest 47 KB | | a turn needs most of the rack's letters: 8 KB/s from floppy makes that over 20 s |
| hash of words and word parts | about 605 KB | | 503,736 keys (307,135 are beginnings) at 8 bits x 1.23, still wrong 1 in 256 |
| GADDAG in EMS | 3.3 MB of EMS | 4.2 MB | 79 clocks an arc against 47, 2.5 times the arcs, and page switches |
| MAGPIE's `.acdawg` | | 473 to 488 KB | figure from its source, not measured here; bit fields must be unpacked for every arc read |

**Form B.** Every arc has a letter byte `lllll end acc far` and, in another segment, a code byte. The search mostly reads letters it then rejects, and that costs one byte each. Only an arc that is followed needs its child:

* `far` = 0: code 0 no child, 1-192 the commonest children (a table), 193-255 a list 1 to 63 arcs further on. 70% of arcs.
* `far` = 1: 18 bits, 8 in the code byte and 10 in side arrays, found by the arc's rank among far arcs: a count for every 32 arcs and a sum over the letter bytes from there.

It costs about 14% more time a turn than form A.

Shorter lists, against the consoles' choice over 11,472 (NWL23) and 11,104 (CSW24) turns, points lost a turn:

| longest word | NWL23 form B | lost | CSW24 form B | lost |
|---|---|---|---|---|
| 10 | | 0.001 | 306 KB | 0.001 |
| 9 | 190 KB | 0.015 | 253 KB | 0.021 |
| 8 | 141 KB | 0.182 | 185 KB | 0.265 |
| 7 | 89 KB | 3.5 | 118 KB | |

## 3. The leaves

Points lost: the consoles' full table judges the play each small table chooses, 11,472 turns. Games: 30,000 pairs with the same bag, seats changed, 95% limits. `host/mkleaves.cpp`, `pos.c`, `pair.c`.

| table | bytes | lost a turn | a game |
|---|---|---|---|
| full: 1 to 5 tiles exact, six fitted | 402,750 | 0 | 0 |
| 1-4 exact + 3 bit remainders for five | 126,645 | 0.019 | |
| 1-4 exact, five and six fitted | 62,928 | 0.022 | |
| **the same, half points in a byte** | **31,464** | **0.026** | **-0.37 +-0.43** |
| 1-3 exact, the rest fitted | 8,118 | 0.056 | -0.58 +-0.46 |
| the same in bytes | 4,059 | 0.059 | |
| 1-3 exact, own tables of singles, pairs and triples for 4, 5, 6 | 32,472 | 0.049 | |
| 1-2 exact, the rest fitted | 810 | 0.164 | -1.67 +-0.57 |
| single tiles | 54 | 1.39 | |

"Fitted" is a weighted sum of the values of all smaller parts, five weights a size. A leave of five or six omits one or two of the rack's tiles, so all these sums come from one pass over the 98 small ones (`leaves86.h`). The pool shift is kept, worked out for up to three tiles: without it the 8 KB table loses 2.0 points a game instead of 0.6. On the 5150 a full rack's leaves take 0.33 s.

Bytes, the fit and 12 letters for two blanks together lose 0.040 points a turn, in both dictionaries.

## 4. The search

A left-to-right DAWG search normally tries every beginning again at every anchor. But on open squares what the rack can spell is the same everywhere, so it is worked out **once a turn**: level k holds each way to lay k tiles that begins a word, with its node, tiles used and the letters that may follow. A word's first crossed or occupied square comes k open squares after its start; only the entries of level k that go on with a letter allowed there are continued. Starting squares go best bound first; every end square has a bound too, which cuts words off early; only complete words are scored.

Arcs read a turn (mean), all finding the same best value:

| search | no blank | blank |
|---|---|---|
| GADDAG, best first with bounds (consoles) | 20,897 | 175,524 |
| DAWG, anchor by anchor, cross checks, no bounds * | 35,456 | 378,623 |
| DAWG, best first by starting square, no table | 26,435 | 202,838 |
| **DAWG, best first, with the table of beginnings** | **7,963** | **64,470** |

\* over 100 games, the others over 500.

In C (`search86.h`) it gave the consoles' value in every one of 11,472 turns, whatever the room for the table: 6000 entries or 1000 only change the time. It would probably help the consoles too: 2.6 times fewer steps, though each has to be weighed against what their assembly does now.

**Clocks.** The 8088 fetches a byte in 4 clocks and everything here starves on fetching, so the loop is made short: `es lodsb / xlatb / and al,cl / jnz hit`, 7 bytes, unrolled. A 256 byte table made once a turn turns the arc byte into the rack's tiles it could be, plus an end mark; AND the tiles still there gives 0 to go on.

| | clocks |
|---|---|
| an arc skipped, by the manual: 32 in the processor, 9 bytes on the bus | 36 |
| **measured** (4000 arcs) | **47.5** |
| the same for the consoles' GADDAG arcs | 79 |

Whole turns, the same ones, setup and search together, in seconds:

| | no blank (18) | one blank or more (6) |
|---|---|---|
| all C | 3.0 | 16.9 |
| walking in assembly | 2.5 | 11.1 |
| walking, levels, bounds, scoring filter, leaves in assembly (form A) | 1.3 | 5.0 |

From 53 (NWL23) and 51 (CSW24) timed turns with form B, fitted to what the host counts (error 12% rms, 43% at worst) and applied to all turns:

| | mean | median | 90% | 99% | worst |
|---|---|---|---|---|---|
| NWL23, no blank | 1.6 s | 1.6 | 2.2 | 2.8 | 4.0 |
| NWL23, blanks | 6.8 | 6.3 | 10.6 | 19.7 | 45 |
| CSW24, no blank | 1.7 | 1.6 | 2.4 | 3.3 | 4.6 |
| CSW24, blanks (32 KB of beginnings) | 10.2 | 8.2 | 17.4 | 48.8 | 150 |

A turn without a blank is now about 0.33 s of leaves, 0.4 s of preparing lines and bounds, and 0.5 s of searching. The preparing is still C and redoes all 30 lines; keeping the unchanged ones is the next thing to gain.

## 5. How far the clocks can be trusted

86Box alone; MartyPC was not built (below). Its small loops against Intel's tables: `nop` 4.40 (4 by the bus, plus memory refresh), `mov ax,[si]` 19.6 (17 + refresh), `rep stosw` 13.8 a word (14), `mul cx` 139 (118-133 + fetch and refresh). So it charges fetches, bus and refresh, and a few percent either way should be expected. CGA wait states are not in these figures: nothing was drawn.

## 6. Simulation

A sample is two searches, about 4 s with the odd blank. Pairs of games with the console engine, simulating against the best static play:

| samples a turn | plays | points a game |
|---|---|---|
| 20 | 3 | -4.6 +-6.8 |
| 60 | 3 | -0.2 +-7.1 |
| 60 | 5 | -7.5 +-6.2 |
| 200 | 5 | -1.0 +-9.4 |

No gain shows, and few samples can do harm. 60 samples are 4 minutes, 200 are 13. In the postmortem it only makes sense left running for a long time, as an extra; the static value should judge.

## 7. Tools

    host/build.sh OUT COMMON                          host programs
    OUT/words X.gen.lex X.txt; OUT/mkpack X.txt X.pdw the word graph (mkdawg: form A, .dwg)
    python3 -I host/mkwords.py ...                    a floppy's files for bench.c
    ASM=1 PACKED=1 LEAF8=1 tools/build.sh X.exe       Open Watcom, nasm; DICT=CSW24 PREBYTES=32000
    tools/dosbox5150.sh 14 DIR X.exe                  is it right? seconds, no speed
    FILESB=W0.DAT tools/run5150.sh 900 OUT X.exe ...  how fast? boots a floppy in 86Box, hidden; comes back through OUT.TXT on it

* The memory test takes over a minute, so one run does many turns. Time is the interval timer: one tick is 4 clocks exactly.
* `tools/86box-5150.cfg`: 256 KB on the board and a 384 KB card. With `mem_size = 640` alone the BIOS finds 256 KB.
* The floppy boots FreeDOS's 8086 kernel with the program as its shell. PC DOS was not used: none of the memory figures were checked with it.
* **MartyPC:** its releases are for Windows only, and a build needs hundreds of packages from crates.io, outside the rule of downloads from GitHub only. An earlier run had fetched some; they were not used.

## 8. In the shared code

`src/engine86.c` is a copy of `common/engine.c` with these edits, all under `#ifdef`, for merging back:

* `DAWG`: `words86.h` instead of `arc`, `accepting`, `letters_at`, `word_ok`; `cross()` calls `fits()`; `search86.h`, or `fast86.h` with `ASM86`, instead of `right` ... `anchor` and `search()`.
* `LEAVES4`: `leaves86.h` instead of `leaves_c`, and `likes()` looks at leaves of up to four tiles, not five.
* `ASM86`: `strip`, `thresh` and `desc` are not static.
* `VARIANT`: for measuring only.

## 9. Not done

* `blanks` = 1 (a blank as one fixed tile) is untested in the assembly.
* Whether the weaker players come to the 5150 is open: their table (128 KB for NWL23) would not fit beside CSW24.
* EMS, a hard disk, and 256 KB machines were reasoned about, not run.

## 10. The engine as built

### Is it right?

Two steps, `host/check.sh` builds the programs. **The C reference** (`search86.h`) against the consoles' frozen engine on the Mac, **the assembly** against the C reference on the emulated 8088 (`host/x88.cpp`).

| C reference against the consoles' engine | positions | with one blank, two | endgames | different |
|---|---|---|---|---|
| the consoles' full leaves, NWL23 | 25,022 | 7,858, 1,449 | 2,193 | 0 |
| the 5150's leaves in both, NWL23 | 24,927 | 7,804, 1,443 | 2,189 | 0 |
| the 5150's leaves in both, CSW24 | 24,096 | 7,509, 1,340 | 2,020 | 0 |
| the best 8 plays, all three | 18,337 | 5,860, 1,031 | | 0 of 146,696 plays |

* **"The same" needs a rule for ties.** Each engine keeps the first of several plays of equal value, and they meet them in different orders. As shipped the value is always the same, but about 7% of the plays are another one of the same value, and 1 to 2% of the endgames come out at another value because of it. In the table both have one order among equals (`host/canon.py`), and then every play is the same byte for byte.
* Plays laid by hand (`lay86.h`): 208,544 on 27,510 positions, right and wrong ones; answer, score, value and the wrong word agree everywhere. `word_ok` is right on every word of both lists and on 3.6 million strings that are no words (`wordok.c`).
* The assembly gave the C reference's plays byte for byte: 24,750 single best plays for NWL23 and 23,991 for CSW24 (800 games each), 1,300 more a dictionary with the endgame, 9,600 or more of the best 8, and a few turns with all 26 letters for both blanks.

### How long?

Everything from the rack to the cross checks after the play. 300 games a dictionary on x88, which is 3 to 5% slower than 86Box on the same turns, so these err on the slow side. Seconds:

| | turns | mean | median | 90% | 99% | worst |
|---|---|---|---|---|---|---|
| NWL23, no blank | 5,133 | 1.09 | 1.05 | 1.55 | 2.06 | 3.00 |
| one blank | 912 | 4.81 | 4.43 | 7.55 | 10.28 | 14.71 |
| two blanks | 47 | 10.4 | 9.9 | 17.4 | 32.5 | 32.5 |
| bag empty, one search | 822 | 0.75 | 0.48 | 1.10 | 5.04 | 7.67 |
| bag empty, endgame of 24 searches | 822 | 8.5 | 7.6 | 13.5 | 43.0 | 74.8 |
| CSW24, no blank | 5,043 | 1.21 | 1.16 | 1.75 | 2.36 | 3.65 |
| one blank | 893 | 5.98 | 5.49 | 9.61 | 16.97 | 29.95 |
| two blanks | 34 | 24.5 | 20.2 | 45.5 | 99.0 | 99.0 |
| bag empty, one search | 739 | 0.86 | 0.56 | 1.29 | 7.13 | 20.23 |
| bag empty, endgame of 24 searches | 739 | 8.5 | 7.4 | 14.6 | 32.9 | 98.0 |

**A side's whole game**, endgame included, 600 sides each: NWL23 29 s on average, 99% under 75, worst 90. CSW24 31 s, 99% under 88, worst 258. So 5 minutes are enough, and 10 and 25 are never in question. This is thinking alone: drawing is not in it.

In 86Box itself: 14 whole games of NWL23 (319 turns, no blank 1.09 s on average, one 4.30, two 12.0, endgame 11.3, worst side 80 s) and 8 of CSW24 (words on two floppies), endgames included. Plays, racks and counts were those of the C reference and of x88. No two-blank turn of CSW24 came up there: that row is x88 alone.

**The limit** (`clock86.c`): the timer's interrupt ends a search with the best play so far; the loops have no test for it. With 10 seconds: NWL23, 8 of 1,228 turns are cut and 0.017 points a turn lost; CSW24, 21 of 1,199 and 0.11. The endgame looks at the clock between searches (`endticks`), so it can go over by one search: with 10 seconds the longest was 13.6 and 19.2.

### How much memory?

| bytes | NWL23 | CSW24 |
|---|---|---|
| words (letters, codes, counts, far places) | 303,956 | 423,431 |
| leaves | 31,464 | 31,464 |
| table of beginnings | 65,520 | 32,000 |
| engine code: search and leaves in assembly 4.6 KB, C 11.8, endgame 1.8, game 1.9, loading and clock 1.2 | 21,800 | 21,800 |
| Open Watcom's library | 16,600 | 16,600 |
| data: engine 21.3 KB, endgame 4.2, game 2.8, the rest library and test program | 31,200 | 31,200 |
| stack | 6,144 | 6,144 |
| **left under FreeDOS (86Box)** | **109 KB** | **25 KB** |

**CSW24 is tight:** 25 KB for everything that draws, the panel and the review. With 16,000 bytes of beginnings it is about 41 KB, and the price is on blanks only: over the same 100 games one blank takes 9.6 s on average instead of 6.3, worst 47; a side 39 s instead of 33, worst 334, so a 5 minute game then needs the limit.

### What is new in it

* **Words:** up to six regions of equal size, each region's letters followed by its codes, so both are in one segment. 160 common children, gaps of up to 95; the lists are laid out by how often the search follows each arc (counted over 300 games), so 30% of the arcs it follows are far, not 48%.
* **Beginnings:** 8 bytes an entry; the letters that may follow are kept as 16 kinds.
* **Bounds, lists of starting squares, leaves, cross checks** are in assembly too.
* The last rounds of tuning gained 6.3%, 6.2% and 1.0% (30 games of NWL23), so it stopped there. The profile is flat: scoring 7.5%, the pool shift 6%, nothing else over 5%.

### Tools

    host/check.sh OUT COMMON                  tables and checking programs
    OUT/play_NWL23 X.pdw X.lv8 PLAYS TXT ...  plays games; OUT/judge_NWL23 judges them; same_*, lay_* as above
    tools/build.sh X.exe                      play86.c for the 5150; DICT=CSW24 PREBYTES=32000
    OUT/x88 [-p PROFILE] DIR X.exe            runs it at 300 times the speed; host/times.py, host/prof.py read the results
    FILESB=WORDS.1 tools/run5150.sh ...       the same program in 86Box

`src/bench.c` and `host/mkwords.py` are the first round's and no longer build with the new word format; `play86.c` replaced them.

### Still open

* `blanks` = 1, the weaker levels (`nerf_place`) and Ctrl-C with the timer's interrupt taken are untested here.
* Two blanks try the 12 likeliest letters, as the consoles can; all 26 are right but slow.
* On 256 KB nothing was run: section 1.

## 11. The whole game

How to use it, sizes and times: `README.md`. Where it differs from section 10:

* The library is almost gone (DOS is called directly), the stack is 2 KB, the fonts are a file and only one mode's are in memory. The program takes 127 KB with its data.
* The table of beginnings gets whatever memory is left, 65,520 bytes at most, 2,000 at least. Any size gives the same plays; a small one takes longer with a blank.
* 5,248 bytes hold squares ready drawn. When memory is short they lie in the table of beginnings and are drawn again after a search.
* The timer's interrupt ends a search at its limit or at a key, and asks for the clocks to be drawn twice a second.
* A sum over the leaves and words is compared after loading (`src/sums86.h`, made by `tools/mksums.py`), so a bad floppy says "A FILE IS DAMAGED". After changing the word files build with `TABLES=dir`.

## The user's direction, 24 December 2026 (overrides whatever above says otherwise)
The user, verbatim: "for this i think we need some of my code for reduced lexicon compact dawgs \"acdawgs?\"" and "ok 640kb is enough to store a full csw24 dawg i'm quite sure".

* **Goal: the whole of CSW24, and of NWL23, in memory on the 640 KB machine**, as a DAWG. A smaller word list is only for a 256 KB machine, never a silent substitute.
* **Use the user's code**: the arc-compressed DAWG (`.acdawg`), the compact leaves (`.clv`, some KB for the whole table) and the choice of the strongest subset of words by bytes. It is MAGPIE pull request 572, checked out read-only at `/Users/john/sources/dec24-consoles/tools-dl/magpie-acdawg-src` (`src/ent/dawg_arc_compressed.*`, `src/ent/compact_leaves.*`, `src/impl/compact_leaves_maker.*`, `src/impl/word_playability.*`, `tools/offline_greedy*`). Build in a copy.
* Its figures (the user's, not measured again here): CSW24 472.7 KB in MIN_RAM mode, about 488 KB BALANCED; a subset of about 152,000 words in about 256 KB plays about as well as all of CSW24 (49.9% over a million game pairs).
* It has run on a 68000: notes in `/Users/john/sources/jan14-aviary/research/scrabble-amiga/notes/dawg-acdawg-port.md` (read-only). Learned there: records are bit-packed, least significant bit first; the children of a node are NOT in letter order, so no early exit; prefer BALANCED for speed; step from sibling to sibling by adding the record width, not by multiplying.
* An 8088 pays dearly for unpacking bits (a shift by n takes 8 + 4n clocks, a multiply over 100). So compare honestly, for size and for clocks a node: acdawg as it is; the same idea with record and field widths chosen for bytes (for example 3-byte records with 16-bit local gaps, popular arcs and escapes); plain 3-byte arcs. The fastest one that leaves room for program, leaves, screen work, stack and DOS wins. CGA and Hercules pictures live on the card, not in the 640 KB.
* `offline_greedy` helps for the 256 KB machine; say how strong that one would be.
* **One level only on the 5150: full strength.** The user, 24 December 2026: "ok we won't have multiple levels on the 5150 then". No rated players, no word-knowledge table, no `nerf.c`, no level in the menu. The Pentium version keeps the levels. The user's plays are checked against the whole dictionary.
* **Keyboard and mouse, no pad buttons**: read `/Users/john/sources/dec24-consoles/DESKTOP.md`, the user's wish of 24 December. The keyboard must be enough by itself; a serial mouse is an extra.
