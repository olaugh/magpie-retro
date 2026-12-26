# MAGPIE for the Nintendo 64

A crossword game against the computer, with review, simulation and heat maps, as a cartridge image. It has been run only in an
emulator (ares), never on a real console. DESIGN.md has the decisions, the memory and the speeds.

## Build

    make words          # once: NWL23 and CSW24 from ../common/build
    tools/graph.sh      # once: the word graphs in this console's form (about 15 seconds)
    make                # build/MAGPIE.z64, and build/MAGPIE-JOHN.z64 with John's settings as the defaults

It needs Homebrew's LLVM (clang) and LLVM 18's ld.lld, Python 3, and libdragon's sources in ../tools-dl/n64-libdragon, from which
only the open start program (`boot/bin/ipl3_prod.z64`, Unlicense) is taken. No file of Nintendo's is used, by the image or by the
emulator. The images hold the word lists, which are copyrighted: not for publishing.

## Play on the Mac

    ./play.sh           # john: John's image; 4: a console without the Expansion Pak; full: the whole screen

| Console | Keyboard |
|---|---|
| pad or stick | arrows |
| A, B | X or space, Z or backspace |
| C up, down, left, right | I, K, J, L |
| L, R, Z | Q, E, W |
| START | return |

F turns the whole screen on and off. A USB pad works too: right stick is the C buttons, left trigger is Z. Saves go to `saves/`.

## Buttons

| Button | Your turn | Review |
|---|---|---|
| pad, stick | move the arrow (tiles are stepped over) | choose a play |
| hold R or Z | seven buttons are the seven tiles: their signs appear on the rack | |
| A | take a tile, lay it | rate; simulate; MORE |
| B | take back; held for half a second: all | back |
| C up | play the move | heat map |
| C down | mix the rack | solve the endgame |
| C right | unseen tiles | turn after |
| L or C left | turn the arrow | turn before |
| R | (tiles) | turn after |
| START | menu | menu |

With R held the seven tiles are, from left to right: B, A, C left, C up, C down, C right, Z (with Z held: the last is R).

## Test

    tools/mkares.sh                            # once: the emulator without a window, build/n64, and the window, build/n64play
    tools/run.sh build/MAGPIE.z64 f 300 s a.ppm k start 5 f 200 s b.ppm    # buttons in, pictures out; see tools/ares/n64.cpp
    tools/robot.sh NAME SEED GAMES LIST WATCH [-4]    # whole games by buttons; LIST 0 NWL23, 1 CSW24; -4: 4 MB
    tools/savetest.sh [-4]                     # power off and on, damaged saves
    tools/bench.sh NAME NWL23 GAMES SEED 15 [-4]      # the same plays as on the Mac, and the times

## A real console

Nobody has tried it. The image needs a flash cartridge that takes 16 MB and has SRAM. The start program in the header is signed for
the lock-out chip CIC 6102, as libdragon's documents say, so a cartridge that lets one choose must be set to 6102. The header has
the "ED" field that says 32 KB of SRAM; if the cartridge does not read it, choose SRAM 256 Kbit by hand. NTSC, PAL and
PAL-M timings are in the program; only NTSC has been run. Worth looking at first: does it start, does the picture sit
well on the television (OPTIONS has PICTURE STEADY for sets that flicker), are saves there after the power was off.
