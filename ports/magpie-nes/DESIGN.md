# MAGPIE for the NES: how it is made

"Measured" means run here; "estimate" and "not checked" say so. Nothing has run on a real NES.

## 1. Decisions

| | |
|---|---|
| Cartridge | MMC5 (mapper 5), NES 2.0 header: 1 MB program ROM, 64 KB battery RAM, 32 KB CHR RAM. One ROM per lexicon |
| Second target, later | Rainbow (mapper 682): the same source; can be manufactured today and can hold both lexica |
| Words | the 68k version's word graph in three byte planes, no list crossing a 256-byte page |
| Leaves | `lv8`, 31,464 bytes |
| Rated players | the consoles' `.wk` table, unchanged |
| Search | the 5150's: by starting square, best bound first, with a table of beginnings; in ca65 assembly |
| Everything cold | common/'s C through llvm-mos `-Oz` |
| Screen | the whole background is a bitmap of 960 tiles in CHR RAM, palette per 8x8 tile. Play: board of 12 px squares. Review and simulation: board of 8 px squares and a wide table |
| Tests | robot on `n5.c` (fastnes extended to MMC5); second opinion from Mesen's core without a window |

Pictures: `shots/play-dark.png`, `play-light.png`, `study-dark.png`. They are real MMC5 programs (`shots/*.nes`) run in Mesen; `n5.c` gives the same 61,440 pixels for all four screens tried.

## 2. Cartridge

Needed for CSW24: words 540,672 + leaves 32 KB + rated players 256 KB + about 100 KB of code. So 512 KB is not enough. The search wants 32 KB of RAM and the screen 16 KB more.

| | program ROM | RAM | verdict |
|---|---|---|---|
| **MMC5** | 1 MB, 8 KB windows | 64 KB is safe (128 on some) | chosen: size, RAM, palette per 8x8 tile, multiplier |
| **Rainbow** | 8 MB | 32 to 256 KB | made today, same tile attributes; no multiplier found; only newer emulators |
| MMC3 | 512 KB (2 MB on EverDrive) | 8 KB | too little RAM |
| MMC1, FME-7 | 512 KB | 8 to 32 KB | too small for CSW24 |
| UNROM-512 | 512 KB, 16 KB windows | none, saves to flash | too small, no RAM |

* **MMC5 on hardware:** EverDrive N8 Pro. Its FPGA source has 1 MB program, 128 KB RAM, extended attributes, the multiplier, and CHR RAM. No newly made MMC5 board was found; old MMC5 cartridges had CHR ROM.
* **64 KB of RAM, not 128:** puNES and tetanes stop at 64.
* **CHR RAM with extended attributes** works in Mesen and is in the N8 Pro's source. puNES, tetanes and other flash carts: not checked. puNES's source names CHR ROM at that place, so expect trouble there.
* **Both lexica in one cartridge** do not fit 1 MB with rated players (598 KB merged words + 63 + 384). They fit 2 MB, so Rainbow only.
* Every mapper write goes through macros in `map.inc` (section 6), so that Rainbow is one more include file. There the multiplier becomes a table of squares.

Header bytes: `4E 45 53 1A 40 00 52 08 00 00 A0 09 00 00 00 00`.

## 3. Words, leaves, rated players

`tools/mkdawgn.cpp` then `tools/mknw.py` make the `.nw`. Both lexica were read back: every word is there.

| | arcs | regions | planes | bytes |
|---|---|---|---|---|
| NWL23 | 125,130 | 2 | 16 banks each | 393,216 |
| CSW24 | 178,921 | 3 | 22 banks each | 540,672 |

