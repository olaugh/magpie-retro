# MAGPIE on the Sega Master System and the Game Gear: what a trial found

A trial, not a game. "Measured" ran in an emulator without a window (Genesis Plus GX, checked with Gearsystem); "estimated" is worked out; "read" is from the page named. Nothing has run on a real machine.

**Verdict: it can be done.** Both dictionaries whole, full strength, 5-minute clocks, saves, one program for both machines. What it costs: a cartridge or flash cartridge with 32 KB of RAM and at least 1 MB of ROM; slow turns with blanks (or a limit on what a blank may be, as on the Game Boy); a Master System screen built around its 448 tiles; and simulation in the review that is only a token.

## Problems, worst first

1. **The Master System cannot draw the obvious screen** (measured). Its screen has 768 places and room for 448 tiles. With squares of 11 points the screen needed 512 to 615 tiles in our three positions, 572 in the middle and 640 at most over 600 turns: `pictures/sms-1-1-dark.png` shows it run out. The way round: squares of 12, the board starting at a tile's edge both ways, each line of the panel a row of tiles. The board part then needs at most 313 tiles, and 2,199 of 2,200 turns fit whole; in the last, two rows of the lists would go. Moving the board two points costs 90 tiles, so this layout may not be nudged. The Game Gear has 360 places and no such problem.
2. **32 KB of cartridge RAM is a must** (measured, by the RAM table below). The 8 KB inside is full. The search needs one 16 KB bank and the game's records most of the other. The EverDrive X7s have 32 KB (read); a board with 8 KB would not do. An EverDrive without SRAM is out.
3. **A blank is slow** (measured, CSW24): 10 s on average and 43 at worst with one, 45 and 123 with two. In 200 sides' games the whole game's thinking was 35 s on average, 184 s at the 99th percentile, 188 s at worst: inside 5 minutes, but a two-minute wait is bad to sit through. A blank limited to a few letters helps, table below.
4. **Simulation hardly fits** (estimated). A turn averages 3.2 s, so one round of five plays two turns deep is about 32 s, against thousands of rounds elsewhere. Review here means grades by equity; simulation at most as an overnight option. The endgame solver was not ported or timed; one search with the bag empty takes 1.7 s on average, so it too will be cut to few plays.
5. **ROM of 1 MB for CSW24** (measured), 2 MB for both dictionaries in one (estimated). 512 KB does not hold CSW24: the words alone, in the form used, are 531 KB. The 1 MB limit of the first Master EverDrives and their clones is met with 3 banks of 64 to spare. On original Sega mappers at most 6 bank bits (1 MB) are known (read), so a 2 MB ROM is for flash cartridges only.
6. **Writing to the picture too fast breaks it on real machines**, and an emulator may not show it. While the picture is drawn, writes must be 29 cycles apart (read, Bumbershoot Software; I found no second source). `otir` takes 21. All drawing must keep to that or wait for the blank. Not tested here.
7. **The interrupt and the VDP's address** (met and fixed). The frame interrupt reads the status port, which makes the VDP forget a half-sent address; a tile went to the wrong place now and then. Interrupts off between the two bytes.
8. **A ROM of 32 KB gets no mapper and so no RAM** in Genesis Plus GX (measured). Test ROMs must be larger. The real one is.
9. **The stock Game Gear screen** is "washed out, streaky passive-matrix" (read, Nerdly Pleasures). I found nothing on how small text reads on it. Layout 1's letters are 5 points high, layout 2's 7. This needs eyes on a real one.
10. **Drawing in C is too slow** (measured): 13 s for a whole Master System screen, 6 s on the Game Gear, 2 to 8 frames for one square. The trial draws every point through a buffer; the real one needs assembly here.
11. **A word of eight letters runs into its score** in gg 1's 40 points (`pictures/gg-1-1-light.png`, OILSTONE). The common panel squeezes such words, as on the Game Boy; the trial does not. Also seen there: in the light colors a tile being laid is as white as an empty square and needs another color.

## Speed

`src/searchz.s`, `linesz.s`, `leavesz.s`: the search, the bounds and the leaves in assembly, reading the words and leaves through the mapper as they lie in the cartridge. Games of the engine with itself, NTSC. Every play was compared with the engine on the Mac: 2,210 turns of CSW24 and 2,263 of NWL23, none wrong.

