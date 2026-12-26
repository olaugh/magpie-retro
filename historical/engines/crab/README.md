# Crab

Crab won the first Computer Olympiad's Scrabble event in August 1989 with 21 of 24.
Here Crab 1.3 runs on two emulated machines, with its own screen and its own dictionary compiler:

- as a VAX program, built by the C compiler of 4.3BSD (June 1986), on a VAX-11/780. This is the period build.
- as a Sun-4 program in the SunOS 4 file format, built by the archived makefiles as they stand, on a SPARCstation 5. The compiler, library and operating system there are stand-ins, not Sun's.

It is **not** the program that played in London. That one was changed by Graeme and Steve Thomas and is not known to survive.

![Crab 1.3 at the end of a game](../../screenshots/crab/vax43-web2-seed1989-end.png)

## Two programs

| | Crab 1.3 | Rebuilt 1989 variant |
|---|---|---|
| Directory | `src-1.3/` | `thomas-1989/` |
| Authors | Guy Jacobson, Andrew Appel | the same, plus code written in 2026 |
| Move choice | highest score | score plus rack leave |
| Engine label | **C**, rebuilt original source (no source patch) | **D**, historically informed reconstruction |
| Dictionary label | **D** | **D** |
| Hardware label, VAX | **D**: a VAX-11/780 is what the authors wrote it on, not what is known from London | **D** |
| Hardware label, Sun | **E**: a later SPARCstation with a NetBSD kernel | **E** |
| Interface label | **C** | **C**, with another title line |

Letters: A tournament artifact, B period release, C rebuilt original source, D historically informed reconstruction, E modern approximation.

## Provenance

