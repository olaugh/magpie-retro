# MAGPIE for the Neo Geo (AES and MVS)

The whole game of the newest ports, in one cartridge image with both word lists and both layouts. Never run on SNK's system ROM or on a real machine: that is the largest open question. (m) measured here in emulators, (e) estimated, (r) only read, source named.
trial/ is the working trial this grew from, with its own DESIGN.md and pictures.

## The decision: the newest ports' code, the trial's drawing

The trial ran an older copy of common/ (snap/) through patches. What was wanted (NEW GAME's question, simulations that go on, a sorted table with headers, gaps, styled plays, heat maps, SOLVE) is all in the shared/, screen/ and common/ that the PlayStation, N64 and Jaguar ports use.
Adding it to the old copy would have meant writing it again and testing it again; so shared/, screen/ and common/ are the Jaguar's, and only what the machine forces is new:

* **src/neo.c, tools/mkgfx.py**: the trial's sprites under the shared code's drawing calls (g_fill, texts, tiles). There is no picture in memory, so what is drawn is remembered as sprites, by zones.
* **shared/panel.c**: texts and columns for a panel of 16 to 19 letters. In BOARD LARGE, if a word of a review's list is too long for two figures beside it, the whole list has one figure (WIN%); the play that was made keeps both above it.
* **shared/files.c**: saves on the memory card and in the battery RAM.
* **src/main.c**: the memory. 62 KB in all. During play the search has about 19,000 bytes; in the review 13.5 KB of them hold the lists of best plays, packed, and the heat map's log, and the search has about 5,600. The search gives the same plays with either, a little slower.

Not here, by the machine: floating tiles and fades (each a second set of sprites), sound (none in the other ports' shared code either).
Not changed, waiting for the user on all ports: the iterations' minimum, the plies, the bag count.

## Problems and open questions, worst first

1. **Real system ROM and real machine: untested.** Only ngdevkit's nullbios has been used. SNK's looks for the security code, the header and, on the MVS, an answer from the Z80; all are in the ROM as wiki.neogeodev.org has them (r).
2. **The home console saves through the system ROM's CARD call, which nullbios leaves empty.** What answers here is our own, written from the wiki (tools/ng.c), so the card has only been tested against our own reading. Settings and game are one record of 3 to 17 of the card's 27 blocks; two records in turn, so a save cut short leaves the one before. Late in a long game, or with other games' saves on the card, two may not fit: then the older is given up first, and a cut in that moment loses the game.
3. **MVS: the battery RAM is written only when the game hands control back** to the system ROM, which it does on the way to the title. An unfinished game is lost with the power.
4. **MVS: coins.** The game is free and starts at once; a coin counts as a credit and disturbs nothing. An abandoned game stays on the screen for ever. Whether an arcade needs a time limit, or credits, is the user's to say.
5. **NeoSD on a home console** may keep the battery RAM on its SD card (r, its manual): untested.
6. **380 sprites, 96 on a line.** Most seen: 324 at once and 73 on a line in the final games (344 and 75 in earlier ones); none refused. When a whole page changes, old and new do not fit together, and it takes two pictures; the heat map gives up shades when sprites run short.
7. **320 columns are drawn, about 304 are seen** on many sets (r). Everything that matters is in the middle 304.
8. **Frames are 59.6, 59.2 or 50.4 a second** (r). The clocks add each frame's true length, by the machine's own flags.
9. A page takes about 6 ms to send, longer than the blank: a frame may show half of a change. Not visible in stills; look at a television.

## A mistake found in the shared code, also in the Jaguar's

common/game.c and common/review.c include common/sim.h, which declares `endrev` and endgame()'s number of searches as bytes. ui.c and sim.c, built with -DCOUNT=u16, have them as words. A 68000 is big-endian, so the byte read is the high one, 0: an endgame of the review got no searches and could be graded wrongly.
Seen in the program magpie-jaguar/build/magpie.elf (`moveb endrev`; 120 becomes 0, 600 becomes 2). Here common/sim.h includes shared/sim.h, and the robot's grades then agree with the desktop's. The Jaguar port has not been touched. The PlayStation, N64, GameCube and PSP versions include shared/sim.h first and look right; their programs were not looked at.

## The compiler

GCC 16.2 for the 68000 makes wrong code with -fivopts and with -flate-combine-instructions (magpie-jaguar/DESIGN.md). Both are off for all C here, engine included. tools/gccbug.sh, the Jaguar's, looks at every linked program; it stops at the end of the code, since the word lists' tables look like anything.

## Speed (12 MHz, no wait cycles) (m)

A turn: rack, search, laying the play, in seconds. Positions from the desktop's games, all with the desktop's equity. The worst are the worst of these positions, not bounds. Work space 19,000 bytes, as in play.

| | searches | mean | median | 95% | worst |
|---|---|---|---|---|---|
| CSW24, no blank | 806 | 0.21 | 0.20 | 0.32 | 0.46 |
| one blank | 507 | 1.70 | 1.35 | 4.22 | 8.66 |
| two blanks | 130 | 5.93 | 4.04 | 17.22 | 21.87 |
| NWL23, no blank | 825 | 0.19 | 0.18 | 0.29 | 0.42 |
| one blank | 543 | 1.51 | 1.21 | 3.60 | 6.79 |
| two blanks | 130 | 5.37 | 4.52 | 14.39 | 24.25 |

In the review's 5,500 bytes (first CSW24 set): 0.23, 2.28 and 5.28 on average, worst 23.5.

Simulation, 8 plays, 2 plies, 5,600 bytes, seconds a sample (one play, one iteration). The run was stopped at 400,000 frames, so these are the first positions of the set, not all:

| | no blank | one blank | two blanks |
|---|---|---|---|
| CSW24 | 0.80 (100 positions, worst 4.3) | 2.26 (63, 10.6) | 2.13 (19, 11.4) |
| NWL23 | 0.67 (115, 4.2) | 1.93 (55, 6.3) | 2.73 (28, 8.1) |

So 10 iterations for each of 11 plays take about a minute and a half without a blank (e), four minutes with one. That is why there is a bar, STOP, and going on later. Longest turn of MAGPIE's seen in whole games: 55 s, with no limit but a 25 minute clock.
With one wait cycle on every read of the ROM the trial was 14% slower; which a flash cartridge sets is not known.
The trial compared the emulator's clock with ares, another 68000: 0.005% apart over 2,665 marks. Not repeated.

## Checks (m)

* Robot, on the final ROMs: 42 different games by the buttons, 989 turns, both lists, both layouts, all options and levels, people and MAGPIE against itself; magpie.neo and magpie-john.neo, AES, MVS and a 50 frame AES. Every play of MAGPIE's (667), 269 simulations and 1,124 grades worked out again on
  the desktop: none differs. No sprite refused, no texts over each other, no access to the video chip too close to the last, the watchdog never bit. 28 times the power went off in the game and 4 times in the middle of a save; the game came back.
  Seed 234 first failed: the robot chose NEW GAME before the first move, where the game starts another at once, and went on with its plan for the old tiles. A fault of the robot, put right; the same game then ran clean.
* Texts that do not fit: none in 8 more games on a build that names them (make X=-DCUTTEXT)
* Speeds: 3,294 searches of both lists, none other than the desktop's.
* Card: missing, raw, full and locked cards each looked at. MVS: a coin in a game keeps the game. A 50 frame home console starts and plays.
* Second emulator (ares): title on AES and MVS, a new game on AES.
* Pictures looked at enlarged: all of pictures/, and every kind of page in both layouts.
* **Not checked:** a real machine; SNK's system ROM; its CARD call; a television's picture and flicker; a real pad; play.sh's window (the program was run with a dummy screen only); a second player's stick.

## How it is laid out

* P ROM 3 MB. Fixed megabyte: 920 KB of 1,024 used, most of it both leave tables. Bank 0 CSW24, bank 1 NWL23: 4 bytes an arc with addresses made at build time; the bank is chosen when a game starts.
* C ROM 8 MB, 54,544 of 65,536 tiles used: letters by threes and twos, regular, bold and thin. S empty, M 128 KB, V 512 KB empty. build/magpie.neo and the chips' files in build/magpie.set/. NGH number 2412 is ours by choice and must differ from every game's.
* RAM: 40.9 KB of variables, the search's room behind them, 2,048 bytes of stack (1,006 used at most).
* build/magpie-john.neo: -DJOHN, the owner's presets (vowels first, upper case blanks, styled plays) and card records of its own, so the two do not read each other's saves.
* Tests: test/robot.c (tools/ngr) and test/timing.c; README.md has the commands.

## The first evening on a real machine

* Take a card, and look for: the title without a crosshatch or Z80 ERROR; the outermost columns; the panel as it is redrawn; NEW GAME's words about the card; one turn, power off, LAST GAME; a coin in a game (MVS).
* The NeoSD can force AES or MVS mode and the region (its manual, Options Menu: System Mode, Region), so one cartridge tries much of both, though not the self-test of an MVS board.
* When a game made at home is refused the NeoSD may start to a crosshatch and no menu: delete LastGame.cfg on the SD card (its manual, as the checker read it).
* Then BackRAM Save on an AES without a card: does LAST GAME come back after the power was off?

## Cartridges (r)

NeoSD takes .neo files; AES and MVS need their own cartridge; its "BackRAM Save" keeps the battery RAM on the SD card (its manual, firmware 1.06, at stoneagegamer.com). NeoSD Pro 3,840 Mbit. Darksoft wants files of its own; its limits, as reported by users only, are far above ours. Neo Geo CD: no free system ROM known, 2 MB of RAM for everything: left out.
Licences: nullbios LGPL 3, Geolith BSD, ares ISC. None of them goes into the cartridge.