| Seconds a turn | turns | mean | median | 99% | worst |
|---|---|---|---|---|---|
| CSW24, no blank | 1,697 | 1.9 | 1.8 | 3.2 | 4.5 |
| one blank | 279 | 10.1 | 8.1 | 37 | 43 |
| two blanks | 16 | 45 | 36 | - | 123 |
| bag empty | 218 | 1.7 | 0.9 | 14 | 37 |
| NWL23, no blank | 1,715 | 1.8 | 1.7 | 2.8 | 3.6 |
| one blank | 287 | 8.4 | 6.6 | 28 | 33 |
| two blanks | 24 | 44 | 31 | - | 120 |
| bag empty | 237 | 1.1 | 0.8 | 7.3 | 15 |

- The loop over a list's letters is 35 cycles a letter, 9.8 us (counted from the instructions, not timed alone). A turn without a blank: leaves 0.58 s, bounds 0.37, search 0.85, laying the play 0.07.
- PAL: 1.0% slower over 1,251 turns (its clock is 0.9% slower). Gearsystem: the same 690 plays, times within 0.4% in all.
- The 5150 version does CSW24 in 5.98 s with one blank and 24.5 with two at nearly the same speed a letter. I have not found out why this one takes about 1.8 times that; there may be time to win.

Limits, CSW24, 60 games. "Not best" counts plays that differ from the full search:

| | one blank, mean / worst | two blanks, mean / worst | a side's game, mean / worst | not best |
|---|---|---|---|---|
| whole search | 9.3 / 43 | 46 / 123 | 36 / 185 | 0 of 1,325 |
| blank may be 12 letters | 7.0 / 34 | 34 / 111 | 32 / 382 | 11 of 1,322 |
| 8 letters | 5.7 / 29 | 20 / 53 | 29 / 222 | 22 of 1,322 |
| 4 letters | 4.5 / 17 | 8 / 22 | 26 / 96 | 48 of 1,327 |
| whole search, table of beginnings 8 KB | 12.2 / 50 | 46 / 123 | 40 / 202 | 0 |
| the same, 2 KB | 13.7 / 51 | 47 / 125 | 44 / 211 | 0 |

The games part ways once a play differs, so the rows are not the same positions; the 382 s is one odd game with 12 letters. The common program's rule (limits only when the clock runs low) fits here as it is.

## Screens

`build/demo/demo.sms`, `demo.gg` (`demo.sh`), drawn by the machine from positions of a real game; `shots.sh` makes `pictures/MACHINE-LAYOUT-POSITION-COLORS.png` in the screen's shape (SMS points 8 to 7, GG 6 to 5). Tiles counted on the machine and by `tools/tiles.c`.

| | squares | tiles, three positions | |
|---|---|---|---|
| sms 1 | 11 | 599, 615, 512 | does not fit; kept to show why |
| **sms 2** | 12 | 406, 425, 295 | the one to build: largest letters with points; the rack in two rows, 4 and 3 |
| sms 3 | 10 | 431, 441, 338 | wide panel, rack in one row; no room for the 10 of Q and Z; rows cut in 11% of turns |
| **gg 1** | 8 | 146, 143, 132 | the Game Boy's: board, panel, message, rack; words without their squares in the list |
| gg 2 | 9 | 312, 318, 263 | taller letters and a standing rack; the move list goes to a page of its own |

- Two palettes: one for board and rack, one for panel and sprites; 15 or 16 colors used of each. A tile takes one palette, so the panel begins at a tile's edge. The Master System has only 64 colors: light and dark both work, with harsher tones. The Game Gear's 4,096 give the Game Boy Color's look.
- Margins: gg 1 fills all 160 points and has none at the left; gg 2 has 2. The sms 2 panel's first line touches the picture's top edge, inside the border.
- The Q's tail hangs a point below the line in the 4 x 7 letters (drawn here; the common font's does not).

## Memory

RAM, 8 KB inside (C000-DFFF):

| | bytes | |
|---|---|---|
| search tables, mailbox | 1,536 | measured |
| engine and game | 4,661 | measured |
| app, panel, review, sim, hints, rated play | about 930 | measured, file by file, not linked |
| stack | 512 | planned |
| left | about 550 | the drawing's buffer and tile lists do not fit: into the cartridge |

Cartridge RAM. Bank 0: the search's 30 line pages, crossing letters, leaves and the game itself, about 830 bytes free. Bank 1: best plays of 60 turns 7,260, their simulations 5,280, tile lists about 2,800 to 4,300: that leaves 0 to 1 KB for the beginnings. If simulation goes, 4 to 6 KB. The trial gave the beginnings all 16 KB; with 2 KB a side's game takes 44 s and not 36.