| Fact | Source |
|---|---|
| Source archive packed 14 May 1992; the screen says 1.3, Jacoppel Enterprises; manual page dated 5 October 1986 | [crab.sh.txt](https://www.gtoal.com/wordgames/gatekeeper/crab.sh.txt), in `original/crab/` |
| Written in 1983 on a VAX under UNIX, later moved to a Sun and to the Macintosh; about 1500 lines of C; 1.4 seconds a move on a VAX-11/780 | [Appel and Jacobson, CACM, May 1988](https://www.gtoal.com/wordgames/jacobson+appel/aj.pdf) |
| The dictionary compiler was known to work on Suns and VAXes | `src-1.3/dictionary/README` |
| The Olympiad version had one bug corrected and other rack leave; by the year 2000 the source was called 2.0 | [Steve Thomas, June 2000](https://www.gtoal.com/wordgames/documents/thomas.txt) |

- The Unix directory of `Crab_sources_mac.tgz` is the same as the 1992 archive, file by file, once its CR line ends are turned into LF. That includes the empty top-level `compdict.c`.
- The `.o` files on the web page are not from the period. They are Intel 80386 ELF, made by GCC 2.95.3 of SuSE Linux from 2001. The `dict` and `dict.o` beside them are empty.
- The later web version on that site has two word lists, of 113,809 and 267,751 words. They are modern or undated, so they are not used. The copy is listed in `provenance/MANIFEST.md`.

**A gap in the main source.** Steve Thomas writes that they changed the rack leave part of Appel and Jacobson's program. Crab 1.3 has no rack leave: it takes the highest score, and its manual page calls that a bug. So either they started from another version than 1.3, or he means the empty place for it in `eval.c`, or his memory after 11 years is not exact. Nothing here decides it.

**The machine in London** is not recorded, and it was probably not a Sun: both Suns at the event are accounted for by other programs (inference, medium, `research/LEDGER.md` part 1a). The Sun-4 build is here because the archived makefile was last set for one, not because of London.

## Target system 1: VAX

| | |
|---|---|
| Machine | DEC VAX-11/780 (5 MHz), 8 MB, RA81 disk, TS11 tape, console as a VT100 |
| Emulator | Open SIMH `vax780`, commit `87eb7d5e` |
| System | 4.3 BSD UNIX #1, Fri Jun 6 19:55:29 PDT 1986, installed here from the distribution tape |
| Tape | `43.tap`, SHA-256 `d192e5f9...7766bf9`; two GitHub repositories hold the same bytes: [wvu/ye-olde-bsd](https://github.com/wvu/ye-olde-bsd), [isaiahpettingill/43BSD](https://github.com/isaiahpettingill/43BSD) |
| Licence basis | Berkeley's BSD licence; for the AT&T parts the Caldera licence of January 2002 for old UNIX versions up to 32V, on which BSD for the VAX rests. This is a reading, not legal advice |
| Compiler | 4.3BSD `cc` (the portable C compiler), `-O` |
| Object format | VAX a.out, demand paged; `dict.o` is written directly by Crab's own `compdict` |
| Size | 972,800 bytes of text (944,672 of them the dictionary), 6,144 data, 8,744 bss |

Why a VAX: the paper names it as the machine Crab was written and timed on, the README names it, and 4.3BSD can be fetched freely.

## Target system 2: Sun-4

The archived dictionary makefile has `-DSUN4`: with it `compdict` writes the object header of a SPARC. Both makefiles run unchanged here, and so do the sources.

| Part | What it is |
|---|---|
| Program | SunOS 4 a.out for SPARC, demand paged, static; web2: 1,015,776 bytes of text, 8,192 data, 8,616 bss |
| Compiler | GCC 2.7.2 (1995) with `-traditional`, GNU as and ld 2.16.1, instead of Sun's `cc`; see `toolchains/sunos/README.md` |
| Curses, termlib, `rand` | 4.3BSD's own sources from the tape, compiled for SPARC. `printw` and its three relatives are written again (`sun4/lib/printw.c`) |
| Other library | NetBSD 1.0's with our system calls; `sun4/lib/compat.c` adds `gtty`, `stty`, `stat` |
| Headers | `sun4/include/a.out.h` and `sgtty.h`: ours, the published layout and numbers |
| Machine | QEMU's SPARCstation 5 (170 MHz), 128 MB, NetBSD 10.2 kernel with its SunOS emulation. **Not SunOS**, and a machine later than 1989 |
| Interpreter | `sunrun` runs the same program directly on the Mac |

Real SunOS has not been tried. The programs use only its file format and system calls.

## Dictionary

The archived word list is empty, and the original lexicon (94,240 words in the paper) is not known to survive. What London used is not recorded either.

| Build | List | Words | Edges | Origin |
|---|---|---|---|---|
| `web2` | Webster's New International, second edition, 1934 | 204,125 | 236,168 | `/usr/dict/web2` on the 4.3BSD tape, dated 9 August 1985 |
| `words` | the spelling list of 4.3BSD | 19,315 | 27,016 | `/usr/dict/words` on the tape, dated 11 January 1986 |

Kept are lower case words of 2 to 15 letters, sorted. One-letter words are left out because Crab would play them as words.
Neither is a Scrabble list. `web2` has almost no plurals or verb forms, so there are fewer hooks than in a real game.

## Build and play

```
automation/crab/vax/setup.sh     # fetch, build SIMH, install 4.3BSD, build Crab there
automation/crab/vax/play.sh      # boot in this terminal
```

At `login:` type `root` (no password), then:

```
exec /bin/sh
stty dec; TERM=vt100; export TERM
/usr/crab/web2/crab -s 1989
```

Letters place tiles at the cursor, `.` plays, `~` suggests, `=` passes, `-` exchanges, `?` changes the help, `+` ends.
Other builds on the VAX: `/usr/crab/words/crab`, `/usr/crab/thomas-before/crab`, `/usr/crab/thomas-after/crab`.
To stop: `sync; sync`, Control-E, `q`.

The VAX programs are also in `vax-4.3bsd-binaries/`.
SIMH runs as fast as the Mac allows. For the speed of the time, press Control-E and type `set throttle 500K`, then `c`.

The Sun-4 build needs the 4.3BSD tape (from `setup.sh` above) and the free SPARC toolchain:

```
toolchains/sunos/build-free.sh fetch; toolchains/sunos/build-free.sh tools; toolchains/sunos/build-free.sh netbsd
for n in web2 words thomas-before thomas-after; do engines/crab/sun4/build.sh $n; done
automation/crab/sun4/play.sh ss5 web2 -s 1989      # the SPARCstation boots straight into Crab
automation/crab/sun4/play.sh sunrun web2 -s 1989   # the same program without the machine
```

`+` and `n` end the game and halt the machine; Control-A `x` stops QEMU. The programs are also in `sun4-binaries/`.

## Complete recorded games

Played through Crab's own screen. The player's side uses Crab's keys `~` and `.`, so Crab plays both sides.

| Game | Result (player, CRAB) | Files |
|---|---|---|
| Crab 1.3, web2, `-s 1989` | 334-433 | VAX: [moves](../../game-records/crab/vax43-web2-seed1989.txt), [every screen](../../game-records/crab/vax43-web2-seed1989.screens.txt). Sun: [moves](../../game-records/crab/ss5-web2-seed1989.txt) |
| 1989 variant before the change, `-s 46579` | 529-342 | VAX: [moves](../../game-records/crab/vax43-thomas-before-seed46579.txt), [every screen](../../game-records/crab/vax43-thomas-before-seed46579.screens.txt). Sun: [moves](../../game-records/crab/ss5-thomas-before-seed46579.txt) |
| 1989 variant after the change, `-s 46579` | 499-351 | VAX: [moves](../../game-records/crab/vax43-thomas-after-seed46579.txt), [every screen](../../game-records/crab/vax43-thomas-after-seed46579.screens.txt). Sun: [moves](../../game-records/crab/ss5-thomas-after-seed46579.txt) |

All three games were played on both machines. Every recorded screen is the same on the VAX and on the Sun.

The pictures are drawn from the bytes the machine sent, by a small VT100 model and a modern font. The text files beside them are the same screens.

## Tests

First build the host reference programs, which the tests compare with: `toolchains/crab-host/build-all.sh`. They are modern builds, for tests only.

| Test | Result |
|---|---|
| Moves on the VAX and on the host, all four builds, 100 games each (`automation/crab/vax/compare_moves.py 100 1`) | 10,387 positions, all identical |
| Moves on the emulated SPARCstation and on the host, the same games (`automation/crab/sun4/compare_moves.sh 100 1`) | 10,387 positions, all identical |
| `dict.o` from the VAX and from the host | identical, byte for byte, both lists |
| `dict.o` written on the SPARCstation and by `sunrun` | identical, byte for byte, both lists |
| `crab -l` of the Sun-4 build | gives both word lists back exactly |
| The three recorded games against the host's prediction (`tests/crab/check_ui_game.py`) | identical |
| Independent search of every word at every place (`tests/crab/brute.cc`), Crab 1.3 | `web2` 2,416 and `words` 2,964 positions: no illegal word; 4 and 3 scores below the best, see the blank bug |
| Speed with SIMH held to 500,000 instructions a second | 24 moves in 45 s, 1.9 s a move. The paper says 1.4 s with a smaller lexicon |
| Average final score against itself, `web2`, 100 games | 402. The paper says 377 with its lexicon |

Outputs: `tests/crab/results/`. `compare_moves.py` writes to the VAX's disk; to spare it, set `CRAB_VAX_DIR` to a directory with copies of `rq.dsk` and `boot42`.

## What the source does

- `eval.c` keeps `value` apart from `score`, and then sets them equal. The place for a rack leave was there, unused in 1.3. The search starts at a value of -1000, so 1.3 plays whenever it can.
- `compdict.c` writes a loadable object: header, edges as text, root as data, two symbols. With `-DSUN4` it sets three more header fields for the SPARC.
- An edge is 32 bits: letter in 5, word end `0x40`, last edge `0x80`, next node in the upper 24. The file has the byte order of the machine that wrote it.
- 32-bit `int`, `long` and pointers are assumed throughout. Arguments go between `int` and `unsigned long` without declarations.
- The computer never exchanges. It passes only when it has no move.

### Bugs found

| Bug | Effect |
|---|---|
| `initboard` in `main.c` has no braces after `for`, so the `dcheck` line runs once, with `i == 17`. Its four stores hit three words: `dcheck[1][0]` and, past the end, `dcheck[17][0]` (twice) and `dcheck[17][16]` | none on the VAX or in the Sun-4 build: `atrans` follows, and only its unused border (on the Sun also a gap before it) is hit. Elsewhere it depends on the linker |
| A blank is used only for a letter that is not in the rack | with two of a letter, the blank can land on the better square: 7 of 5,380 positions lost 1 to 5 points |
| One-letter words in the list are played as words | needs a clean list |
| Exchange is allowed with fewer than 7 tiles in the bag | player's side only |
| Macintosh version: a cross word made only of blanks scores nothing for the new tile (`check_sum > 0`) | the Unix version is right here |

Which one the Thomases corrected is not recorded.

## The 1989 variant

**Original:** move generator, checks, dictionary, screen, dealing.
**Documented for the Olympiad:** one bug corrected; the rack leave altered; the program passed with an empty bag to keep EIRST; it was changed during the event.
**Documented, but only for how it was "originally":** score plus rack leave and nothing else, the leave changing with score and spread, no look-ahead. That this means August 1989 is an inference (medium): it was written in 2000.
**Decision:** Crab 1.3 is the base. It is the only version that survives; the Thomases may have had another.
**Invented:** everything in `leave.c`:

- a value for each tile, 3 points off for each duplicate, 2 off for each surplus vowel or consonant;
- extra points for different letters of AEINRST together (5 tiles: 12), which makes EIRST worth 25;
- a weight of 8 eighths, less by one at 300 and again at 500 points in all, less by 2 when ahead by more than 50, more by 2 when behind by more than 50. "Score" could also mean the score of the move; the totals were chosen;
- a pass is worth the leave of the whole rack;
- the change made at the event: with an empty bag the leave counts nothing, and a pass is only for lack of a move;
- the corrected bug is the missing braces in `initboard`.

`-DBEFOREFIX` gives the state before the change. With seed 46579 the bag is empty, Crab holds EIRST, and it passes twice although IRE scores 16:

![Crab passes with EIRST](../../screenshots/crab/vax43-thomas-before-seed46579-pass.png)

After the change it plays its tiles in the same game.

- In 100,000 host games before the change there are 15 where Crab passes holding exactly EIRST with the bag empty. In all 15 the independent search finds a word it could have played (`tests/crab/eirst.sh`).
- In 1,000 games (seeds 1 to 1000, dealt as the program deals) the variant before the change passes 10 times with tiles in the bag. That is mostly not the leave: Crab 1.3, which passes only when it has no move, does so 8 times in the same 1,000, and all 8 are among the 10.

The leave values were not tuned. Their gain is small: 1,214 wins of 2,000 when the side with leave starts, against 575 of 1,000 for the starting side when both use it.

## What is missing

- The tournament program (Crab 2.0 or its forerunner), its leave table, its word list and its machine.
- The original lexicon of 94,240 words.
- A run on real SunOS 4 with Sun's own `cc` and library. SunOS is proprietary and was not fetched. It would test the archived makefile on the system it was set for; it would not bring back the London machine. What is needed: `toolchains/sunos/README.md`, part 2.
- The Macintosh version cannot be rebuilt as it was: the archive has only the C files. Its resources are missing (dialogs, alerts with the help texts, the tile pictures), and so is the compiler whose headers it names.
