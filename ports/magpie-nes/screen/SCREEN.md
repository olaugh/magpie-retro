# The NES screen

Everything that draws and reads the pads. `python3 -I build.py [NWL23|CSW24]` makes `build/demo.nes`; a finished copy and the pictures are in `shots/` (`G-` dark, `H-` light, `-tv` as a television shows it).

The demo is the real app, panels, game, review and simulation of `common/`, on a stand-in engine: the C engine with a graph of 749 words. SELECT on the title goes from position 1 to 2, 3 and the whole game, reviewed; START goes on with it.

**It is not the finished cartridge.** It knows 749 words, plays accordingly, and says nothing about the strength or speed of the real one. The best plays, grades and first simulations in the scenes were made on the Mac with the whole CSW24.

## Layout

| | playing | looking back |
|---|---|---|
| board | squares of 11 points and a line, from (16, 20) | one cell of 8 a square, from (16, 24), no points |
| panel | x 200 to 248 | x 144 to 248: PLAY, PTS, WIN%, EQ |
| message | y 202 | the same |
| rack | (16, 211), tiles of 16, letters 8 x 13 | the same |
| hints | x 144 and 198, y 212 and 221 | the same |

- The panel's words begin 4 points right of the board, the message 2 below it. Bands reach 2 points past their words on each side.
- Writing lies within x 7 to 248 and y 11 to 227 of 256 x 240 (measured).
- A word too long for its line takes two; none is cut.
- Light theme: quiet words are dark blue (`$01`). `$11`, as in DESIGN.md, could hardly be read in the television picture.

## How it works

- `g_fill`, `g_bits`, `g_tile`, `g_hue` (hw.s) draw in the shadow, RAM banks 6 and 7, and mark cells.
- `scr_step`, once a frame, picks up to 8 marked cells and writes the list for the interrupt. Cells whose sum (a CRC of 8 bits) says they changed go first, those that look the same later, so an error of the sum is put right.
- A panel drawn anew appears all at once. The picture memory holds the screen twice; new cells of the panel go into the copy not shown, and then one byte a cell turns them over, 58 a blank (`scr_whole`, `flips`). Menus in which only the bar moves, the board and the rack change in place.
- `scr_blast` puts up a whole new screen with the picture off: only for a change of theme or between the two layouts.
- While the engine works, `$0300-$07FF` is its own. So all that waits goes up before work starts, and what is drawn meanwhile goes up at once (`flush`).
- The light is 8 x 8 points: a lit tile is drawn one point smaller, so that its frame is even. A cell has one hue. The light on the last play and on tiles being laid, the letters and zeros of blanks and six corners where two colored squares share a cell are sprites.
- `hw.s` leaves `$5127` at 0: the MMC5 takes the first two cells of the top line from that bank. Seen in Mesen, not in n5.c.

## Files

| | |
|---|---|
| `hw.s`, `nes.inc`, `gen_nmi.py` | start, interrupt, pads, bank calls, drawing, upload |
| `view.c`, `panel.c`, `hint.c`, `text.c`, `nes.h` | board, rack, message, cursor, themes; panels; hints; words |
| `keep.c` | battery RAM |
| `fonts.py` | the letters, drawn by hand |
| `build.py`, `demo/` | the demo |
| `test/` | below |

## Memory

| | |
|---|---|
| `$90-$A8` | interrupt and banks |
| `$D0-$F3` | drawing's scratch |
| `$0300-$06BF` | sums, when the engine is idle; `$06D0-$06EF` one cell |
| bank 0, `$7E00-$7FFF` | the interrupt's list, colors, sprites |
| banks 6-7 | shadow; cells' state at `$7C00` (bits: 7 changed, 6 looked the same, 3 its other copy is being made, 2 the copy shown, 0-1 hue) |
| bank 1; 2 | best plays (7,260 bytes); simulations (2,640) and the board put aside |
| bank 5 (demo only; the game has them elsewhere, `play/PLAY.md`) | two copies of settings and game (`$6000`, `$7000`), two of the clocks (`$7E00`) |