* Letter byte: bits 0-4 letter, `$20` a word ends here, `$40` the child is in the next region (after the last comes the first), `$80` last of its list.
* The other two planes hold the child's low and high byte at the same offset, `P` banks and `2P` banks further on (`P` = 16 or 22). Child 0: none.
* Node = region and 16-bit address. Bank = region * 8 + (high >> 5), page = high & 31, offset = low. A list never leaves its page, so `Y` alone walks it.
* `lv8` leaves cost 0.026 points a turn against the full table (the 5150's measurement).

## 4. Search

`proto/walk/k.s` is the walk (912 bytes with the scoring). In every start of 100 CSW24 games it was run on `n5.c` beside the C: **136,513 starts, the same best value each time.**

Each square holds its state in small arrays, no recursion. The scan loop is in zero page and patches itself, 17 cycles an arc by the manual:

    scan: ldx page,y / lda T,x / and #avail / bne hit / iny / bne scan

`T`, made each turn, turns an arc byte into the rack's tiles it could be, and `$80` at the end of a list.

**Measured, CSW24, 100 games, the walk alone, seconds on an NTSC NES (1.79 MHz):**

| | turns | mean | 90% | 99% | worst | best play found, mean | after 20 s |
|---|---|---|---|---|---|---|---|
| no blank | 1,876 | 0.37 | 0.7 | 1.1 | 1.9 | 0.20 | never |
| one blank | 320 | 4.7 | 10 | 26 | 42 | 3.1 | 4 turns |
| two blanks (12 letters tried) | 18 | 21 | 53 | 85 | 85 | 14 | 4 turns |

102 of these turns are plays on an empty board. They did not go through the timed walk and count as 0, so the means are a little low. Cycles an arc, everything included: 85 without a blank, 107 with one.

**Not in it:** the leaves, crosses, bounds and the table of beginnings. The 5150 needs 0.7 s for the first three, and an arc takes it as long as the NES (10 against 9.5 microseconds). So, as an **estimate** for whole turns:

| | mean | worst |
|---|---|---|
| no blank | 1.2 s | 3 s |
| one blank | 7 to 8 s | stopped at 20 s |
| two blanks | 15 s | stopped at 20 s |

* **A time limit inside the walk is required**: 20 s, less when the clock is low. On the 5150 a much earlier stop, at 100,000 arcs (about 6 s here), changed 78 of 11,472 turns; its DESIGN.md gives the price as 0.09 points a turn.
* Two blanks: try the 12 likeliest letters.
* A side's whole game was about 31 s on the 5150. Allow a minute here (estimate): 5 minutes are enough.
* **Simulation:** an iteration is several searches, so several seconds. It runs only where the player waits for it: SELECT in the review, few plays, "SIMMING." and the count of iters shown. The computer does not simulate on its turn. Endgame search as on the 5150, with a time limit.
* PAL: 7% slower; clocks count 50 frames there.

## 5. Compiler

common/ compiled file by file, bytes of code:

| | llvm-mos -Oz | cc65 -Oirs | SDCC |
|---|---|---|---|
| engine, game, app, panel, review, sim, nerf, hint | about 65,000 | app and panel do not compile | about 58,000 |
| test of 8 turns against the host | **same result** | crashes; `-O` plays wrongly | not run |

llvm-mos it is. It has no MMC5 target: ENGINE writes linker script and start code. `-O2` is a quarter larger and 10% faster; not worth it.

Assembly in ca65 syntax does not link with llvm-mos. So `engine.s` is assembled by ca65 at fixed addresses into its own banks, and its symbol file becomes a linker script of absolute names. Its entry points take their arguments in zero page.

## 6. Memory map

**Processor**

| | |
|---|---|
| `$0000-$001F` | llvm-mos's registers |
| `$0020-$008F` | engine: walk and scan loop (shared scratch between calls) |
| `$0090-$00AF` | interrupt and screen |
| `$00B0-$00FF` | llvm-mos, for the compiler to place variables |
| `$0100-$017F` | engine arrays while a search runs. `$0180-$01FF` stack |
| `$0200-$02FF` | C's soft stack |
| `$0300-$07FF` | engine tables of a turn; free for the screen between searches |
| `$5C00-$5FBF` | palette and tile bank of each cell |
| `$6000-$7FFF` | RAM window |
| `$8000-$9FFF` | window: letters / code of C, first half |
| `$A000-$BFFF` | window: children / code of C, second half |
| `$C000-$DFFF` | window: engine code / tables and fonts for C |
| `$E000-$FFFF` | bank 127, always: start, interrupt, bank calls, drawing primitives |

The prototype puts its zero page at `$00-$1D` and `$40-$4F`: move it.

**Battery RAM, 8 banks**

| | |
|---|---|
| 0 | the normal one: C's data (game, app, review); sprites' copy at `$7F00` |
| 1 | C's data of sim and nerf |
| 2-4 | table of beginnings: 2,700 entries of 7 bytes, one array a byte |
| 5 | engine: crosses, leaves of the rack, bounds. Last 2 KB: the save |
| 6-7 | the screen's shadow, 15,360 bytes; then palettes' and dirty cells' lists |

The save is settings and an unfinished game, written twice with a number and a checksum, so that switching off in the middle leaves one good copy. Never trust RAM without it.

**ROM banks (8 KB)**

| | NWL23 | CSW24 |
|---|---|---|
| words | 0-47 | 0-65 |
| leaves | 48-51 | 66-69 |
| rated players | 52-67 | 70-101 |
| code, fonts, tables | 68-126 | 102-126 |
| fixed | 127 | 127 |

CSW24 has 25 banks (200 KB) for code; about 80 KB of C and 16 KB of assembly are expected.

**map.inc**: `RAMB n` ($5113), `WIN8 n`, `WINA n`, `WINC n` ($5114-$5116, `$80` + bank), `MUL a,b` ($5205/$5206). `RAMB` also keeps the number in `ramb`, which the interrupt puts back. **The interrupt never touches WIN8 to WINC or the multiplier.**

C in groups of 16 KB, called across through a stub in bank 127 that saves and sets two windows: A app + hint, B game + review + panel (play), C engine's cold parts + nerf, D sim, E panel (study).

## 7. Screen

**Bitmap.** Cell `k` (0 to 959) shows tile `k & 255` of 4 KB bank `k >> 8`; the nametable holds 0 to 255 over and over. `$5104` = 1. Background never uses more than CHR banks 0 to 3; sprites are bank 4.

So panel.c's pixel drawing works as it is: `g_fill` and `g_bits` write the shadow in RAM banks 6-7 and mark cells.

**The one rule:** a cell has the dark color, the light one, slate, and **one** hue. Four palettes, one a hue:

| value | dark theme | light theme |
|---|---|---|
| 0 grid, ink; dark page | `$0F` | `$0F` |
| 1 tiles' face; text on dark | `$37` | `$20` |
| 2 the hue: TW and blanks / DW / TL / DL | `$16 $25 $12 $2C` | `$16 $35 $11 $2C` |
| 3 empty squares; quiet text on dark; light page | `$00` | `$10` |

12 px squares and 8 px cells do not line up, so two hues meet in 3 cells of the sample. The hue with more pixels stays, the other's corner turns slate (it can be seen at A1, M9, I13). In the light theme quiet text is TL's blue.

**Play** (`shots/play-*.png`): squares of 11 px and a grid line, board at (16,16) to (195,195). Letters are `fonttile` narrowed to 5 px, points beside them. Coordinates 1 px clear of the board. Panel x 199 to 247, 12 letters of 4 px, and panel.c's narrow form, as on the Game Boy. Below: the play being laid at y 199, rack y 208 to 223, hints from x 140. All between y 8 and 226.

**Study** (`shots/study-dark.png`): one cell a square, letters 5 x 5 without points; table from x 144, 26 letters: PLAY, PTS, WIN%, EQ, coordinates in one column. panel.c compiled a second time with WIDE 1 and other names.
The plays and numbers in the study picture are filler; board and rack are of a real game.

Weighed: 16 px squares leave no room for a panel and need scrolling. 8 px only leaves no room for points and labels. 12 px shows everything at once.

**Still wrong in the pictures, for SCREEN to do:**
* the Q needs a tail below the line, in the board's font and the rack's;
* the last play's amber is 8 px of 11 wide (one sprite a tile). The hardware shows 8 sprites a line, so 7 tiles leave one for the cursor. Give the cursor the first sprites; try an amber bar under the letters too;
* narrow letters N, W and M in the 4 px font are weak;
* history must say "ex FOO"; long words go on two lines, never cut.

**Uploading** (estimates): the interrupt has 2,273 cycles, 513 for sprites, about 170 a cell: 8 cells a frame. A tile laid takes 1 frame, the panel about a third of a second. A whole new screen: rendering off, about 6 frames.
`$5C00` accepts data in mode 1 only while the picture is drawn. So with the picture off, or in the interrupt: `$5104` = 2, write, `$5104` = 1. Tested only with the picture off.

## 8. Calls

C to engine (`nes_engine.h`; names of common/engine.h stay for the C side):

| | |
|---|---|
| `generate()` | C stub: `RAMB 5`, `WINC` engine, `jsr e_gen`; result in `top[]` as in common/ |
| `e_cross(line)` | crosses of the lines a play touched |
| `e_leaves()` | 128 values for the rack |
| `e_check(word)` | is it a word |
| `e_limit` | frames until the walk stops; 0: never |
| `e_poll` | called by the walk at each starting square; the pads' new presses are in `newpad` |

Game to screen: the `v_*` functions of common/app.h, unchanged. Below them, in bank 127, by SCREEN:

| | |
|---|---|
| `g_fill(x,y,w,h,c)`, `g_bits(x,y,bits,h,c)` | shadow and dirty cells. `c` is a T_ or C_ color, turned into value and hue by a table |
| `g_flush()` | waits until all is on the screen |
| `g_off()`, `g_on()` | rendering off for a whole new screen |
| `spr(n,x,y,tile,pal)` | sprites' copy |
| `nmi` | frames, clocks, pads, sprites, dirty cells |
| `sv_load`, `sv_save` | the save |

## 9. Two agents at once

Each writes only in its own directory. Shared, already fixed here: `map.inc`, the memory map, section 8. A change to them goes to the other first.

**ENGINE** (`magpie-nes/engine/`): makes `.nw`, packs the ROM; `map.inc`, linker script, start code, bank calls; the walk from `proto/walk/k.s`; then beginnings, bounds, crosses, leaves in assembly; the time limit; nerf, sim and endgame. Tests: each routine against the C on `n5.c`; whole games against the host.
First goal: a ROM without a picture that plays a game against itself, the same plays as the host.

**SCREEN** (`magpie-nes/screen/`): bank 127's drawing and interrupt; board, rack, panel, hints in both sizes and themes; fonts; pads; saves. Works from `proto/screen/demo.s` with positions of samplepos and a stub engine that plays the first word it finds.
First goal: play view, menu and study view from common/app.c on the stub.

Then together: app.c on the real engine, robot games, clocks, saves.

## 10. Changes to copies of common/ (not made)

* panel.c: a second build with other names; the measures in a `screen.h` of this machine.
* sim.c: cc65 only; llvm-mos needs nothing.
* engine.c: search, crosses and leaves replaced; GADDAG lookups replaced by the word graph.
* platform.h: as the Game Boy's to begin with (SLOW, LOWTIME), LEAVES for `lv8`.
* Check that rack order (A TO Z is the default) and 5, 10, 25 minutes come through from app.c.

## 11. Tests

* **`tools/n5.c`**: fastnes with MMC5's banks, RAM, CHR RAM, attributes, multiplier. `nes_pic` draws from the state at the end of a frame, so nothing changed in mid-frame shows. No scanline interrupt: do not use one. `nes_bench` runs one routine and gives its cycles.
* **Mesen**: `tools/mesen.sh` builds the core from tools-dl/nes-mesen2, `tools/nx.cpp` is the program: frames, buttons, picture. 330 frames a second here. Buttons were not tried yet, and reading RAM for the robot is to be written.
* The robot of common/tools needs `read`, `write`, `press`, `frames`, `pic` for `n5.c`, and the symbol file of the link.
* The scripts here still name `/private/tmp/claude-501/nes`, where the word files and the built Mesen are.
* fceux on this machine does not start (a library is missing). tetanes and puNES were read, not built.

## 12. Not done

No real hardware. Whole turns are estimated, only the walk is timed, and only with CSW24. Rated play, endgame and simulation were not timed. Rainbow was read about, not tried. The save, the pads and the interrupt's uploads exist only on paper. Whether the zero page left to llvm-mos is enough is not known: the test build had all of it.

**Settled: the layout as built is in `play/PLAY.md`. What follows is how it stood before.**

## MUST BE SETTLED BEFORE ENGINE AND SCREEN ARE JOINED (found by the cross-check, 24 December, 20:32)
* **RAM bank 5 is used twice.** The engine keeps its search tables there from $6000 to $777F (`engine/src/eng.inc`); `screen/keep.c` puts its two copies of the game at $6000 and $7000 of the same bank. The first search after a save destroys both. Two copies need about 5.5 KB, not the 2 KB allowed above. Move one of them, write the new map into section 5, and test: save, search, power off, load.
* Common faults that come along with common/: the summary after the review shows `@` for letters on the board (the board is not put back to the last position before it is drawn); long words are cut in lists. Being fixed in common/ now; do not copy the old code.
* A search must be able to stop with the best play so far (the 5150 does it from the timer interrupt, with no test in the loop: `magpie-dos/pc5150/DESIGN.md`).
* Points on tiles: at least one pixel of the tile's color between figure and edge. The wording is DRAW FOR FIRST, or DRAW TILES in ten letters.
