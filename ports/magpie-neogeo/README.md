# MAGPIE for the Neo Geo

A crossword game against the computer, with review, simulation and heat maps, as a cartridge image for SNK's Neo Geo: the home console (AES) and the
arcade board (MVS). Both word lists (NWL23, CSW24) and both layouts are in the one image. It has been run only in emulators and only with the free system ROM
of ngdevkit (nullbios), never on a real machine and never with SNK's own system ROM. DESIGN.md has the decisions, the measurements and what they are worth.

## Build

    make emu                      # once: the free system ROM and the emulator without a window
    make                          # build/magpie.neo, and the chips' files in build/magpie.set/
    make build/magpie-john.neo    # the owner's version: vowels first, blanks upper case with a red outline, plays styled

It needs the m68k-elf GCC (-fno-ivopts -fno-late-combine-instructions, see DESIGN.md), Python 3 and, for the window, SDL2; the emulator's sources are read from
../tools-dl. The image is a .neo file of 12 MB: P 3 MB, C 8 MB. It holds the word lists, which are copyrighted: not for publishing.

## Play on the Mac

    ./play.sh                     # mine: the owner's version; full: the whole screen; arcade: an MVS board

| Neo Geo | Keyboard |
|---|---|
| stick | arrows |
| A, B, C, D | X or space, C or backspace, Z or A, V or D |
| START, SELECT | return, tab |

F turns the whole screen on and off. A USB pad works too. The memory card is saves/magpie/card.bin (saves/magpie-john for the owner's version), the arcade board's
battery RAM nvram.bin beside it.

## Buttons

| Button | Your turn | Review | The computer plays itself |
|---|---|---|---|
| stick | moves the arrow; with a tile in hand left and right choose another | left, right: a turn; up, down: a play | left: the turn before; right: after |
| A | picks a tile, lays it | rate; simulate; stop; more | the next play |
| B | takes back; held: all | back | |
| C | with tiles laid plays the move, else turns the arrow | heat map; with an empty bag solves the endgame | pause, go on |
| D or START | menu | options | menu |
| SELECT (home console) | unseen tiles | | |

The menu has exchange, pass, mixing and sorting the rack, the unseen tiles, a look back, pause, the options, the keys and NEW GAME, which asks: YES, NEW GAME; REVIEW GAME; CONTINUE GAME.
OPTIONS: colors light or dark, premium labels, points on tiles, rack A to Z or vowels first, plays with brackets or styled, plies and iters of a simulation, the simulated plays on the board, blanks
upper or lower case, and the layout: RACK LARGE or BOARD LARGE.

## Saves

Home console: on the memory card, a moment after each turn, two records in turn, 3 to 17 of its 27 blocks each. Without a card, or if it is full, locked or new, NEW GAME says so and one can play without saving.
Arcade board: in the battery RAM, which the system ROM writes when a game is over and the title comes back. A review is not saved but worked out again.

## Tests

    tools/mkrobot.sh                                              # after make and make emu
    tools/ngr build/magpie.neo [-mvs] -sym build/magpie.sym R build/magpie.sym GAMES SEED
    tools/time.sh NAME CSW24 19000 "" ""                          # the search over positions of the desktop's; POS=all: all of them
    touch Makefile; make X=-DCUTTEXT                              # the robot then names a text that did not fit; the same again without X afterwards

test/robot.c plays whole games by the buttons and does every play, simulation and grade again with the same engine on the desktop. The seed decides the settings; LEX, WATCH, CLOCK, LEVEL, LIGHT, STYLED, VOWELS, LOWER,
MODE, LABELS, POINTS set them. PIC=PREFIX: pictures.
