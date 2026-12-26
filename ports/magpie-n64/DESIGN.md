# MAGPIE for the Nintendo 64: decisions and measurements

Every number says what it is: **measured** (in the ares emulator, by the console's own clock), **documents**, or **estimated**. No
real console was used.

## Toolchain and start
- LLVM's clang for MIPS III (n32), no SDK. `tools/mulfix.py` puts a nop between FPU multiplications that would meet the early VR4300's
  multiplication fault. All hardware code is in `n64/`, written from libdragon and the n64brew wiki.
- The header holds libdragon's open start program, signed for CIC 6102 (libdragon, boot/README.md). No file of Nintendo's is used; the
  emulator starts in the state that the console's own start is documented to leave behind.

## Memory
| | 4 MB | 8 MB |
|---|---|---|
| screen 640x480, 16 bits | 600 KB | 600 KB |
| flat picture, 8 bits | 258 KB | 258 KB |
| textures, shadows, drawing lists | 191 KB | 191 KB |
| heat maps, 77 KB each | 2 | 12 |
| leave values | 393 KB | 393 KB |
| word graph | 1.7 to 1.8 MB, the part read most, and 285 (NWL23) or 113 (CSW24) pieces of 512 bytes | whole, 3.9 or 5.0 MB |
| free in the game (measured) | 7 KB | 1.2 MB with NWL23, 187 KB with CSW24 |

The graph (`host/mkng.c`, `engine/ng.c`) has 16 bits a node. What the engine reads most in games on the Mac lies in front; of all reads
99.8 % (NWL23) and 98.8 % (CSW24) fall there, counted on those same games. The rest comes from the cartridge in pieces of 512 bytes.

## Time
ares was compared with measurements that others made on real consoles (rasky/n64-systembench): memory reads, cartridge transfers and the
controller agree, so its model was not changed. It leaves out what the video and drawing chips take from the memory (estimated: a few %)
and the time that drawing itself takes.

The processor's data cache has one place for each address. When the search's stack fell on its tables, the search took twice as long, and
that changed with every build. Both now lie in one 8 KB piece at fixed places (`engine/fastng.h`, `n64/link.ld`).

Measured, 3 games each, ms, mean / worst. The plays and numbers were the same as those of the same source on the Mac in all four runs.

| | NWL23 8 MB | NWL23 4 MB | CSW24 8 MB | CSW24 4 MB |
|---|---|---|---|---|
| best play, no blank | 25 / 90 | 26 / 92 | 25 / 72 | 27 / 72 |
| one blank | 188 / 703 | 194 / 728 | 163 / 527 | 181 / 593 |
| two blanks | 664 / 2438 | 723 / 2919 | 570 / 1510 | 705 / 1827 |
| list for the review, no blank | 39 / 76 | 39 / 77 | 38 / 75 | 39 / 76 |
| list, one blank | 321 / 909 | 325 / 922 | 243 / 684 | 274 / 832 |
| list, two blanks | 1142 / 2781 | 1199 / 2879 | 1068 / 1942 | 1283 / 2345 |
| a sample, 2 plies | 141 / 344 | 143 / 349 | 127 / 207 | 138 / 220 |
| samples a second | 7.1 | 7.0 | 7.9 | 7.3 |
| endgame, the whole turn | 121 / 346 | 121 / 348 | 404 / 2125 | 415 / 2183 |
| one tile in the bag (one position) | 6541 | 6850 | 4254 | 4487 |
| words from the cartridge, s | 0.87 | 0.42 | 1.12 | 0.43 |

## Screen
- 640x480 interlaced, 16 bits. 320x240 and 640x240 have no room for the board, its coordinates and a panel of 23 letters with even letters.
- The picture is 600x440 with 20 pixels round it whose colors go on: 3.1 % at the sides, 4.2 % above and below. An old television that
  hides 5 % would cut into the coordinates.
- OPTIONS, PICTURE STEADY: 240 lines, each the mean of two, for sets on which thin lines flicker.

## Tiles and rack in 3D (`n64/t3.c`)
- Real models: a tile is a block with bevelled edges, lit from the upper left; the rack is an outline drawn along its length: a round
  crest, a back that slopes down to a dark groove, and a round lip in front. The processor turns and projects them, the RDP draws them. No RSP
  program is used; painter's order, no depth buffer. The formulas for triangles follow libdragon's rdpq (Unlicense).
- Light: each face loses a little from its upper left to its lower right corner, the upper and left bevels are nearly white, the lower and
  right ones dark, sides get darker toward the board. Shadows have a soft part, moved down and right, and a dark one close to the tile. The
  squares lie a little deeper than the lines between them. Tiles differ slightly in tone by their letter. The chip's dither pattern hides the steps of 16-bit color.
- Two strengths were compared (`DEPTH` in t3.c; `pictures/compare_*.png`: before, 1, 2). 2 is the default: at 1 the tiles still
  looked thin on the dark board, and the letters are as sharp at 2.
- The eye is below the middle of the board, looking straight at it. The squares stay where they are in the flat picture and the letters
  lie on whole pixels, as sharp as flat, yet each tile shows its front side. `pictures/compare_top_tilt.png` has the straight view on the left: there the
  tiles have hardly any thickness, and the letters are no easier to read. The tilt was chosen.
- Tiles fly from the rack to the board and back, new ones and MAGPIE's play drop in, a mixed rack changes places: 0.17 to 0.22 s each. The game does
  not wait for them.
- Only what changed is drawn, and small pieces are drawn after the beam has passed.
- Tiles that lie square to the picture are drawn in level pieces, one command each, not two triangles.
- Drawing everything with a full board: the processor takes 23 ms at worst (measured, 14 games; 31 ms before the new light), and 5.5 ms a picture on
  average (6.3 before). There are up to 274,000 dots of models (200,000 before), besides the flat picture's 264,000. The drawing chip needs
  10 to 14 ms for all of it (estimated, 2 ms more than before; documents: 62.5 million dots a second in one-cycle mode, four times that when copying, 562 MB/s of
  memory at best). It works beside the processor. A moving tile is a small part of that.
- TILES AND RACK FLAT in OPTIONS draws the flat tiles.

## Controls
The vertical interrupt reads the pad and queues every change, so a press while the engine thinks is not lost. Hints at the bottom right show
the buttons for what is on the screen; with R or Z held, the signs are on the tiles.

## Saves
SRAM, 32 KB: settings (at 0), the game (0x200), the simulations (0x1A00). Each has two copies with number, size and sum; the older is written, then
read back. `tools/savetest.sh` checks power off, one damaged copy and both damaged.

## For merging into the shared sources
- `sample()` in common/sim.c and magpie-dos/shared/sim.c lacks the root's `inbag = nb0`; corrected here in shared/sim.c.
- Shared show.c: SIMSHOW needs LAZY, and does not send its squares to the screen in the modes with a back buffer; handled here.
- The stack and tables of the search should be kept apart in the cache on other machines with direct-mapped caches.

## Not known
Whether it starts on a console; how it looks on a television; the drawing chip's real time; PAL; saves on a flash cartridge; a real pad's stick.

## Either word list, 25 December 2026
The rated players' tables and hash, and the table for the end of the bag, now follow the list that is loaded (`lexcsw`, `nerf_p.c` and `nerfc_p.c`, TWOLISTS in engine.c).
Before, NWL23's were used for CSW24 as well, so its rated players missed the wrong words and full-strength plays near the end of the bag could differ. Checked against programs built for one
list alone: all plays the same on both lists, best plays and players 2200 and 1000.
