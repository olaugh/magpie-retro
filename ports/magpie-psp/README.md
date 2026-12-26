# magpie-psp

MAGPIE for the Sony PSP. What it is, how fast, what is not known yet: DESIGN.md.

## Try it

    tools/pack.sh            # makes $PSPWORK/card/PSP/GAME/MAGPIE, 18.6 MB with both word lists

Your steps:

1. In PPSSPP (Mac or phone): copy the folder `MAGPIE` to its memory stick folder's `PSP/GAME`, then pick MAGPIE in the Homebrew list.
2. On a PSP with custom firmware: the same folder to the card's `PSP/GAME`, over USB. Start it from Game, Memory Stick.
3. Worth looking at first on a console: can the board be read; does a simulated turn show around 2000 samples or more after a minute; does it go on after sleep; does HOME leave it.

The word lists are copyrighted: the packed folder is for you, not to be published.

## Build

`PSPWORK` is where tools, words and builds go, by default `/private/tmp/claude-501/psp`, **which a restart may empty**: set it to a lasting place to keep it, or run setup again.

    tools/setup.sh           # pspdev v20261203 and PPSSPP 2.0.2 from GitHub, checksums checked, PPSSPPHeadless built
    tools/words.sh           # the words from ../common/build, and the PSP's graph
    make                     # the program and the test programs, into $PSPWORK/build

Another place: `export PSPWORK=/some/folder` before all of these; Makefile and scripts take everything else from it (a `PSPDEV` that is already set is kept: unset it if it is another toolchain).

`setup.sh` puts together the steps that were done one by one; it was not run from nothing as a whole.

## Test, all without a window

    tools/old.sh 8 3                                        # on the Mac: the new graph and search against the Pentium's
    tools/bench.sh n NWL23 2 11 15 333 141:72:0             # the PSP finds what the Mac finds, and how long it takes
    CPU=jit tools/bench.sh j CSW24 6 104 15 333             # the same, only the plays, quick
    tools/robot.sh 3 11                                     # whole games by the buttons: want 0 texts cut, 0 BAD
    make touch                                              # letters and points on tiles: want 0 out of rule
    tools/pictures.sh                                       # pictures/
    tools/shot.sh NAME "1:0x4000,..." "2:name,..." SECONDS  # any buttons, any pictures

`make EXTRA=-DTESTING` prints the free memory and texts that do not fit.

`141:72:0` is the timing: hundredths of a cycle an instruction, cycles a cache miss, a write back. It works in the interpreter only. Buttons for `shot.sh`: SELECT 1, START 8, up 10, right 20, down 40, left 80, L 100, R 200, △ 1000, ○ 2000, ✕ 4000, □ 8000, all hexadecimal, added for several.

## Where things are

`psp/` screen, buttons, start, search, robot. `host/` graph maker, comparison, game files from GCG, cache test. `tools/` scripts. `common/ engine/ shared/ screen/ dxtiles/` frozen copies (FROZEN.txt), with the PSP's changes. After a change of art: `python3 dxtiles/tools/mkdx.py`.
