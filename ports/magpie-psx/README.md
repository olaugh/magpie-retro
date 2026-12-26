# MAGPIE for the PlayStation

A crossword game against the computer, with review, simulation and heat maps, as a disc image for the first PlayStation. It has been
run only in an emulator (Beetle PSX), never on a real console. DESIGN.md has the decisions, the memory and the speeds.

## Build

    make words          # once: NWL23 and CSW24 in this console's form
    make                # build/MAGPIE.bin and .cue, and build/MAGPIE-JOHN with John's settings as the defaults

It needs Homebrew's LLVM (clang), LLVM 18's ld.lld and Python 3. No SDK, no file of Sony's and no BIOS of Sony's is used, by the disc or
by the emulator. The images hold the word lists, which are copyrighted: not for publishing.

## Play on the Mac

    ./play.sh           # john: John's disc; full: the whole screen

| Console | Keyboard |
|---|---|
| pad | arrows |
| cross, circle | X or space, C or backspace |
| square, triangle | Z or A, S |
| L1, L2, R1, R2 | Q, 1, E, 3 |
| START, SELECT | return, tab |

F turns the whole screen on and off. A USB pad works too. Memory cards go to `saves/`.

## Buttons

| Button | Your turn | Review |
|---|---|---|
| pad | move the arrow (tiles are stepped over) | choose a play |
| hold R1 or R2 | seven buttons are the seven tiles: their signs appear on the rack | |
| cross | take a tile, lay it | rate; simulate; MORE |
| circle | take back; held for half a second: all | back |
| triangle | play the move | heat map |
| square | mix the rack | solve the endgame |
| L1 | turn the arrow | turn before |
| R1 | (tiles) | turn after |
| SELECT | unseen tiles | |
| START | menu | menu |

With R1 held the seven tiles are, from left to right: left, up, down, right, square, cross, circle.

While a turn is simulated the board shows the plays that the simulation makes. OPTIONS, SHOW SIM PLAYS OFF: the board keeps your play and the
heat map grows while it runs.

## Memory card

Three blocks, in slot 1 or 2: settings, the game and its simulations. The game never formats a card and does not write on one whose directory is
damaged. With no card, or a full one, it says so and can be played without saves.

## Test

    tools/mkemu.sh                             # once: the emulator without a window, build/psx, and the window, build/psxplay
    tools/run.sh build/MAGPIE.cue -sav DIR f 700 s a.ppm k start 5 f 400 s b.ppm    # buttons in, pictures out; see tools/psxemu/psx.cpp
    tools/robots.sh FIRST LAST GAMES           # whole games by buttons, four at a time; both lists, all looks, MAGPIE against itself; from 100 on, rated players
    tools/savetest.sh                          # power off, power off while writing, no card, a full, unformatted, damaged card
    tools/bench.sh NWL23 GAMES SEED WHAT       # the same plays as on the Mac, and the times. 1 searches, 2 simulations, 4 endgames, 8 one in the bag
    tools/pos.sh GAMES SEED                    # this port's search against the shared engine's, on the Mac
    tools/pictures.sh                          # pictures/

## A real console

Nobody has tried it. A PlayStation starts only discs with Sony's licence text in their first sectors and a region mark that no burner can
write. The text is left out here on purpose. So this disc needs a console with a mod chip, or a loader that does not check (Unirom,
tonyhax); a console with a mod chip may still refuse a disc without the text, depending on the chip
and the BIOS. The emulator was changed to accept it. Worth looking at first: does it start, does it read the words without
errors (the loading line stands still otherwise), how much the 480-line picture flickers (OPTIONS has PICTURE STEADY), is the game there after the
power was off. NTSC only: PAL is not made.
