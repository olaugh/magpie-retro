# MAGPIE for the TurboGrafx-16 / PC Engine

26 December 2026. A whole game on a plain 1 MB HuCard with one dictionary: person against computer, computer against itself, review with grades and simulations. "Measured" is in emulators; **nothing ran on a real console**. README.md says how to build, play and test. The first part is the game, the second the trial of 24 December it stands on.

# The game

## What is left out, and why

| | why |
|---|---|
| Saves, LAST GAME | in, 26 December 2026, allowed by the user. Emulators only; see Saves |
| Heat map | counts for 225 squares have no room beside the simulation in RAM |
| Points on the review's tiles | squares of 11 x 11 there |
| Time penalties as a line in the list of plays | they are in the score only |
| Sound, RUN + SELECT as a reset | not made |

A watched game longer than 35 turns loses the simulations of the turns past the 35th (they share the last place); grades of a person's turns have 30 places, MAGPIE's own, rated on demand, 5.

## Decisions

- **320 points wide**, as the trial recommended; not confirmed on a TV.
- **A search stops after 20 seconds, in an untimed game too.** The trial measured it as nearly free, and without it one tile in the bag took up to 96 s. In a timed game the limit is an eighth of the time left, once that is less. In the last test it cut 1 search of 1,007.
- A blank in a simulation is tried as every letter, as common/ does it. Four letters would take 1 minute a turn instead of 1.5.
- Simulation: 2 plies, 10 iters a play, no time limit; MORE adds as many again; the table is drawn at most once a picture; kept in video RAM and resumable.
- The review grades by equity first, so that the summary is there soon, then simulates turn after turn while nobody presses anything.
- With the bag empty the review searches the endgame, with a bounded number of tries, and grades by that; such a turn is not simulated.
- The gap shown is the simulation's own; the grade weighs it with the loss by equity, so after few iters a large gap can still stand beside a mild grade (pictures/game-simulation.png: 5 iters, -27.2, INACCURACY). It settles as iters are added.
- A gap to the best play is shown only when both plays have samples.
- Styled words that do not fit beside their figures take two lines rather than brackets. Words are set close before they go on two lines.

## How it is made

