# MAGPIE for the Neo Geo (AES and MVS)

What there is: common/'s whole game runs in an emulator from a 3 MB program ROM with both lexica at full size, drawn with sprites, and common/'s robot plays it from the title to the review. Never run on SNK's system ROM or on a real machine: that is the largest open question. (m) measured here, (e) estimated, (r) only read, source named.

## The problems, worst first

1. **Real system ROM and real machine: untested.** We use only ngdevkit's nullbios. SNK's looks for the security code, the header and, on the MVS, an answer from the Z80 (wiki.neogeodev.org, 68k/Z80_communication: "Z80 ERROR", locked). All are in the ROM as the wiki has them. The Z80's program (tools/m1.py) now does before its answer to $01 what that page asks: sounds off, out of the interrupt by RETN, EI, $01, a loop in RAM; tools/ng's `z 1`, `z 3` show it answering, waiting at $FFFD and starting again (m). See "The first evening" below.
2. **The AES saves to a memory card, through the system ROM's CARD call, which nullbios leaves empty.** 2 KB, 27 blocks of 64 bytes for all games (r, wiki Memory_card); common/'s records need 2,832 bytes for the game alone. src/save.c packs settings, bag, racks and turns into 3 to 8 blocks (m; 17 at worst, e). Two saves in turn, numbers 0 and 1, as common/'s keep.c wants: one cut short leaves the other. When the card is full the older is given up. The review is not saved but worked out again; the clocks go back to the last turn. The wiki allows saves of many blocks ("rounded up to a multiple of 64 bytes"); how long SNK's call takes, and whether it lets us load the first 64 bytes only, as we do to learn the length, is for the real machine.
   Tested only against a CARD call written for the emulator from the wiki (tools/ng.c): power off and on, and power cut in the middle of a write (Checks).
   NEW GAME says NO MEMORY CARD, NEW MEMORY CARD (with FORMAT CARD, and a question before it), CARD IS FULL, CARD IS LOCKED or CARD ERROR, and one can play without saving. A card pulled out in a game: YOUR TURN. GAME NOT SAVED.