ROM, banks of 16 KB, 64 in 1 MB:

| | CSW24 | NWL23 |
|---|---|---|
| program (planned) | 8 | 8 |
| words | 33 | 24 |
| leaves | 4 | 4 |
| rated players' table | 16 | 8 |
| used | 61 | 44 |

Program: the engine and game 25.6 KB with the assembly (linked), the other common files 39 KB for the Z80 at size (compiled one by one, near calls; far calls add about 5 bytes each), the screen about 8 KB (the trial's size): 75 to 80 KB of 128. Bank 0 holds 11 of its 16 KB now.

## What can be shared

- **common/ C**: app, big, game, hint, nerf, panel, review, sim and the fonts compile unchanged for the Z80 (`size.sh`). keep.c does not (a GCC attribute), and is not needed: the game lives in the battery RAM, as on the Game Boy. sim.c's copy of the board, 4 KB, must go to the cartridge.
- **The Game Boy's assembly: by hand only.** Put through the Z80 assembler, 224 of gengb.s's 624 lines fail, 121 of shadowgb.s's 263, 215 of leavesgb.s's 1,066 (`ldh`, `ld a,(hl+)`, `ldhl`, `swap`). It also reads another word format. The search here follows the 68000 and 8088 versions, which suit the Z80 better.
- Master System and Game Gear share everything but the palette, the window's place, the screen file and the menu button.

## Pad

Tested on both emulators: all six inputs, Pause and START. The Game Boy has four buttons, these three.

| | |
|---|---|
| pad | the cursor; down from the board to the rack |
| 1 | back; take the last tile back |
| 2 | lay, choose; again on the same square to turn the arrow |
| START (GG), Pause (SMS) | menu: play the word, shuffle, exchange, options |

The Game Boy's SELECT has no button here: its work goes to the menu, or to 1 held with the pad. Pause is on the console, not the pad, and is an interrupt that cannot be turned off, so the handler only sets a flag. Because it is far away, playing a word should not need it: 2 on the bag's line or past the word's end.

## Saves

`save.sh`: both 16 KB banks filled, the machine reset, all 32,760 bytes checked: right on both emulators and both machines. Real cartridges and what they keep at power off were not tested. The search uses the same RAM as scratch, so the game needs its checksum, as on the Game Boy.

## Headers, regions, cartridges (read)

- "TMR SEGA" at 7FF0. The export Master System's BIOS checks it, the region and the checksum. Here: region 4 (SMS export) or 7 (GG international), size C, so the checksum covers the first 32 KB; sizes 48 KB and 1 MB are said to be buggy in the BIOS and must not be claimed. What a Japanese machine checks the page does not say. No BIOS was used, so this is untested. (smspower.org/Development/ROMHeader)
- The mapper's registers are undefined after reset on some boards: the start code sets all four. The first KB is never switched. (smspower.org/Development/Mappers)
- Master EverDrive X7 and EverDrive GG X7: ROMs to 4 MB, 32 KB of RAM, by the shops' pages (retromodding.com, dragonbox.de). First and cloned Master EverDrives: 1 MB (smspower.org/forums/post129793). An RP2040 cartridge: 2 MB, 32 KB (post128465).
- The EverDrive GG X7 also runs Master System games (nerdlypleasures.blogspot.com, 2021).

## Emulators

| | times a console | |
|---|---|---|
| Genesis Plus GX (../gxtest/vendor) | about 340 | for the robot |
| Gearsystem (../tools-dl/sms-gearsystem, GPLv3) | 65 | the check |

Both by `tools/run.cpp`, one core, no window. Same plays, same pictures (every color of one goes with one of the other).

## To decide

1. Is 32 KB of cartridge RAM as a requirement all right?
2. One ROM for each dictionary at 1 MB, or both at 2 MB, which old EverDrives cannot run? I would make two of 1 MB.
3. A long think with two blanks, or a limited blank always? I would limit it to 8 letters above, say, 30 s.
4. gg 1 or gg 2, once seen on a real Game Gear.

## Files

`build.sh` + `verify.sh` whole turns and their judge (DICT, GAMES, NAME; EMU=gear); `sweep.sh` the limits; `demo.sh`, `shots.sh` screens; `save.sh` saves and buttons; `size.sh` sizes; `tools/mkemu.sh` both emulators. `build/gp/` holds stale object files.