- `game/`: `app.c` (pad, turns, menus, review), `view.c` (the picture), `game.c` (bag, turns), `judge.c` (grades), `sim.c` (common/'s), `text.c`, `start.s` (reset, interrupt, clock), `build.py`, `fonts2.py`.
- Three groups of C of 32 KB take turns at $4000: log, view, app. Bank 0 at $E000 holds the calls between them, 45 of them. Constants at $C000.
- A search owns the VDC's pointers, so nothing can be drawn during it. The running clock is drawn before as 12 kinds of points, and the interrupt lights them through palettes 3 to 10. All figures that change do so in one blank; before, one a picture, the robot once read 5:99.
- Each row of the panel is drawn again only if its sum changed. One sum of 16 bits took 143 for 163; now there are two.
- Turns are 13 words each, simulations 87 words a turn, both in video RAM (`src/store.c`).

## Sizes, measured

| | used | of |
|---|---|---|
| log / view / app | 32,246 / 21,983 / 8,269 | 32,768 each |
| constants / bank 0 | 3,382 / 3,391 | 7,936 / 8,160 |
| RAM, compiled variables | to $3CAB | $4000: 853 bytes free |
| C's stack | 80 bytes, to $22B0 | 256 |
| processor's stack | to $21BF | $219A: 37 bytes to spare |

log is full to 522 bytes: whatever comes next goes into another group.

## Times, measured

Last test, 56 games, seconds at 7.16 MHz; answers in pictures of 1/60 s, mean and worst:

| | |
|---|---|
| MAGPIE's turn against a person | worst 16.4 s; 20.5 in earlier runs |
| its whole game against a person | worst 37 s; 76 in earlier runs |
| cursor, choosing a tile / I / RUN | 0-1, worst 3 / 3, worst 8 / 7 |
| another turn in the review | about 21-27, worst 39 |
| rating or starting a simulation there | 60-154, worst 423 (7 s) |
| a menu or the summary | 1-19, worst 82 |
| a whole side simulated to 10 iters a play, robot's games | 650 to 2,727 s in this run, 269 to 4,933 in all, 3 and 4 plies among them |

A change of turn in the review takes near half a second; that is felt.

## Tests

All on the final cards, 26 December:

| | result |
|---|---|
| `run.sh 14`: 56 games by the pad, both dictionaries, shipped and owner's version | 0 failures. 1,007 plays of MAGPIE's the same as the C twin's; 2,043 turns graded and 387 simulations with 16,813 samples the same; about 349,000 letters read from the screen; 12 games into overtime |
| `mash.sh`: 36 times 3,000 random presses | 0 failures, 535 games begun |
| `emus.sh`: a whole watched game with its review in ours, Mesen's and Geargrafx's cores, each dictionary | picture, turns and simulations the same, 0 words differ |

The first run of `emus.sh` reported differences: it compared video RAM that the game never writes, which is noise in Mesen. It now compares what the game has written.
In the owner's version the robot reads the board, scores and clocks but not the styled words of the lists; those were only looked at in pictures.

The robot does not judge looks. It read a word that touched its WIN% without noticing; `game/test/gaps.py` now measures that gap over the robot's pictures (at least 7 points where a word and its figures share a line).

## Faults found on the way

- **In the trial, `e_fits` in `src/bank0.s`** lost its direction, so valid words crossing the play were called not words. Mended here.
- Stopping a simulation with I started it again; a menu in the summary left its line behind and the summary then read a turn that was not there. Mended.

# The trial, 24 December

## Problems first

| | problem | answer | |
|---|---|---|---|
| 1 | 8 KB RAM. Engine and stacks take 4.0 KB; with all of common/'s variables about 9.2 KB, before the review's data | What outlives a search is packed into free video RAM: `src/store.c`, works. RAM then about 6,700 of 8,192 bytes; 1,480 are left for the screen, sound and a deeper stack. The game uses it: 1,030 bytes are free | measured |
| 2 | A review simulated to 10 samples a play takes 1.5 minutes a turn, some 17 a game | Simulations stop and go on at will. A blank as its 4 likeliest letters: 1 minute a turn, no worse in the test below. A decision | measured |
| 3 | 320 points wide on composite: a point is half a wave of the color carrier | All figures and coordinates have strokes of two points. The points on tiles still smear, "10" cannot be read there. Wants a real TV | crude model, `tools/tv.c`, `tools/legible.py` |
| 4 | Backup RAM is not on the card; many consoles have none | Play without it; use it politely if it is there. The files pass on the Mac, the access runs in three emulators, on no console yet | see Saves |
| 5 | Both dictionaries need about 1.18 MB | One a card. 2.5 MB with Street Fighter II's mapper is possible, not tried | read |
| 6 | One tile in the bag, searched to the end: 15 s mean, 96 worst | A limit of 20 s a search: 12 mean, 21 worst, next to nothing lost | measured |
| 7 | The C compiler and its assembler take $0000-$0003, $0C00, $1403 for zero page, which is RAM here. Silent, wrong | Ports only through `Plda`, `Psta`, `Pstz` in src/bank0.s, never from C | measured |
| 8 | One sample can take 20 s | The message glows from the interrupt (a color, not the video RAM) and a button stops it within 0.22 s | measured |
| 9 | A whole new picture takes about 1.2 s | Rows and squares that did not change are left alone; see Times | measured |

## Strength

The C twin (`src/search_n.h`, from the NES) is not the desktop engine: its leaves are 1 to 4 tiles in 8 bits, those of 5 and 6 estimated from sums. `host/pos.sh`:

- With the same small leaves in common/'s engine: 9,878 searches, 0 different.
- Against common/'s own leaves, 3,000 games of each dictionary: 5.5% of turns without a blank and 4 to 5% with one get a play worth less, 0.03 to 0.05 points a turn, at most 8.9. About half a point a side and game. All plays legal, all scores right.
- **Two blanks were worse.** As 12 letters they lost 1.9 points a turn, once 115: whole bingos missed. As 20 letters 0.12 (CSW24) and 0.18 (NWL23), at most 13.6, for 8 to 9 s instead of 5. Now 20 (`FEW`).

## Speed

`host/rom.c`: the engine's own ROM, real dictionary through the real banks, every turn against the twin. 150 games of each dictionary to the end, seconds at 7.16 MHz, table of beginnings of 1,280 entries:

| | CSW24 mean / worst | NWL23 mean / worst |
|---|---|---|
| no blank | 0.36 / 1.05 | 0.33 / 0.94 |
| one blank | 2.94 / 14.9 | 2.28 / 12.3 |
| two blanks (21 and 12 turns) | 9.0 / 29.1 | 6.8 / 18.2 |
| one tile in the bag | 14.9 / 65.9 | 14.7 / 75.8 |
| bag empty | 2.9 / 56.0 | 2.4 / 26.4 |
| a side's whole game | 16 / 72 | 15 / 82 |

In 300 other games of each: one tile in the bag up to 96 s, a side's game up to 110. Rated players (levels 1 to 4, 60 games a pairing): no blank 0.5, one blank 3.6 to 4.9 mean, 24 worst; two blanks 8.6 to 13 mean where there were more than 4 turns.

What a limit on each search costs, 80 games of each dictionary (CSW24 / NWL23; loss against the same search without one):

| limit | turns with more in the bag that were cut | their loss, points | one tile in the bag, % of winning | bag empty, points | a side's game, mean / worst |
|---|---|---|---|---|---|
| 2 s | 260 / 172 | 13.4 / 12.3 | 2.3 / 6.5 | 0.8 / 0.6 | 9 / 29 s |
| 5 s | 60 / 35 | 4.1 / 6.2 | 2.0 / 2.2 | 0 | 11 / 43 |
| 10 s | 3 / 4 | 5.7 / 11.0 | 0.7 / 1.0 | 0 | 13 / 43 |
| 20 s | 0 | | 0.7 / 0 | 0 | 14 / 49 |

**So 20 s, not 2**: with it a side's game took 60 s at most in 120 more games of each, safe in 5 minutes. One search in those was cut and lost 19 points. Under a minute on the clock 5 s, under 15 s 2.

The table of beginnings, CSW24, search alone, 198 turns with one blank: 2,560 entries 1.94 s mean, 1,536 2.74, **1,280 3.00**, 1,024 3.27. Without a blank no difference.

### Simulation

10 samples a play as DESKTOP.md asks, the five best and the play made, 2 plies:

| | every letter for a blank | the 4 likeliest |
|---|---|---|
| a sample, no blank on the rack | 1.2 to 1.3 s, worst 20 | 0.9, worst 6 |
| with one there | 2.1 to 3.0 s, worst 23 | 1.2, worst 5 |
| a turn, 60 samples | 91 s, worst 494 | 59 s, worst 163 |
| a side's 11 or 12 turns | about 17 minutes | about 11 |

- `host/fewsim.c`, 302 turns, 10 samples a play against 200: chances off by 2.5 to 2.7% either way; the play that comes out first gives up 0.65% with all letters, 0.57 with four. No difference to be seen at this depth. common/ does not do it, so it is off here.
- 275 simulations of 60 samples compared after every one, 0 different; each broken off half way, another begun over it, brought back from video RAM. 2,748 samples stopped by a button at a random moment, all undone cleanly, at most 0.22 s.
- The table is drawn again after every sample, only the lines that changed. The plays of a sample on the board cost 3 to 5% (2.6 to 3.8 frames a sample).

## Emulators

| | what | speed | |
|---|---|---|---|
| `tools/h6.c` | ours: processor, banks, video RAM, interrupts, pad | 5,500 to 6,200 frames a second | for the robot |
| `tools/px.cpp` | Mesen's core | 450 to 750 | cross-check |
| `tools/gx.cpp` | Geargrafx's core, another family | 600 to 1,100 | cross-check |

- `test/emus.py`: the ROM by itself, 3 games of each dictionary, 256 and 320 wide: the same plays and simulations; times within 0.7%, ours the slower. It counts frames too, for the clock comes round after 9.37 s.
- `test/same.sh`: the show ROM with presses of 2 to 6 frames: every word of the picture and all sums the same in the three.
- A fault of ours found so and repaired: an interrupt just before the blank stopped `h6_frames` for good.
- The waits for video RAM are a rule of thumb in ours.

## Memory

**RAM**, $2000-$3FFF: zero page and stack 512, C's stack 256 (107 used, with the engine's test program only), engine 3,248 = 4,016. Compiled variables: engine's C 384, game 2,785 (60 turns), nerf 94, sim 1,280, app 355, big 40, panel 107, review 107, hint 10, screen 5, store 24, saves 83. With turns and grades out about 6,700 bytes was the estimate; Sizes above has the game's.