Bank 3 (constants in RAM at `$C000`, with C's stack) is a trick of the demo alone.

## Measured

On n5.c, NTSC, unless said otherwise.

| what | result |
|---|---|
| `test/model`: random buttons, every drawing call done again plainly in C, all 61,440 points compared | last build 200,000 frames, 18,074 pictures, 0 wrong points. The build before, alike but for the rack after a review: 500,000 frames, 45,409 pictures (11,021 while the engine worked), 0 wrong |
| `test/read.py`: letters, premium squares, scores, plays and racks read out of 8 pictures, against `samplepos/game.gcg` | 1,830 things, 0 wrong. It does find a wrong position when given one |
| `test/mesen.py`: 11 scenes on Mesen's core and on n5.c | the same 61,440 points in all |
| the interrupt's drawing | done after 2,130 of 2,273 cycles at worst; no write too late |
| `test/save`: the power goes at a random instruction of a save, or after it | 1,300 cuts on the last three builds, 875 within a save: always the new game or the one before |
| the picture off for a new screen | 8 frames (9 once) |

Frames from the button to the first and the last change:

| | |
|---|---|
| cursor | 2 to 5 |
| next tile of the rack | 2 |
| a tile laid | 2 to 13 |
| next line of a menu | 3 to 6 |
| a menu opens | 12 to 26 |
| labels on or off | 7 to 58 |
| theme | 51 to 105 |
| another turn in the review | 26 to 126, much of it the C engine setting up the board |

After the review of 24 December, on the finished game (`play/build`): `model` 160,000 frames in both lexica, 0 wrong points; a panel now changes in one to five blanks instead of growing from the top, and is complete about 5 frames later than before (another turn in the review: 104 to 133 frames).

## Tests

`test/go.sh` SCRIPT runs and takes pictures; `test/gallery.sh [light]` every panel; `test/sums.py` compares sums; `test/prof.c` says where cycles go. `model.c`, `save.c` and `prof.c` are compiled by hand: `cc -O2 -w -o build/model test/model.c`.

## For the other parts

**RAM does not fit.** Best plays, simulations, two copies of the game and the board put aside want 18,500 bytes. DESIGN.md leaves 2 KB of bank 5, and its table of beginnings has banks 2 to 4. Either 128 KB of RAM, if the MMC5 boards aimed at allow it, or a smaller table, or fewer best plays kept.

**C's stack.** The C engine needs up to 340 bytes and ran through page 2 into the processor's stack, which crashed the demo until its stack was moved. The assembly search should need far less; measure it before trusting one page.

**ENGINE's fixed places** (`zsave` and the like in bank 0) and this layout must be put together in one linker script.

**Changes to common/app.c**, made by `build.py` in its copy (these are the demo's; the game's are in `play/build.py`):

- words: RACK A TO Z, VOWELS FIRST, DARK THEME, LIGHT THEME, UNSEEN TILES, INACCURACY, HOLD B TO STOP, ITERS
- after a look at one turn the summary read its words from that turn's board, `N10 JI()O` for `JI(A)O`, and kept that turn's rack. Both are put back. The other consoles share this code and should be checked.

`panel.c`, `hint.c` and `keep.c` replace those of `common/`. `board_stash` moved from sim.c to `keep.c`.

## Known faults, and not done

- More than eight sprites on a line: the last of them is missing. What that can be is in `play/PLAY.md`.
- In a review the rack and board can change up to a second before the panel.
- END GAME, not END THE GAME: the panel is too narrow.
- Never run on a real NES or a flash cartridge. On PAL only the start was tested. The television pictures are computed (outer 8 lines cut, points 8:7, composite signal), not photographed.
- Not joined to the real engine or the whole word lists. The NWL23 demo was built, not tested.
- No sound.
