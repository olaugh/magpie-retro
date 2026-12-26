# MAGPIE for the GameCube

A crossword game against the computer, with review, simulation and heat maps, as a disc image for the Nintendo GameCube. Here MAGPIE itself
simulates its plays, solves the pre-endgame and searches the endgame during the game, on the console's own processor. It has been run only in an
emulator (Dolphin), never on a real console. DESIGN.md has the decisions, the measurements and how strong it is.

## Build

    make build/magpie.iso        # the disc
    make build/john.iso          # the same with John's settings as the defaults

It needs Homebrew's LLVM (clang), LLVM 18's ld.lld and Python 3. The start code, the disc's loader and everything that talks to the hardware are
this project's own; no SDK, no file of Nintendo's and no console library is linked. The images hold the word lists, which are copyrighted: not
for publishing.

## Play on the Mac

    ./play.sh                    # john: John's disc; full: the whole screen

| Console | Keyboard |
|---|---|
| pad (or stick) | arrows |
| A, B | X or space, C or backspace |
| X, Y | Z or A, S |
| L, R, Z | Q, E, W or tab |
| C stick | I up, K down, J left, L right |
| START | return |

F turns the whole screen on and off. A USB pad works too. Memory cards go to `saves/`.

## Buttons

| Button | Your turn | Review |
|---|---|---|
| pad, stick | move the arrow (tiles are stepped over) | choose a play |
| hold R | seven buttons are the seven tiles: their signs appear on the rack | |
| A | take a tile, lay it | rate; simulate; MORE |
| B | take back; held for half a second: all | back |
| Y | play the move | heat map |
| X | turn the arrow (L does too) | solve the endgame |
| Z | unseen tiles | |
| C stick | down: mix the rack; up: sort it; left: look back | |
| L, R | (R: tiles) | turn before, turn after |
| START | menu | menu |

With R held the seven tiles are, from left to right: C stick left, up, down, right, then B, A, X.

While MAGPIE thinks you can mix your rack (C down), look at the unseen tiles (Z), and with START tell it to play now.

## MAGPIE's levels

| Level | What it uses |
|---|---|
| FULL POWER | simulation; with one tile in the bag the pre-endgame solver; with none the endgame solver |
| SIMULATION | simulation, and the short endgame search of the other ports |
| STATIC PLAYS | the best play by score and leave, and the short endgame search: MAGPIE on the other consoles |
| RATED 2200, 1800, 1400, 1000 | plays as people of that rating do |

With clocks it shares its time out over the turns that are still to come, and never lets its clock run out; without clocks it takes at most
20 seconds a turn. OPTIONS, SHOW THOUGHTS ON: the play it likes best at the moment, and how good it finds it. Off, there is only a bar.

## Memory card

Five blocks, in slot A or B: settings, the game and its simulations. The game never formats a card and does not write on one whose directory is
damaged. With no card, or a full one, it says so and can be played without saves.

## Test

    tools/mkemu.sh                             # once: the emulator, without a window (gcemu) and with one (gcplay)
    tools/shot.sh build/magpie.iso f 200 k start 5 f 90 s a     # buttons in, pictures out (work/pic/a.png); see tools/emu/emu.cpp
    tools/robot.sh NAME SEED GAMES LIST WATCH CLOCK LEVEL LEVEL2    # whole games by buttons, then every play checked against the Mac
    tools/savetest.sh                          # power off, power off while writing, no card, a full, unformatted, damaged card
    tools/same.sh NWL23 GAMES SEED             # the engine finds the same on the Mac and on the console
    tools/egcon.sh, tools/pegcon.sh            # the endgame and the pre-endgame against native MAGPIE (tools/egloss.py, tools/pegloss.py)
    tools/matches.sh                           # matches between two ways to play, by the console's own clock
    tools/pictures.sh                          # pictures/

## A real console

Nobody has tried it. A GameCube starts only pressed discs of Nintendo's kind. This image needs a console with a drive chip, or an optical drive
replacement, or a loader that serves disc images; the program reads its word lists from the disc (or from what stands in for it), so the DOL alone
does not do. Two things are certain to differ from the emulator:

- **Memory cards.** A real card must be unlocked after power on with a sequence that runs a small program on the sound processor. The only copies
  of that program that I know of (in libogc and elsewhere) may stem from Nintendo's own code, so it is left out here. On a card that is still
  locked the game says CARD IS LOCKED, NO SAVES and changes nothing. After a loader or program that has unlocked the card, it may work.
- **Speed.** Dolphin counts no waits for memory. DESIGN.md, The emulator, has an estimate with them.

Worth looking at first: does it start, does the loading line run, is the picture right on the television you have (60 and 50 lines a second are both
there; a component cable gives whole pictures), and how much a picture of 480 half lines flickers (OPTIONS, PICTURE STEADY).