**Video RAM**, words, 320 wide, table of 1,280:

| | |
|---|---|
| $0000-$07FF | map 64 x 32; its 928 places that nobody sees hold the turns: 13 words each, 60 need 780 |
| $0800-$4DFF | 40 x 28 cells, one for each place |
| $4E00-$4EFF | sprites' table, if wanted |
| $4F00-$5AFF | simulations: 87 words a turn (6 plays with counts and sums), 35 turns |
| $5B00-$5EFF | the board put aside |
| $5F00-$72FF | table of beginnings |
| $7300-$7FFF | cross sets, lines, starts, lists |

The longest of some 1,500 games had 37 turns, so both sides' reviews fit but for the longest. A sum guards each. More than 26,000 turns put there and read back: 0 different.

RAM on the card, as on Populous, would end the squeeze, but that game is said to fail on the Turbo EverDrive 2.x: not a way out.

**Card**, banks of 8 KB:

| | CSW24 | NWL23 |
|---|---|---|
| words | 66 | 48 |
| leaves | 4 | 4 |
| rated players | 32 | 16 |
| assembly, tables, bank 0 | 5 | 5 |
| C and constants of the whole game, about 72 KB | 10 | 10 |
| free of 128 | 11 | 45 |

Real cards of 1 MB existed (MAME's `hash/pce.xml`: Bomberman '94, Fire Pro Wrestling 3, Parodius and others).