3. **NeoSD on an AES: a second way, untested.** Its manual lists "BackRAM Save" for AES mode too (SD card, "every game loop"); how it finds the block it does not say. Our block is in the header, is looked at when we start, and if the card did not take the last save the game hands control back to the system ROM on the way to the title, as on the MVS. Without a card LAST GAME also survives the reset button (m, nullbios; SNK's may clear the memory).
4. **MVS: the battery RAM is written only when the game hands control back** (nullbios; when SNK's does it the wiki does not say). save_home() does so on the way to the title after a game, so an unfinished game is lost when the power goes. One record, not two in turn: a cut while the system ROM copies those 1,088 bytes loses it, and the sums notice. nullbios also forgets to unlock its RAM; we unlock it.
5. **MVS: coins.** The game is free and starts at once. vframe() tells the system ROM each frame whether we are on the title (BIOS_USER_MODE 1) or in a game or its review (2, and player 1 playing). Before that a coin threw one out of the game. Now it only counts as a credit, tiles laid and not played stay (m, `k O`); on the title it starts the title anew. START takes no credit: player_start clears BIOS_START_FLAG. SELECT on a board of many slots changes the game on the title only (r). An abandoned game stays on the screen for ever: whether an arcade needs a time limit, or credits, is the user's to say.
6. **No picture in memory.** 380 sprites, 96 on a line, 8 x 8 fix tiles. Answer: letters lie in the ROM by threes at 5 pixels each, and by twos in the narrow and thin widths. Most seen in whole games: 266 sprites, 67 on a line; none ever refused (m). Price: 6.6 MB of graphics, 8 MB in the cartridge.
7. **320 columns are drawn, about 304 are seen** (r, Geolith's constants). Everything that matters is in the middle 304, so the panel is narrower than the Genesis's: 19 letters in layout 2, 16 in layout 1. Two consequences:
   * Messages: two lines are free above the hints. MARK TILES TO EXCHANGE, THEN START took three and ran into them; it is MARK TILES, THEN START here. A play too long for a line is squeezed, never broken. `python3 test/texts.py build/g2_CSW24/app.c` wraps every text of common/ at both widths, and tools/ng looks for sprites of the message over those of the hints while the robot plays. The end of the game (MAGPIE WINS. PRESS ANY BUTTON TO REVIEW) takes three lines, with no hints under it.
   * The review's table takes two rows a play. Layout 2 now shows all five while simming (turn and iters in one row, grade and loss in one). Layout 1 shows one, and its summary has no room for the list of mistakes.
8. **Frames are not sixtieths.** 59.6 a second (AES), 59.2 (MVS), 50.4 (a PAL AES) (r, wiki Framerate, calculated there, not measured). v_ticks() adds up each frame's true length, by the MVS flag and bit 3 of $3C0006, and gives sixtieths, so the clocks and all limits of time in common/ are right on all three and hz stays 60. 3,000 frames take 50, 50 and 59 seconds off the clock (m). Keys repeat a little slower at 50 frames.
9. **RAM: 62 KB with everything.** 45,724 bytes used, 1,092 of them the save block and its flags, 2,048 for the stack (844 used at most, m), 14,436 left for the search's work space. That is enough: 20,000 bytes would make a turn with a blank 12% faster (m).
10. **GCC 16.2 compiled a loop wrongly** (`move.w (a0)+,(a0,d0)`, every color one place too far). neo.c is built with -fno-ivopts, and tools/gccbug.sh looks at every linked program. A scan of the objects of the other 68000 versions found none.
11. **engine2 and common/'s engine choose differently among plays of equal equity** (its DESIGN.md says so). The robot called right simulations wrong until its own engine was engine2 too: tools/mkrobot.sh.
12. Drawing the panel takes 65,000 to 79,000 clocks (m), 6 ms, longer than the blank: a frame may show half of a change. Not seen in stills; look at it on a television.

## Speed (12 MHz, 15,000 bytes of work space, no wait cycles) (m)

A turn: rack, search, laying the play, in seconds. Two sets of positions made on the desktop, the second by the checker from other games: 1,611 searches (CSW24) and 1,683 (NWL23), all with the desktop's equity. The worst are the worst of these positions, not bounds.

| | searches | mean | median | 95% | worst |
|---|---|---|---|---|---|
| CSW24, no blank | 806 | 0.21 | 0.20 | 0.32 | 0.46 |
| one blank | 507 | 1.88 | 1.51 | 4.52 | 9.35 |
| two blanks | 130 | 6.01 | 4.20 | 17.32 | 22.37 |
| NWL23, no blank | 825 | 0.19 | 0.18 | 0.29 | 0.42 |
| one blank | 543 | 1.71 | 1.41 | 4.00 | 7.41 |
| two blanks | 130 | 5.48 | 4.72 | 14.81 | 24.42 |

With one wait cycle on every read of the ROM: 14% slower (first set only). Which wait cycles a flash cartridge sets is not known. When MAGPIE's clock runs low common/ tries a blank as fewer letters, so a slow turn cannot lose a game on time by itself.
One tile in the bag: 14 to 33 s a turn.
Simulation, 8 plays, 2 plies, seconds a sample: no blank 0.73, one 1.66, two 1.49 (80, 55 and 21 positions; with other positions two blanks took 4.04, 4 of them): about 1.4 samples a second without a blank, 0.6 with one, 0.2 to 0.7 with two. 20 samples of a turn's five or six plays took 6 to 58 s in the robot's games, 8 in the middle. The whole review, every turn of the person to 25 samples: 4.5 and 6.3 minutes in two games. It runs while the summary is shown, as on the other consoles.
Whole games at full strength with 5 minutes each: MAGPIE had 265 to 296 seconds left. 25 minutes are ample.

**Is the clock right?** tools/ng (Geolith) and tools/ares (ares, another 68000): 2,665 marks compared, the same results, 0.005% apart in all. A single mark differs by up to 1,300 clocks where a frame's interrupt falls on its other side, which is half of a very short one; marks longer than a million clocks differ by 0.12% at most.

## Checks (m)

* Robot: 120 games on this round's builds (tools/soak.sh, seeds 200 to 259, 400 to 435 and 500 to 523; the last 24, layout 2, on the ROM as it is now, the others before the last small changes to the panel and the card; 21 in layout 1), both lexica, all levels, the three clocks, AES, MVS and a 50 frame AES, with and without waits: 0 wrong, the watchdog never bit, no sprite refused, no message over a hint, sound silent, no writes to the video chip closer than 12 clocks.
* Card: 12 games the same after power off and on (tools/savetest.sh). 20 games with the power cut in the middle of a save (tools/cuttest.sh): in 19 the game as it was before that save; in one (seed 66) the cut fell behind the record's last byte, and the new game was there whole. No card, raw card, full, locked, pulled out and put back: as written above.
* MVS: 3 finished games came back from the battery RAM after a power-off, and after a coin on the title.
* Second emulator: the title in AES and MVS mode, a new game in AES mode.
* Not checked: fades and flicker; a second player's stick; pictures of every menu.

## The first evening on a real machine

* Take a card, and look for: the title without a crosshatch or Z80 ERROR; the outermost columns; the panel as it is redrawn; NEW GAME's words about the card; one turn, power off, LAST GAME; a coin in a game (MVS).
* The NeoSD can force AES or MVS mode and the region (its manual, Options Menu: System Mode, Region), so one cartridge tries much of both, though not the self-test of an MVS board.
* When a game made at home is refused the NeoSD may start to a crosshatch and no menu: delete LastGame.cfg on the SD card (its manual, as the checker read it).
* Then BackRAM Save on an AES without a card: does LAST GAME come back after the power was off?

## How it is laid out

* P ROM 3 MB. Fixed megabyte: 66,700 bytes of program and fonts, both whole leave tables (805,500), 176,000 free. Bank 0 CSW24, bank 1 NWL23: 4 bytes an arc with addresses made at build time, and the rated players' table; written to $2FFFF0 once, never during a search. Both lexica fit one cartridge; only common/'s compile-time DICT_ keeps one program from offering both.
* C ROM 8 MB, S empty, M 128 KB, V 512 KB empty. `magpie.neo` (12 MB) and the chips' files in `set/`. NGH number 2412 is ours by choice and must differ from every game's. MAME has no entry for it, so MAME itself would need one.
* Video: sprites 1 to 20 the empty board and panel, 21 to 127 tiles, 128 the cursor, then rack, message, hints, panel, clocks: neo.c's zones. Light and dark are palettes.
* Controls: A choose, B back, C turn or shuffle, D or START the menu, SELECT unused. D doubles START because an arcade board may keep START for itself.
* Layout 2 (squares of 13, rack of 20 pixel tiles under the board) or 1 (squares of 14, small rack in the panel): L=1|2.

## Cartridges (r)

NeoSD takes .neo files; AES and MVS need their own cartridge; its "BackRAM Save" keeps the battery RAM on the SD card (its manual, firmware 1.06, at stoneagegamer.com). NeoSD Pro 3,840 Mbit. Darksoft wants files of its own; its limits, as reported by users only, are far above ours. Neo Geo CD: no free system ROM known, 2 MB of RAM for everything: left out.
Licences: nullbios LGPL 3, Geolith BSD, ares ISC. None of them goes into the cartridge.

## Building

`tools/mkrobot.sh CSW24; tools/mkrobot.sh NWL23; make emu; make game L=2 DICT=CSW24; tools/robot.sh CSW24 5 1` (tools/robot.sh needs rsym: `awk '{print $3,$1}' p.sym`). `tools/time.sh NAME DICT 15000 "" ""`, `tools/savetest.sh SEEDS`, `tools/cuttest.sh SEEDS`, `tools/soak.sh OUT L SEEDS`, `make demo L=2`, `tools/mkares.sh`. snap/ and engine/ are copies of common/ and magpie-68k/engine2/src of 24 December (review.c and sim.c of 21:50).

## The plan

1. Real machine first: the .neo as it is on an AES and an MVS. Title, one game, a card, the edges of the picture.
2. Whoever owns common/: CLKX and TABLE measures, a hook for drawing a whole string (tools/patch.py shows the places), DICT_ at run time if one cartridge is to hold both, a hook before NEW GAME and one for a save that failed, the shorter exchange text. Then patch.py goes away.
3. Neo Geo (src/, tools/, test/, Makefile): upper or lower case blanks and STYLED plays (a bold pair table, 1.2 MB); saves as the real CARD call wants them; redraw only rows that change.
4. engine/ stays engine2's: changes are made there, by its owner, and copied.
5. Robot: all.sh gets a Neo Geo line, 100 games a lexicon, and robotcut.h's cuts at any moment (it needs a card interface; tools/cuttest.sh does one cut a game).
