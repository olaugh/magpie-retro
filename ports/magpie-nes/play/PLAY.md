# The whole game

`release.sh` copies `common/` to `build/common`, then builds both ROMs **and** the robot from that copy. Use it rather than `build.py` alone: a ROM and a robot built from `common/` at different times disagree about simulations.

## RAM banks (8 KB each, all on the battery)

| Bank | |
|---|---|
| 0 | `$6000-$67FF` the engine's fixed places; `$6800-$7DFF` C's variables; `$7E00` the interrupt's lists and sprites |
| 1 | `$6000` best plays, `$7D00` marks of whole simulations, `$7E00` two copies of the clocks |
| 2 | `$6000` two copies of settings and game, `$75A4` simulations |
| 3-4 | table of beginnings (`TABN=2`); last 2 KB: the board put aside |
| 5 | the engine |
| 6-7 | the screen's shadow |

In bank 0, `$6752-$677F` holds `words` and `ck`. `$67B0-$67F5` belongs to the interrupt: `rowfrom`, MAGPIE's clock, buttons not yet read, and saved zero page.

ROM banks: 0-65 words, then leaves and rated words; 106 app, 108 view, 110 review, 116 constants, 118 engine in C, 120 simulation, 123-125 engine in assembly, 127 fixed.

The engine uses all of zero page except `$90-$A7` during a search, and `$0100-$0188` and `$0300-$07FF`. C's stack goes down from `$0300`. `bk_copy` uses `$0700` between searches.

## Tests

| | |
|---|---|
| `many.sh DICT FROM TO` | robot games through the pad, one a seed. Level is seed % 5, odd seeds are timed. `CLOCK=1` 5 minutes, 2 is 10, 3 is 25; `LOW=n` leaves MAGPIE n seconds from the first turn; `JUDGE=n` simulates every turn n times |
| `savetest.sh CUTS SEED` | power cuts while the game, best plays and simulations are written |
| `test/mesen.py` | 13 scenes on Mesen's core and on n5.c, all points compared |
| `test/mkram.py` | battery RAM with a position of the sample game |
| `test/decay.py ROM` | Mesen's core with and without fading sprite memory, every frame compared |
| `test/hz.sh`, `test/hz1.sh` | starts from a random state, PAL and NTSC: which rate is found |
| `go.sh`, `pics.sh` | pictures |

`test/decay.py`, `test/hz.sh` and `test/mesen.py` need Mesen's core, built outside this directory (`/private/tmp/claude-501/nes/mesen`, and `check/m` for the first two; sources in `../tools/nx.cpp`, `mr.cpp`).

The last run, `run6/`: 22 whole games, 11 in each lexicon, four of them with 5-minute clocks: every play, score, grade and simulation as on the desktop.

Quick presses are kept while the game draws, one deep: the robot must wait until a press has been seen (`press` in `test/robot.c`).

## Known

- Eight sprites a line. With seven lit tiles in the cursor's row, the cursor on an empty square is the arrow alone, and on a lit tile that tile's light goes. What can still be missing:
  - the light on a tile of the last play that seven tiles are laid through, while the cursor is on the board, and the red of a blank's zero there, which is then black
  - the right side of the cursor on a blank or an unlit tile of such a row
  - a corner of 3 points between two premium squares
  - two lines of a light under the cursor's row
- START PLAY opens the menu with PLAY chosen; START or A again plays. The words are those of the other consoles.
- MAGPIE's longest turns are untimed endgames and turns with one tile in the bag, both limited to 60 s; with what is around the search, 63 s were seen.
- With 4 seconds for a whole game MAGPIE loses on time, and with 12 it can.