## Screen

`pictures/`: Mesen's picture; `-tv`, 4:3 through the composite model, the mean of two fields; `-field`, a single one, the worst case. `show-CSW24.pce`, `show-NWL23.pce` are the ROMs. Three positions of samplepos; the plays, points and simulation are found on the machine while the picture stands. Board: I next, II light or dark, SELECT the other layout, RUN review. Review: I MORE, SELECT next position. A simulation left goes on when one comes back.

| | 320 x 224 | 256 x 224 |
|---|---|---|
| square | 14 x 13, seen as 12 : 13 | 12 x 12, seen as 13.7 : 12 |
| tile letter | 7 x 10, strokes of two | 5 x 8, strokes of one |
| panel | 96: a play a line | 56: many plays take two |
| of a line's 52.6 us | 44.7 | 47.7 |

- The review is 320 wide in both: squares of 11 x 11 **without points on the tiles (no room)**, a table of 136, one line a play.
- **Figures.** The old ones had a bar in the 0 and strokes of one point: 0 and 8 were the likeliest to be taken for each other. The new: strokes of two, 0 a pointed oval. Least distance between any two figures in the model: 2.8 against 0.7 (`tools/legible.py`).
- The VCE is set to 263 lines, so the carrier is opposite in the next field and the eye gets the mean of both. The first composite pictures showed one field only and were too dark a view.
- Recommended: 320. The points on tiles are its weak place, and "10" on Q and Z; at 256 those are better, the words not.
- Kept to: 2 points of margin at the right; Q's tail under the line; WIN% and EQ; coordinates and words in columns of their own; a long word closer, then with its figures on a second line; the longest words fit a line; 10 on Q and Z whole in both layouts.
- Both fit in what a TV shows by the arithmetic: 7.6% at each side against 4.7. No source found for the true limit.
- Board and panel have a palette each, the message under the board a third. The border is color 256, not 0.
- The search and the picture share the VDC's pointers, which cannot be read back: no drawing in the interrupt during a search, but colors may change. Clocks: between searches, or by sprites.

