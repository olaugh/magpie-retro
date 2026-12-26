# MAGPIE for the PlayStation: decisions and measurements

Every number says what it is: **measured** (in the emulator, by the console's own clock), **documents** (psx-spx), or **estimated**. No
real console was used.

## Toolchain
- LLVM's clang for MIPS I, no SDK; all hardware code is in `psx/`, written from psx-spx, with ps1-bare-metal (MIT) as a reference. clang for
  `-march=mips1` is usable, but not right by itself:
  - its check for a division by zero is `teq`, a MIPS II instruction: `-mno-check-zero-division`;
  - it does not keep two instructions between reading HI/LO and the next multiplication or division;
  - it puts a load into a branch's delay slot when the first instruction at the target uses the value, which the R3000 does not have yet;
  - its assembler has no `rfe`.
  `tools/hilo.py` puts nops in for the second and third, and `tools/mips1.py` reads every finished program and stops the build if anything in it is not for the R3000.
- `tools/mkexe.py` and `tools/mkdisc.py` make the program file and the disc (ISO 9660, 2352-byte sectors with their checks). The licence text's sectors are empty.

## The emulator
Beetle PSX (Mednafen's PlayStation core, GPL-2, from GitHub) with OpenBIOS (MIT), as an interpreter. `tools/mkemu.sh` patches a copy: a disc without a region is accepted, and there is a
clock, a profile and a text port.
- It counts: the instruction cache, memory waits, multiplication and division, GTE, the time that video DMA takes from the processor, the drawing
  chip's time roughly, the disc's speed and seeks.
- Not known: how close it is to a console. It was not compared with measurements from a real one. Its memory card answers at once where a real one needs time to write.

## Memory (measured)
2 MB for everything.

| | NWL23 | CSW24 |
|---|---|---|
| BIOS's area, partly used for tables | 64 KB | 64 KB |
| program and its data | 432 KB | 432 KB |
| panel's picture, drawing lists, tables | 200 KB | 200 KB |
| word graph | 485 KB | 673 KB |
| leave values | 393 KB | 393 KB |
| free after the words | 476 KB | 288 KB |
| heat maps (39 KB) in that room | 12 | 7 |

- The word graph (`host/mkgraph.cpp`) is a forward one: 32 bits an arc, lists that overlap, letters that are asked for most first. The other consoles' graphs, which
  find plays in both directions, are 3 to 5 MB. Both lists are complete: every word was looked up again after it was made.
- The search (`engine/search.h`, `psx/walk.S`) goes through each row from the left, tries the places with the best possible score first and
  stops when no other can win. What it reads most is in the 1 KB scratchpad.
- Video memory, 1 MB: the picture 640x480, a flat picture of 600x440 with a byte a dot, 48 tile faces, palettes. The board's flat picture is there only.
- Heat maps have a byte a square; when one is full its play's are all halved. When there is no room for another turn's map the one looked at longest ago goes;
  the page then says NOT KEPT FOR THIS TURN, and MORE makes a new one.
- The rated players' word table takes the heat maps' room while it is needed.

## Time
Measured, ms, mean / worst. In every run all lines were the same as those of the same source on the Mac.

| | NWL23 | CSW24 |
|---|---|---|
| best play, no blank | 17 / 34 | 19 / 41 |
| one blank | 69 / 138 | 80 / 185 |
| two blanks | 436 / 1235 | 442 / 1188 |
| list for the review, no blank | 34 / 55 | 35 / 75 |
| list, two blanks | 954 / 2585 | 1199 / 2029 |
| a sample, 2 plies | 95 / 188 | |
| a sample, 4 plies | 145 / 258 | |
| endgame, the whole turn | | 435 / 1106 |
| one tile in the bag (two positions) | | 4892 / 5777 |
| words from the disc, s | 3.5 | 4.3 |

In the game itself: 10.4 samples a second with the plays shown on the board, about 11 without (measured, one position).

This search against the shared engine's, both on the Mac: 11,390 lists with NWL23 and 10,939 with CSW24; 10 lists had another play in the
last place, each time one of exactly the same value. Rated players: 1,940 choices, all the same.

## Screen
- 640x480 interlaced, or OPTIONS, PICTURE STEADY: 640x240, each line the mean of two, nothing flickers. Both have the same width, so the switch is cheap.
- 512x240 was not made: the picture is 600 wide (board 400, panel 200), and in 240 lines a tile is 12 lines high whatever the width. At that height
  the letters' level strokes are blurred and the point numbers cannot be read (`pictures/steady.png`), so 480 lines are the default. How much these flicker on a television is not known.
- The two halves. In the 480-line mode the even lines are sent, and the odd ones a sixtieth of a second later. There is no room for a second picture, so
  whatever is drawn in between shows as stripes of two states. In a simulation, where plays change all the time, letters looked as if drawn over
  one another. Now each drawing list waits until the beam has passed its last line in the second half (`gpu_latch` in psx/sys.c, by the line counter's interrupt).
  In 200 pictures of a running simulation none had two states (`tools/comb.py`; before, about half). When five or more tiles
  fly at once across the board there is more to draw than fits, and one picture can still show it. The window and the test pictures show whole pairs only.

## Tiles and rack in 3D (`psx/t3.c`)
- The N64 port's models, light and camera, with whole numbers only. Painter's order. Letters lie on whole dots.
- The chip has no depth buffer, no perspective in its textures, and shades 8-bit textures by corners: tiles are put together from level pieces, shadows are the
  flat picture drawn again with darker corners, and only a flying tile has a slanted texture, over so few dots that it does not show.
- Only what changed is drawn. Making a list and waiting for the beam: 14 ms on average, 80 ms at worst for the whole screen (measured in games).

## Saves
One file of three blocks (`psx/card.c`), with a name and a picture for the console's card page. Settings, game and simulations have two copies each with number, size and sum; the
older is written and read back. A new file's first directory line is written last. Nothing is written to a card that is not formatted
or whose directory does not hold. `tools/savetest.sh`: 21 checks, among them 64 moments at which the power goes, 9 of them in the middle of a copy.

## For the shared sources
- Rated players with CSW24: the N64, PSP and DOS ports compile nerf.c with NWL23's tables only, so with CSW24 it looks its words up with the
  wrong hash; and all use NWL23's table for the end of the bag. Corrected here first (`engine/nerfc_p.c`), in those three later on 25 December 2026.
- `sample()`: the root's `inbag = nb0`, from the N64 port, is in here.

## Not known
Whether it starts on a console; how close the emulator's times are; how it looks on a television; memory cards of other makers; real discs and their
read errors; PAL.

## Games by the robot
50 whole games on the last version (42 at full power, 8 with rated players), both lists, dark and light, 3D and flat, sharp and steady, and MAGPIE against itself: no text cut, nothing
else than what was meant was played or shown, no crash. 89 more on versions of the same day.
