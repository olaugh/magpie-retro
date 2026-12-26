# MAGPIE for the GameCube: decisions and measurements

Every number says what it is: **measured** (in the emulator, by the console's own clock), **with waits** (the same with this project's own model of
caches and memory), **documents** (Dolphin's sources, libogc2) or **estimated**. No real console was used.

## Toolchain
- LLVM's clang for 32-bit PowerPC (`-mcpu=750`) and ld.lld. Start code, C library, disc loader (`gc/loader.c`), disc and program tools
  (`tools/mkdol.py`, `tools/mkdisc.py`) are this project's own. No library of the console is linked. Hardware facts are from Dolphin's sources and
  libogc2 (zlib licence), which was read, not copied, but for the tables of picture timings and memory card latencies.
- The solvers' methods are native MAGPIE's (`src/impl/endgame.c`, `peg.c`, GPL-3); the code in `engine/eg.c` and `engine/peg.c` is this port's own.

## The emulator
Dolphin (GPL-2.0-or-later) from GitHub, a copy with the small changes of `tools/emu/edit.py`: `gcemu` has no window, takes buttons from a script and gives
pictures, memory and text; `gcplay` is the window.
- Its processor time is a fixed number of cycles for each instruction. It counts **no** cache misses, no waits for memory and no second instruction in the
  same cycle. `gcemu -c` therefore has an own model (`tools/emu/cost.h`): both 32 KB caches, the 256 KB second one, branch prediction, pairs of instructions; the
  waits are assumptions (9 cycles for the second cache, 70 for memory).
- In that model the engine takes 1.095 cycles an instruction, about 10% more time than Dolphin counts. **All times below that are not marked are Dolphin's
  and so are estimates that may be 10 to 30% too short.** Waits of 50 and 100 cycles instead of 70 change little, for the engine's data fit the second cache well.
- The drawing chip's time is Dolphin's rough count.
- The recompiler runs the console 40 times as fast as it is, so matches were played by the console's program itself, on the console's clock, and not on the Mac with converted budgets.
- A card in Dolphin writes in no time; the copy waits 30 ms for a sector to be erased and 1.5 ms for 128 bytes (assumed), so that a power cut can hit the middle.
- Dolphin looks only at samples of a texture to see whether it changed; small texts then stay old. Both programs switch that off.

## Memory (measured, 24 MB)

| | KB |
|---|---|
| program, its data and tables | 2111 |
| the endgame's table of positions | 4096 |
| its lists of plays | 4096 |
| heat maps, 32 turns at 77 KB | 2470 |
| pictures for the television, 3 | 1800 |
| flat picture, picture of four times the dots made small, shadows, tile faces | 2830 |
| words: NWL23 995, CSW24 | 1234 |
| free with CSW24 | 4915 |

The word graph is the PlayStation port's forward one, complete for both lists. Native's KWG with the GADDAG (4.7 and 6.0 MB) would fit; it was not
tried, because the search with the small graph is fast enough. One list is loaded at a time. The 16 MB of auxiliary memory are not used.

## Speed of the engine (NWL23, with waits; in brackets by Dolphin's count)

| | |
|---|---|
| best play, no blank | 0.51 ms (0.59) |
| one blank | 2.9 ms (2.5) |
| two blanks | 36 ms (30), worst 87 |
| a sample of the simulation, 2 plies | 3.1 ms (2.8) |
| 4 plies | 3.9 ms (4.4) |
| reading the words from the disc | 0.54 s, CSW24 0.65 s |

The engine finds the same on the Mac and on the console (`tools/same.sh`: racks, best plays, lists, both simulations, endgames): 338 lines from two games with NWL23, 282 with CSW24, no difference.
CSW24 by Dolphin's count: 0.67, 3.4 and 20 ms (only 9 racks with two blanks), a sample 3.8 ms at 2 plies.

## The opponent (`engine/brain.c`)

| tiles in the bag | method |
|---|---|
| 2 or more | simulation of the 15 best static plays, 2 plies, with the shared utility, bag cycling and best-arm rules; it ends early when the best play is 3.5 standard errors ahead of all others |
| 1 | pre-endgame solver |
| 0 | endgame solver |

A play is always ready: the best static one, then whatever the method has in front. All methods look at the clock every few positions and while they make lists of plays; the worst overrun in 1000
pre-endgames of 3 to 60 s, with one and two tiles, was 80 ms.

### The clock
What is left, less 3 seconds and 2%, is divided into parts: a simulated turn gets 2, the pre-endgame 5, an endgame 3. A game goes on for about 9 tiles of the bag a round; the parts of the turns to come stay put aside
whatever this turn does. So there is no fixed limit for a turn, time that a turn does not need goes to the later ones, and the clock cannot run out by thinking. Without clocks a turn gets 20 seconds.
START while it thinks: PLAY NOW. Its clock stands still while the person is in that menu.

Measured on the console's own clock in the emulator, CSW24, full power on both sides, 16 games each (8 different ones, for both sides play alike), and 16 games of 2 against 4 plies with NWL23 at 5 minutes. **None lost on time.**

| clock | used a side, mean | most | a simulated turn | the pre-endgame |
|---|---|---|---|---|
| 5 minutes | 3:37 | 4:13 | 18 s | 56 to 70 s |
| 10 minutes | 6:51 | 8:27 | 36 s | 110 to 166 s |
| 25 minutes | 16:13 | 21:38 | 89 s | 4 to 6 minutes |

With 25 minutes MAGPIE can thus think for 6 minutes, once in the matches 9, over a single pre-endgame. That follows from having no fixed limit for a turn; PLAY NOW ends it.

### The endgame (`engine/eg.c`)
Negamax with alpha-beta, deeper and deeper (1, 2, 4, 6 .. plies) in a narrow window around the last value; a table of positions; the plays of each line of the board kept as long as its squares and letters stay the
same; at the end of each line of play both sides take the most points, to the end; native's bound for plays that the other side answers by going out. The value is exact when a depth reached the end everywhere.

Against native MAGPIE's exact values, positions with an empty bag from games of the engine, 120 for each list, time by the console's clock. Best play: worth as much as native's. Points lost: mean, the plays' worth worked out
by the Mac without a time limit.

| time | NWL23 solved | best play | points lost | CSW24 solved | best play | points lost |
|---|---|---|---|---|---|---|
| 0.1 s | 28% | 59% | 5.92 | 19% | 66% | 4.78 |
| 0.3 s | 52% | 84% | 2.28 | 34% | 73% | 3.70 |
| 1 s | 65% | 90% | 1.08 | 51% | 93% | 0.63 |
| 3 s | 72% | 93% | 0.61 | 57% | 95% | 0.45 |
| 10 s | 77% | 94% | 0.37 | 65% | 97% | 0.39 |
| 30 s | 80% | 98% | 0.08 | 72% | 98% | 0.34 |

Whatever it calls solved had native's value, without exception. Up to 3 of the chosen plays a row were valued by the Mac without a proof. The largest loss at 30 s was 5 points with NWL23 and 30 with CSW24.

Table: with 30 seconds and CSW24, 80 of 120 were solved with 32 KB, 82 with 1 MB, 85 with 4 MB, 86 with 8 MB. So 4 MB, and 4 MB for the lists. In a game most endgames are easier than these: in the 200 games of the strength match (NWL23, 25 minutes) 258 of 277 were solved.

### The pre-endgame (`engine/peg.c`)
One tile in the bag, eight possible ones. All plays are first tried against every case with both sides taking the most points; then the best 24, 12, 8 .. are searched deeper and deeper, asking only who wins. The play in front is always
looked at first (`leader`): when time runs out nothing is in front only because it has not been looked at. If who wins is known, the points decide.

Against native's own pre-endgame (60 seconds on this Mac for each position; a play that it had not looked at as deeply was solved again together with its best one). Share of the winning chances that the chosen play gives away, in percent of the cases, 100 positions each:

| | NWL23 | as good as native's | CSW24 | as good |
|---|---|---|---|---|
| best static play | 5.12 +- 1.42 | 83% | 5.50 +- 1.43 | 81% |
| 1 s | 3.25 +- 1.09 | 86% | 2.31 +- 0.91 | 90% |
| 3 s | 1.38 +- 0.59 | 93% | 0.38 +- 0.20 | 96% |
| 10 s | 1.06 +- 0.57 | 96% | 0.44 +- 0.22 | 96% |
| 30 s | 0.50 +- 0.39 | 98% | 0.19 +- 0.34 | 96% |
| simulation, 10 s | 1.62 +- 0.71 | 93% | | |

(The rows for 1 s are from before `leader`. CSW24's error at 30 s is larger because native had not finished some positions and a play was better than its own.)

**Two tiles**: up to 36 cases. It does not pay, so the simulation plays there. 100 positions, NWL23, only 33 of which native itself finished in 40 seconds, so these numbers are rough:

| | percent given away |
|---|---|
| best static play | 4.79 +- 1.28 |
| solver, 3, 10, 30, 60 s | 3.3 +- 1.1, 3.2 +- 1.1, 2.3 +- 0.7, 3.4 +- 1.1 |
| simulation, 3, 10, 30 s | 3.0 +- 1.1, 3.0 +- 1.1, 3.0 +- 1.1 |

### Two plies or four
160 games in pairs, NWL23, 25 minutes for each side, both with the solvers, equal time: 2 plies win 49.7% +- 3.7, +7.5 +- 6.6 points a game. No difference shows, so it stays at 2. A difference of up to about 7% either way could hide in this.

### How strong it is
Full power against the static best play with the short greedy endgame (MAGPIE on the other consoles), pairs of games with the same bags, each side beginning once:

| | games | full power wins | points a game |
|---|---|---|---|
| NWL23, 25 minutes | 200 | 58.5% +- 3.6 | +8.9 +- 5.7 |
| CSW24, 10 minutes | 200 | 50.0% +- 3.0 | -7.5 +- 6.1 |
| CSW24, 10 minutes, new bags | 400 | 58.9% +- 2.3 | +13.3 +- 4.4 |
| NWL23, 10 minutes, new bags | 400 | 58.2% +- 2.4 | +8.0 +- 4.5 |
| **CSW24, both matches** | 600 | 55.9% +- 1.8 | +6.4 +- 3.6 |
| **all four** | 1200 | 57.1% +- 1.4 | +7.3 +- 2.5 |

One standard error, from the pairs. These are all the matches of this kind that were played to their end, none is left out. The second CSW24 match shows no gain at all; because of it, the simulation was held against native MAGPIE's
(below; no fault), and the two matches of 400 were added, their size fixed before they began. So the four together are the fair figure, not the last two alone. The first match was looked at after 126 games (50.8% then) and went on as planned.
The advantage is certain; how large it is, only within some 3% either way. CSW24 at 25 minutes was not played.
The matches ran on the Mac on a scaled clock (`tools/hostmatch.sh`): its processor time counts 20 times for the simulation and 28 times for the solvers. Both numbers come from the same work on both machines:
249 iterations a second on this clock, 264 on the console's in the same games; the same endgames.
How much of it comes from the simulation, the pre-endgame and the endgame was not measured in matches.

**Is the simulation right?** `tools/simval.py`: 30 positions with 60, 30 and 12 tiles in the bag, 386 plays. Our winning chance less native MAGPIE's (60000 iterations): 0.02 +- 0.05, scattering by 0.96 at 1500 samples a play; points 0.56 +- 0.07 higher.
By native's count our choice loses 0.10% +- 0.06 of winning chances a turn, the best static play 0.93% +- 0.38. CSW24, 30 other positions, 373 plays: 0.10 +- 0.04 (scatter 0.84); lost 0.03% +- 0.02, static 0.98% +- 0.43.

## Screen (`gc/t3.c`, `gc/video_gc.c`, `gc/gx.c`)
- The panel and a flat board of 600 x 440 dots are drawn by the processor with the other ports' tiles and fonts, a byte a dot, and handed over as a texture. Tiles, rack and shadows are models with light and depth buffer over it.
- The view is a slanting one without a vanishing point: each model has its own matrix that says where a dot of its face lies on the screen. A resting tile has its letter dot for dot, as sharp as in the flat picture, and shows its sides as if the
  eye hung over the board.
- Smooth edges: the picture is drawn with four times the dots in four pieces, and the chip's copier makes one of each four. What lies dot for dot stays as it is. The chip's own smoothing would leave 16 bits a dot for color and depth.
- Two soft shadows: one close to the tile, one wide, both drawn into small pictures by the copier and laid over the board. Tiles in the air cast their own, wider and weaker the higher they are.
- The squares lie a little deeper than the lines; the lamp is at the upper left.
- When MAGPIE's tiles land the camera goes toward them and back, 0.6 seconds, 2% nearer at most (OPTIONS, CAMERA STILL).
- 30 pictures a second while something moves, by Dolphin's count of the drawing chip's time (33 ms); the processor's part is 0.3 ms. Nothing is drawn while nothing changes.
- PICTURE STEADY: the copier mixes neighbouring lines, against the flicker of half pictures. TILES AND RACK FLAT: only the flat picture.
- While MAGPIE thinks, a line says what it is doing and a bar how much of its time is gone, four times a second; SHOW THOUGHTS ON names the play in front and its winning chances.

## Controls (`gc/in_gc.c`)
The pads are asked by the serial chip twice a field; an interrupt keeps every change, so nothing is missed while the engine works. A stick counts as a direction from 45 of about 100 until it is back under 30; L and R count when pressed
most of the way. The seven tiles with R held are C stick left, up, down, right, B, A, X: the thumb goes from left to right as the tiles lie.

## Saves (`gc/card.c`, `shared/files.c`)
- One file of 5 blocks, as the console's card manager knows files, with a name and a picture. Settings and game are one record, the review's simulations another; each has two sectors, the older one is written and read back, and a number and
  a sum say which holds. The card's directory and table of blocks are written only when the file is made, by the card's own rule of two copies.
- A new file is written before the table, the table before the directory: if the power goes in between, no other file is touched.
- Cards that are not formatted, damaged, full, or of an odd kind are left as they are, and the title says why.
- Real cards must be unlocked with a program for the sound processor whose origin is doubtful (README.md); it is left out.
- `tools/savetest.sh`: 25 checks, none failed: power off; the newer copy damaged, both damaged; no card; a full, an unformatted, a damaged and a half damaged one; somebody else's game untouched; 40 power cuts while the game was written, 8 of them in the middle of a copy, and 20 while the file was made: nothing lost.

## Tests by the robot
`tools/robot.sh` plays whole games with the buttons only, looks at pages, menus and the review; then `tools/checkgame.py` checks every play apart from the console's code: the rack, the squares, every word in native MAGPIE's plain word lists, the
score, the totals; and the engine on the Mac must find the same best play wherever the robot asked for one.

42 games, 1049 plays, both lists, all seven levels, without clocks and with 5, 10 and 25 minutes, watched and played, dark, light and flat: 0 BAD, no game late, no text cut. 395 plays were compared with the best play that the Mac finds, no difference. MAGPIE's own simulated and solved plays are
checked for the rules, words and scores only: they depend on the clock, so the Mac cannot repeat them. Two early runs stopped with BAD, stuck: the robot counted MAGPIE's minutes of thinking as its own; the same games with the robot corrected went to the end.
The robot plays without a memory card; `tools/savetest.sh` is for that.

## For a Wii later
Its processor and drawing chip are the same with other clocks, and it runs programs of this kind; what would have to change is in few places: `gc/sys.c` (the clocks 40500 and 675000, the disc, the pads), `gc/loader.c` with `tools/mkdisc.py`, and `gc/card.c`. The rest asks
for nothing but `gc/hw.h`. Nothing was built.

## Not known
- Everything about a real console. The waits for memory, the drawing chip's real time, real televisions and cards.
- PAL (50 lines) and component pictures are written after libogc2's tables and not tested on anything.
