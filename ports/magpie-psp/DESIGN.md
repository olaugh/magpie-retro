# MAGPIE for the PSP

A trial that runs: the whole game, with both word lists, review, simulation and heat map, as a PSP program (`EBOOT.PBP`) in PPSSPP. **It has never run on a real PSP.** How to build and test it: README.md. Pictures: `pictures/`, twice the real size.

Marks used here: **measured** (in the emulator, by the scripts), **estimated** (emulator with the timing of a real console put in), **from documents**, **not done**.

## In short

- It fits the smallest PSP: 11 MB of the 24 MB a program gets on a PSP-1000, words and all, and about 1 MB more for a game's heat maps.
- MAGPIE's turn is mostly over before it is noticed (estimated, 333 MHz): about 4 ms without blanks, 0.04 s with one, 0.1 s with two, at worst seen 0.64 s. An endgame takes about 0.03 s, at worst 0.28. **The exception is the turn with one tile in the bag**, at FULL POWER only, in about one game of three: 0.6 to 0.9 s on average, at worst seen 4.3 s, with MAGPIE IS THINKING on the screen.
- A simulation does about 40 to 45 samples a second at 2 plies (about 20 on turns with a blank, 70 on the turn in the pictures); a minute a turn gives 1200 to 4000, around 2500 on average. The Pentium MMX 233 does 38 to 83.
- 480 x 272 holds the whole board with coordinates, a panel of 24 letters a line, and the rack.
- A word is laid with one press a tile, while R is held.

## Engine

The Pentium's (`magpie-dos/pentium`, frozen 24 December 2026 23:30, see FROZEN.txt), by its path without the word map: word graph, leaves, win percentages, endgame search, one tile in the bag, simulation. The full word map (128 to 179 MB) cannot fit any PSP.

Two things are new:

- **The graph in 32-bit nodes** (`host/mkgdg.c`), each list with a mask of its letters before it, so a list without a wanted letter costs one read. NWL23 7.6 MB, CSW24 9.4 MB, against 3.4 and 4.4. A second mask, for letters that end words, was tried: 4% slower. Dropped.
- **The search written for this processor** (`psp/fastpsp.h`): everything it reads in one struct, and tiles after which nothing can follow are passed over at once.

Together: searches 1.3 to 1.5 times as fast as the Pentium's code on the same machine (NWL23, seeds 2 and 4, estimated: no blank 6.6 to 4.4 and 5.0 to 3.3 ms, one 49 to 36 and 33 to 24, two 130 to 97 and 113 to 85).

**The same plays as the Mac's build**: `tools/bench.sh` plays games, searches racks with 0, 1 and 2 blanks, lists of 15 and 48 plays, simulations at 2 and 4 plies, endgames, one tile in the bag, and compares every number written down. The last runs, with the game's own budgets for endgames and one tile in the bag: 42 games with the timing (3837 searches, 446 simulations, the 222 MHz ones on positions of the 333 ones) and 12 more without it (1040 and 122): no difference. A reviewer's 5000 searches and 700 simulations: none either. The new graph against the Pentium's, on the Mac: 4472 searches (the first form; 3033 after the last change), no difference.

### Memory (measured)

| | KB |
|---|---|
| program and its fixed data | 730 |
| words, CSW24: graph, leaves, win table | 10,100 |
| heat maps, 77 for each turn simulated: a game of 13 turns (reckoned) | 1000 |
| free in one piece at the start, 24 MB partition | 22,784 |
| free after three CSW24 games with review, only some turns simulated, heap held to 20,480 | 10,048 to 10,192 |
| the same after six games | 9,888 |

So one program for all models, without asking for the large memory of the later ones. What 64 MB could add: both lists at once (no reading when changing), a small word map for short words. Neither is needed.

### Speed

PPSSPP counts about a cycle an instruction and no caches: its own times are too good. Its authors' users say so too: "The PPSSPP emulator cannot be used for timing." (PSPBench). `tools/ppsspp-model.patch` therefore adds two caches of 16 KB, 64-byte lines, 2 ways, and charges what was measured on real consoles by others:

| | figure | source |
|---|---|---|
| cache miss to main memory | 218 ns, 72 cycles at 333 MHz; as many cycles at 222 (322 ns) | [PSPBench](https://github.com/SandstoneDev/PSPBench), PSP-1000 and 3008 |
| load that hits, used at once | 3.2 to 3.3 cycles | the same |
| an instruction on average; a line read | "1.41 cycles an instruction, 79 a line read in" | [phobos PR 279](https://github.com/pwnedbygary/phobos/pull/279), from its writer's PSP-1000 |
| mult 5, div 36, taken branches 3, jumps 2 | cycles | [ps2dev forum](https://lukasz.dk/mirror/forums.ps2dev.org/viewtopic3bd0.html?t=10471) |
| card, one file | 14.8 to 16.2 MB/s, 15 to 18 ms to open | PSPBench |

Checked with PSPBench's own kind of test (`host/chase.c`): 74 cycles past the cache, real 72; 1.8 inside it, real 3.3, so the code's own dependent loads come out a little too cheap here and are only in the average of 1.41.

All **estimated**, with 1.41 and 72 (71 at 222 MHz); mean, in brackets the worst. With the game's own settings: 16 plays compared with one tile in the bag, 3000 searches for an endgame. From 15 games for each list at 333 MHz (seeds 9101 to 9105) and 6 at 222 (9101 and 9102).

| ms | NWL23, 333 MHz | CSW24, 333 | NWL23, 222 | CSW24, 222 |
|---|---|---|---|---|
| best play, no blank | 3.8 (18) | 4.3 (20) | 5.6 (22) | 6.1 (19) |
| one blank | 36 (133) | 40 (166) | 45 (130) | 54 (192) |
| two blanks | 107 (387) | 110 (372) | 149 (440) | 151 (556) |
| list of 15 or 48, two blanks | 196 (414) | 219 (539) | 282 (538) | 316 (751) |
| a sample, 2 plies | 23.3 (88) | 22.3 (89) | 28.9 (81) | 29.3 (62) |
| turns simulated for that | 80 | 78 | 32 | 33 |
| a sample, 4 plies | 29 (144) | 28 (82) | 39 (96) | 42 (123) |
| endgame, whole turn | 30 (282) | 26 (131) | 28 (68) | 22 (64) |
| one in the bag, whole turn | 541 (744) | 561 (1128) | 763 (918) | 570 (594) |

**Samples a second**, 2 plies, 333 MHz, these turns and those of a reviewer's runs together: **45 with NWL23** (141 turns), **41 with CSW24** (118). Single sets of positions give from 22 to 70: racks with a blank take two to three times as long. An earlier edition of this page said 54 and 42, from 11 and 10 turns.

**One tile in the bag**: with a reviewer's games, 16 and 19 such turns: mean 0.6 s (NWL23) and 0.9 s (CSW24), the worst 4.3 s (CSW24, seed 5002). The game gives this turn 60 s, so nothing cuts it short. At 222 MHz the worst would be about 6.5 s. An earlier edition gave 0.2 to 0.4 s: the test then compared 8 plays, not the game's 16.

Worst seen in any run at 333 MHz: 642 ms for one best play (CSW24, two blanks), 1040 ms for a list of 15 or 48, as the review makes them. The 222 columns come from fewer positions. On the same positions the clock alone makes 1.5 times the time.

How sure is it? Same positions, NWL23, 333 MHz, a sample at 2 plies: **12.1 ms** if every instruction took one cycle (cannot be better), **15.6** by the figures above (from the 222 run), **15.9** with 79 cycles a line. I expect a real PSP within about 30% of the table; that is a judgment, which the emulator cannot confirm: every instruction costs the same average here, and loads used at once, branches and the queue to memory have no cost of their own. A reviewer's rough bound for those came to 15 to 20% slower. The program itself, with drawing: 2186 samples in 31 s at 333 MHz on the turn in `pictures/review.png`, which is quicker than most; 1453 at 222, measured before the last changes to the screen.

Reading the words: 10 MB at 14.8 MB/s would be **0.7 s** on a good card (estimated; the emulator's 0.15 s means nothing), more on an old one.

Not used: the vector unit (nothing here is a vector), and the second processor, the Media Engine. It has the same speed and its own cache, and a simulation could run on both, nearly twice the samples; but only kernel-mode homebrew reaches it, and PPSSPP would not prove it. A later step, on a real console.

## Screen

Drawn a byte a pixel in memory as the Pentium's 256 color modes are; only changed pieces go to the 32-bit screen, through a palette of our own. So dxtiles' look, both themes and the heat map came over whole.

- **Squares of 17 pixels** (tile 16, gap 1): 255 rows of board, 15 above for A to O. With 18 the board takes 270 of 272 rows and the coordinates would have to go; they are wanted for reading "8D". Hence 17.
- **Letters 8 high** instead of the 7 that MAGPIEdx's proportions give, in rows 1 to 8 of the tile's 16, points 5 high in rows 10 to 14: a free row between them, one below, one at the right. Tiles without points, and framed blanks, have their letter two rows lower. The rack's letters stand a row higher than by the rule, and Q's tail ends on the line. `host/touch.c` looks at all 26 letters, board and rack, smooth and one bit: 104 tiles, none out of the rule (before the review 15 were: C, H, K, M, Q, W, X, Z). The screen has about 128 pixels an inch: capitals on the board are 1.6 mm, the panel's 1.8 mm, the rack's 2.4 mm. **Not judged on a real 4.3 inch screen**, nor on the Go's 3.8 inch, where all is 12% smaller.
- The letters 8 and 6 high, labels 5 high and marks were made by rule from Inter (`tools/mkart.py`) and not yet gone over by hand, as the bigger ones were.
- **Panel** 198 wide at the right, 24 letters of 8 x 12 a line. **The rack stands under it**, tiles 27 x 27: under the board there is no room.
- In a review both scores share a line and the move box goes, so 7 plays are seen beside the play made, with samples, scale of the heat map and the bar of the time; fewer if words need a second line (as few as 3 with words of 14 or 15 letters and brackets). Small arrows at the right of the rule over the list say that it goes on above or below. The summary's list of the worst turns has them too, and room for four lines under WHOLE GAME; its heading BIGGEST MISTAKES was given up for them.
- In a review the message shares its line with ○ BACK; when there is no message the line says L,R TURN.
- LOOK BACK shows bag, scores and rack as that turn began, the player of that turn lit, and leaves out the unseen letters, which are today's.
- Defaults as asked: rack A TO Z, brackets, lower case blanks; dark. Styled plays and vowels first are in OPTIONS.

Pictures: `turn`, `chord` (R held), `summary`, `review`, `heat`, `review-light`, `turn-light`, `blank-light`, `menu-light`. All from the real game in `samplepos/game.gcg`.

## Controls

| | |
|---|---|
| pad or stick | move the arrow; tiles are stepped over; the stick is faster |
| L | turn the arrow |
| **hold R** | seven buttons are the seven tiles, signs over the rack: left up down right □ △ ○. One press lays a tile and moves on; on a tile that is laid it takes it back. R + ✕ skips a square |
| ✕ | without R: hold a tile, left and right choose, ✕ lays it |
| ○ | take back; held for half a second, without R: take all back |
| △ | play |
| □ | mix |
| L + left, right | shift the held tile in the rack |
| START, SELECT | menu, unseen tiles |

A seven-letter word is about 8 presses once the arrow stands. A blank opens its letters in rows of six, starting at E whatever the board, so that it gives no hint. Exchange: in the menu; mark with ✕ or with R as above, △ is done. LOOK BACK in the menu goes through the turns played. Review: L and R turns, up and down plays, ✕ simulate, stop, more, △ heat map, □ solve the endgame. OPTIONS can change ✕ and ○ over, as Japanese consoles have them; the KEYS page and "held: take all back" go with it. With R held nothing changes: ○ stays the seventh tile, ✕ the skip.

A thread reads the buttons at every picture, so none is lost while the engine works.

**Tested** by a person made of buttons only (`psp/robot.c`): 15 games, 168 turns, 812 tiles, 13 exchanges, 4606 presses in the last runs, with tiles taken back, random walks through the review, 128 tiles laid with a long press, and ✕ and ○ changed over in every other run. Every move played was the one meant, no text was cut. The long presses came in after a reviewer found that R with ○ held for half a second took all tiles back; the test now fails with the old code (5 faults in 4 games) and passes with the new.

## Saves and sleep

Settings, game and simulations are files beside the program, with a sum over each, written under another name first (`shared/files.c`). The game is written at the start of the person's every turn, so an empty battery loses at most the tiles just laid, and in a timed game the time used on that turn is given back. Leaving by the menu or HOME writes a timed game once more, with its clock. Going on after the program was cut off: tested in the emulator.

Sleep: no file stays open. A callback takes the time asleep off the clocks, and the speed is set again on waking. **Not tested**: the emulator without a window has no sleep switch. The same goes for HOME.

A file CLOCK.TXT with 222 in it beside the program lowers the speed for the battery's sake; the game stays quick.

## On a real console (from documents, nothing tried)

- **It is unsigned homebrew**: the console needs custom firmware. We sign nothing and use no keys. [ARK-4](https://github.com/PSP-Archive/ARK-4) says "Compatible with every PSP model", from official 6.61; without a permanent install it is started again after each power-off. Then the folder goes to `ms0:/PSP/GAME/MAGPIE` ([pspdev](https://pspdev.github.io/basic_programs.html)); on a Go also `ef0:`.
- **Models**: 32 MB on the PSP-1000, 64 on 2000, 3000, Go and Street; processor and speed are the same (PSPBench finds 1000 and 3008 alike). Go: 3.8 inch screen, 16 GB inside. Street: no Wi-Fi, which we do not use. This program treats all the same.
- ARK can hold the clock at a fixed speed, which then overrides ours (PSPBench).
- **PS Vita**: in its PSP mode, by [Adrenaline](https://github.com/TheOfficialFloW/Adrenaline) or ARK-4, both on a Vita that is itself opened up; the usual folder is `ux0:pspemu/PSP/GAME/MAGPIE`. The Vita's screen is 960 x 544, exactly twice ours. Adrenaline's own setup wants Sony's 6.61 firmware file: the owner's matter, not in this project.
- The simplest first try needs no console: PPSSPP on a phone or the Mac takes the same folder.

## Not done

- A real PSP or Vita: speed, legibility, the stick's feel, sleep, HOME.
- Letters gone over by hand; sound (the PC version has none either).
- Newer wishes in DESKTOP.md: the NEW GAME / REVIEW GAME / CONTINUE question, MAGPIE against MAGPIE. The frozen sources did not have them; magpie-dos/shared has them since 24 December 23:52 (`watch.h`, `ui.c`).
- The Media Engine; reading a GCG file from the card.
- `shared/`, `screen/`, `engine/` and `dxtiles/` are copies with changes under `#ifdef PSPUI`. If the PSP goes on, those should go back into magpie-dos so that there is one source.

## Either word list, 25 December 2026
The rated players' tables and hash, and the table for the end of the bag, now follow the list that is loaded (`lexcsw`, `nerf_p.c` and `nerfc_p.c`, TWOLISTS in engine.c).
Before, NWL23's were used for CSW24 as well, so its rated players missed the wrong words and full-strength plays near the end of the bag could differ. Checked against programs built for one
list alone: all plays the same on both lists, best plays and players 2200 and 1000.
