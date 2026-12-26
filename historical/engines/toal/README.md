# Graham Toal's Scrabble (Acorn Archimedes)

**State:** the ARMv2 application runs under a RISC OS on an emulated Archimedes (ArcEm: ARM2, 8 MHz, 4 MB), started
from two 800K floppy images or from a host folder, and plays whole games typed on the emulated keyboard. All its
output agrees with the Mac build. **That RISC OS is ROO311, a free system of 2026, not RISC OS 2.00 and not what ran in
London.** Everything is ready for a real RISC OS 2.00 ROM, which John has to supply; nothing was tried on one, nor on
Arthur or a real machine.

## Identity

| | |
|---|---|
| Author, version | Graham Toal; the text version he published, no version number. Notes in the source say it was put together for the competition |
| Original files | `original/toal/`, from <https://www.gtoal.com/wordgames/gtscrab/>; hashes and dates in `provenance/MANIFEST.md` |
| Target | ARM2 at 8 MHz, ARMv2 instructions, 26-bit mode. Image at &8000, type &FF8, AIF header |
| System | written to calls documented for RISC OS 2 (April 1989), believed present in Arthur 1.20 as well; not tried on either; run on ROO311, which reports itself as 3.11 |
| Memory | full word list: 2,954K slot, so a 4 MB machine. `-DTESTING` form (the author's option, a quarter of each list): 773K. Smallest slots in which an opening move works in the harness; one K less gives `No room for 15 letter words` |
| Compiler | GCC 4.7.4 with the GCCSDK patches, binutils 2.24 (sources, patches and options in `toolchains/riscos/scripts/build-cross.sh`), `-march=armv2 -mlibscl -mfpu=fpa -O2 -DTTY`. Not the compiler of 1989 |
| Library | `riscos/src/crt0.s`, `rt.c`: written for this project in place of Acorn's C library, which is not free |
| Patches | none; `scrab.c` is compiled as it is |

## Facts, inferences, decisions

- FACT: Toal says his Archimedes version was entered in the Olympiad, came fourth of about six and beat Monty, and
  that it had no strategy (<https://www.gtoal.com/wordgames/scrabble.html>, copy in `original/documents/scrabble.html`).
- FACT: neither preserved version is the final one; that one and the graphical front end were lost
  (`original/toal/README`).
- FACT: the ICGA table lists the fourth entry only as "Scrabble", without an author. It scored 9 of 24: 1 against Crab,
  1 against Tyler, 2 against Quetzal, 5 against Monty
  (<https://www.game-ai-forum.org/icga-tournaments/round.php?tournament=131&round=1>).
- INFERENCE, very sure: that entry is Toal's. His account fits it: fourth place, and a win over Monty. No source found
  names him as its author (`research/LEDGER.md`, part 5).
- FACT: the C is a p2c translation of his Pascal, maintained afterwards. The Pascal is an older version.
- FACT: both files have remarks dated 1999 (`scrab.c` line 2023, `scrab.p` line 1095). They are remarks; how much
  code changed between 1989 and 1999 cannot be seen from the files.
- NOT FOUND: the model and system version used in London.
- INFERENCE: the program's arrays take 2.75 MB with this word list, so with this list it needed 4 MB: an A440, A440/1
  or an expanded 400-series machine. If the 1989 list or arrays were smaller, this does not hold.
- INFERENCE: names such as `w.2`, `board.init` and `c.frontend` are RISC OS paths, "." being the directory separator.
  So `w.2` is file `2` in directory `w`, and the program needs no change to find its files there.
- INFERENCE: the preserved binary `original/toal/scrab` is an i386 a.out for a BSD-type PC, no use here.
- DECISION: ARM2, 4 MB, RISC OS 2 calls. DECISION: the text interface, the only one that survives.

## Dictionary

`w.2` to `w.15`, 160,826 words (92, 966, 4146, 8991, 15452, 22144, 25269, 24268, 21092, 15674, 10605, 6539, 3692,
1896). Counts and word lengths were checked against the source. Source and date are unknown. Toal calls it "of dubious
quality" in the README but the list used at the event fairly strong on his page, so it may not be the 1989 list.

## Labels

| Part | Label | Why |
|---|---|---|
| Engine | C | original source rebuilt, no patches; not the final 1989 version |
| Dictionary | unproven, at best B | published with the engine; date unknown |
| Hardware | E | ArcEm, an emulated Archimedes with 4 MB, with this project's timing patch; the model used in London is not known |
| Operating system (part of the hardware label) | E | ROO311, a modern free RISC OS. With John's RISC OS 2.00 ROM the system would be of the period, but whether London used it is not known |
| Interface | C | the author's debugging interface, not the windows shown in 1989 |

## Differences from 1989 that are known

Not the final version; no Wimp interface; another compiler and C library; word list possibly another.

## Limits and bugs of the original, kept

- It plays the highest score only, and never exchanges. When it cannot move it prints `Couldn't move - exchange tiles?`,
  exchanges nothing, and goes on to ask for the opponent's move.
- It holds no bag, no totals and no end of game. The operator does all that.
- Blanks score as their letter along the main word (known to the author). The referee here records the rules' score.
- **It can lay a tile it does not hold.** With a blank and anagrams that share letters it finds one word, then places
  another: from T G V M E G and a blank it laid U (the blank), M and P to make PUMP, and it held no P (seed 1, move 16). 7 such moves in 60 games.
  It prints "Too many copies of" and goes on. The referee notes the move and lets it stand.
- One anagram per set of letters is tried, whichever the binary search meets.
- Words crossing a blank on the board are not found; an opponent's blank typed in is stored as an ordinary letter.

## What the new library adds

`scrab.c` does not look at whether a file was opened. The library does it for it: if a word list is in neither place it
prints `Can't open w.2` and ends the program. Escape at a prompt also ends it. The library changes nothing else that
can be seen.

## Build and play

First the cross compiler, once; it is not kept in git. The script fetches the sources from GitHub, names every commit
and hash, and applies GCCSDK's patches and the two in `toolchains/riscos/patches`:

    sh toolchains/riscos/scripts/build-cross.sh

Then:

    sh engines/toal/riscos/build.sh          # scrab,ff8 and scrabq,ff8 in engines/toal/riscos/build
    sh engines/toal/host/build.sh            # reference build for this Mac
    sh emulators/arm2-harness/build.sh       # arm2run, and arcemrun if ArcEm is cloned in emulators/src/ArcEm
    automation/toal/target.sh DIR            # play by hand in the harness
    automation/toal/arcem.sh DIR             # the same with ArcEm's processor

DIR holds `w/2` to `w/15` and `board/init` (`original/toal/w.2` ... and `board.init`); one is ready in
`emulators/build/toal/!Scrabble`. Answer `n` for the engine to start. It then asks for its tiles (a space is a blank).
For your move give the number of tiles (0 to pass), then for each one letter, column letter and row, as `m e7`.

    python3 automation/toal/play.py --engine "$PWD/automation/toal/target.sh %d" \
        --appdir 'emulators/build/toal/!Scrabble' --seed 4 --record OUT

## On RISC OS

Once, after `build-cross.sh` and `riscos/build.sh`:

    sh toolchains/riscos/scripts/build-roo311.sh     # the free ROM, 2 MB, half a minute
    sh emulators/arcem-headless/build.sh             # ArcEm without a window, for scripts
    python3 engines/toal/riscos/make-app.py          # !Scrabble and the floppy images, in disk-images/toal

Then:

    automation/toal/riscos.sh                        # start it and play by hand in the terminal
    automation/toal/riscos.sh -d floppy              # the same from the two floppies
    automation/toal/riscos.sh -w                     # in a window; press F12 and type the two lines it tells you
    python3 automation/toal/play.py --engine "$PWD/automation/toal/riscos.sh -d floppy %d" --seed 4 \
        --check "$PWD/engines/toal/host/scrab" --checkdir "$PWD/engines/toal/host/app" --record OUT --shots OUT

| Image in `disk-images/toal` (not in git) | Holds |
|---|---|
| `scrabble1.adf`, disc name Scrabble | `!Scrabble` with the program and lists 2-5, 7, 11-15 |
| `scrabble2.adf`, disc name ScrabWords | lists 6, 8, 9, 10 |
| `scrabbleq.adf`, disc name ScrabbleQ | the quarter-list form on one disc; runs with 2 MB. With 1 MB the desktop leaves less than the 776K it wants |

`!Run` was written here: it asks for 2,960K, sets `ScrabbleWords$Path`, and runs `scrab` in its own directory. The images are
800K ADFS, made with `adfsimg.py`. With one drive RISC OS asks for the disc ScrabWords, as it should; the scripts have
two drives and do not change discs.

### With a RISC OS 2.00 ROM

Put it in `toolchains/private/riscos2/` (ignored by git): one file of 524,288 bytes with any name, or the four chips of
131,072 bytes, named so that they sort IC24, IC25, IC26, IC27. Then one command:

    automation/toal/riscos.sh -s 2

It starts from the floppies, as HostFS comes in an extension ROM that RISC OS 2.00 may not look for. For whole games
use the `play.py` line above with `-s 2 %d` in place of `-d floppy %d`. Tried with the free ROM in that place only, as
one file and split in four. The start keys were tried from the desktop, from the `*` prompt and from BASIC, as it is
not known which RISC OS 2.00 shows with these settings. If it does not start, `stuck.png` in
`emulators/build/toal/machine` shows its screen, and `automation/toal/cmos-mode12.hex` (settings made on ROO311: mode 12, TV
monitor, two drives) is the first thing to suspect.

### Time

On the emulated machine's own clock, mode 12, 40 games with the full lists (20 from the floppies, 20 from the host folder): a search
without a blank takes a median of 7.3 s, at most 12.0 s (944 searches); with a blank a median of 93 s, from 8 to 150 s (83
searches). Reading the lists takes about 68 s from the host folder.

How far to trust it: ArcEm counts one tick for every memory access and sets its clock by the host, so the headless
build is patched (`emulators/arcem-headless/arcem-timing.diff`): sequential and other cycles, ROM speed, and 16% of the
bus for the screen. The harness, another program with the same rules, gives times that agree within about 2% once the
screen's share is taken out. Both are this project's reading of the ARM2 and MEMC and neither was compared with a real
machine (INFERENCE: right to perhaps 10%). Another screen mode changes it. Floppy times are not to be trusted at all.

## Tests

| Test | Result |
|---|---|
| Every instruction word decoded (`tests/toal/check_armv2.py`) | 5,963 instructions, none later than ARMv2, no coprocessor use |
| ARMv2 program in the harness against the Mac build, whole games, all output compared | 42 games, 1,070 positions, no difference |
| The same program on ArcEm's ARM2 interpreter against the Mac build | 42 games, 1,082 positions, no difference |
| Quarter-list form in a 776K slot, on each of the two interpreters, against the Mac build | the same 30 games, 369 positions, no difference |
| Lists 10 to 15 only in the second place, `ScrabbleWords:` | same output as with all in one place |
| Cross compiler built again in an empty directory with `build-cross.sh`, from the archives already here, then `scrab,ff8` and `scrabq,ff8` with it | both identical byte for byte; the script's own downloading was not run |
| **On RISC OS (ROO311) in ArcEm, from the two floppies**, against the Mac build | 20 games, 514 positions, no difference |
| The same from the host folder | 20 games, 513 positions, no difference |
| Quarter-list form on RISC OS from its one floppy, against the Mac build | 20 games, 207 positions, no difference |
| Second check, other seeds, on RISC OS against the Mac build: 501-503 floppies, 601-603 host folder, 701-703 quarter lists, 801 with the free ROM split into four chip files (`-s 2`) | 10 games, 222 positions, no difference; seed 4 again gives the same moves, times and pictures |
| ROO311 built again from a clean clone of the local copy with `build-roo311.sh`; the floppy images made again | identical byte for byte; the script's download from GitHub was not run |
| Mac build with signed against unsigned `char` | 60 games, 1,530 positions, no difference |

`arm2run` stops at any later instruction, unaligned word access, access outside the slot or unknown call. Its decoding
was written by the same hand as the checker. `arcemrun` is the independent check of the processor: the instructions are
carried out by ArcEm's own code. The OS calls are the same host code in both.
ROO311 is the second opinion for the OS calls: keyboard, screen, files, memory limit and exit are carried out by a system not
written here. It is not RISC OS 2, so a call that 2.00 lacks would not show. The headless front end only looks at the program's calls to copy
its text out; the pictures are of the emulated screen. Results: `tests/toal/results/riscos-*.txt`.

Harness time at 8 MHz, without disc, OS and video DMA time, so a real machine is slower: 55 s to read the lists; in the
recorded game a median of about 6 s per search, and 65 and 81 s for the two racks with a blank.

## Recorded game

`game-records/toal/game4.txt`, both screens beside it: two copies of the ARMv2 program, bag from seed 4, 22 moves,
414-411. The rules' scores are used; the program claimed 6 and 2 points more on the two moves with a blank.

`game-records/toal/riscos/` holds the same game played on ROO311 from the floppies, with the time of every search;
move by move it is the same game. Its screens, one for each move, are in `screenshots/toal/riscos/`: 640 by 256 pixels
with every row doubled.

## What the source shows about the Wimp version

- `find_move(...)` is called with everything it needs: board, player, rack, a poll function, and returns the tiles as a
  list of `move_info` (rack position, tile, letter shown, x, y), the word, its start and direction, the cross-words and
  the score. `place(...)` does the same checks for a person's move. Neither keeps state between moves.
- The poll function is called all through the search, so that "other RISC OS applications" get their turn: cooperative
  multitasking under RISC OS. In the text build it is empty.
- `c.frontend` held `rackindex` and a rack buffer of 7. The TO DO list puts tile highlighting there.
- Players are numbered 0 to 3, so the front end was meant for up to four.
- Still to do according to the notes: taking back a challenged word, and what to do when no move exists.

## What is missing

1. **A real RISC OS 2.00 ROM**, from John. Acorn's are proprietary and were not fetched.
2. **A look at the windowed form** (`-w`). It was started with a dummy screen only: the ROM starts and HostFS answers.

ROO311 (<https://github.com/jameshansen/ROO311>, Apache 2.0) ports RISC OS Open sources to 26-bit machines; its README says
its author looked at the commercial 3.11 to a limited extent. Its build stopped with only "exit 1" because macOS's
`cp -n` reports a file it left out as an error; that and a `sed` option are the whole patch, `toolchains/riscos/patches/roo311-macos.diff`.

The windowed ArcEm is version 1.50.2. It was built with:

    cmake -S emulators/src/ArcEm -B emulators/build/arcem -DSYSTEM=SDL2 -DCMAKE_BUILD_TYPE=Release -DSOUND_SUPPORT=OFF
    make -C emulators/build/arcem

## Other clones

`emulators/src/acornfsextract` (<https://github.com/arcology-digipres/acornfsextract>), `emulators/src/risc-os`
(<https://github.com/merlinorg/risc-os>, of which only `adfsimg.py` is used) and `emulators/src/linux-adfs` (`dir_f.c` and `dir_f.h`,
identical to those of Linux 5.4 at <https://github.com/torvalds/linux/tree/v5.4/fs/adfs>). All are ignored
by git. The first carries test images in `data/`, among them two Solidisk utility discs, one
with "ADFS/DFS 2.1 system files". Its README calls them freely redistributable on its own reasoning, not on a licence. They were
not unpacked or used. Whether to keep that clone is for John.