## Controls

I does it, II goes back, RUN menu or play, SELECT turns the arrow or mixes; RUN + SELECT, the usual reset, does nothing yet. A six-button pad answers every other time with all directions at once: `pad_now` reads twice and leaves that answer alone. Tried with the two-button pad only.

## Saves

- 2 KB at bank $F7, in CD units, Duos, TurboBooster Plus, Backup Booster, Ten no Koe, some flash cards. Unlock $80 to $1807, lock by reading $1803. "HUBM", end, first free byte; then files.
- `src/bram.c`: one file of our own, 795 bytes; 68 with the settings alone if there is less room. It never touches others' or formats by itself.
- `src/saves.c`: the power may go at any byte. Settings of 24 bytes twice, in turn. The game as its seed and a record of 15 bytes a turn, so a save never writes over the turns before it. 48 turns; a longer game is played on and no longer kept. The review is not kept, it can be made again. The first design wrote over its only copy and would have lost it.
- `host/bram.c` on the Mac: 782,549 saves and 3,290,196 power cuts among random files of others: the others always whole; ours the last state or the new one, or no game where a new one was replacing the old; never a turn of an older game.
- `src/bram.s` stands in bank 0 and puts bank $F7 at $C000, where the constants are: what br_put writes must be in RAM. The file's name was a constant, and would have been written as rubbish (found by reading, before the first run; the Mac test cannot see it).
- A game comes back by being played again from its seed (`game_again` in `game/app.c`): MAGPIE's turns draw their two numbers as they did. The sum at the file's head is written again at power on, for the power may go between a record and the sum.
- MAGPIE's plays get their static equity before they are stored (`again`): a search left its own value there, and a weak level leaves out the last tiles' part, so that the review graded MAGPIE's own late turns wrongly. The shared `common/` of the other consoles was not looked at for this.
- Tests: the robot with `-bram` cuts the power at any picture, fills RAM and video RAM with noise, and compares all turns, racks, bag, clocks, options and the files of others; `game/test/saves.sh`: the same file and turns in our emulator, Mesen's core and Geargrafx's.

## Real hardware (read, not tried)

- Turbo EverDrive 2.x: loads the 2.5 MB game, so 1 MB too; no Ten no Koe (nerdlypleasures.blogspot.com, July 2017). Pro: 16 MB, Ten no Koe 2 saves (stoneagegamer.com).
- Super HD System 3 Pro keeps backup RAM for each game (stoneagegamer.com).
- Japanese and American cards have the data lines in opposite order (pce.nesdev.org, HuCard pinout). One ROM file; a card burnt for the other region needs its bits reversed. Flash cards have a switch.
- A Duo may lose its backup RAM after a week or two unplugged (pce-fram's README).

## Making the trial's programs

`host/mk.sh` (table 1,280, two blanks as 20 letters: `PRES`, `FEW`), then `build/rom_CSW24 CSW24 common 0 60 [level level2 [limit]]`; `SIM=2,60,6,6` before it adds simulations, `FEWSIM=4` a blank as 4 letters in them. `host/pos.sh`; `test/emus.py CSW24 0 3 11000`; `python3 tools/rom.py CSW24 -prog show -o show; test/pics.sh; test/same.sh`. `tools/emus.sh` builds the two other emulators (Mesen's objects are the NES version's). `host/fewsim.c` and `host/bram.c` say how they are built; the first needs common/sim.c with FIRST made a variable, `even`.
`common/` is a copy of 24 December, 21:40, with 10 samples first. The `.nw` and `.lv8` files come from magpie-nes/engine.
