# The NES engine

The whole engine of `common/` for an MMC5 cartridge: both lexica whole, leaves, rated players, search, endgame, one tile in the bag, simulation, time limit. `build/engine_NWL23.nes` and `build/engine_CSW24.nes` (1 MB each) are complete engines without a picture: they play games against themselves. They are not yet joined to `../screen`.

## Results

"NES seconds" are cycles of the emulator `tools/n5.c` / 1,789,773. No real NES and no second emulator has run this. The picture's interrupt is not in the times: whatever `screen` draws during a search comes on top.

### Is it right?

| compared | how many | different |
|---|---|---|
| C twin against the desktop engine of `common/`, both with the small leaves; score and equity of the plays listed | 98,835 searches (300 games a lexicon), with the large table and again with the small one | 0 |
| assembly against the twin, in the emulated 6502, byte for byte; best play wanted | 4,505 searches, 3,673 exchanges, 4,505 racks, 5,684 plays laid, 1,213 boards put aside and back, 180,200 words | 0 |
| the same, best 15 wanted | 1,801 searches, 1,461 exchanges | 0 |
| whole ROM (C and assembly) against the twin, whole turns with endgame and one tile in the bag | 200 games, 4,580 turns; table of 2 banks: 120 games, 2,785 turns | 0 |
| the same, rated players 1 to 4 | 48 games, 1,265 turns | 0 |
| tiles laid by a player, judged by `check_play` in the ROM: 1,974 good plays, 5,708 spoiled ones | 7,682 | 0 |
| simulations, 30 samples of 2 plies, 9 plays | 92; the sums compared after each sample | 0 |
| samples stopped by a button | 920: none counted, the next one right; at most 0.45 s to stop | 0 |
| plays of the searches that the time limit cut | all judged legal, with the right score and equity | 0 |

**Two things differ from the desktop engine on purpose.** Leaves are the 5150's small ones (31 KB; the 5150's own measurement: 0.026 points a turn). With two blanks on the rack each may be only the 12 likeliest letters.

### How long does a turn take?

From the call to the play on the board, full strength, no time limit, 100 games a lexicon, table of 4 banks:

| | turns | mean | median | 95% | worst |
|---|---|---|---|---|---|
| CSW24 no blank | 1,635 | 1.11 s | 1.07 | 1.70 | 3.06 |
| one blank | 283 | 4.88 | 4.32 | 9.00 | 24.0 |
| two blanks | 14 | 15.7 | 12.5 | 48.1 | 48.1 |
| one tile in the bag (4 plays) | 67 | 42.5 | 38.4 | 77.7 | 118.7 |
| bag empty (24 searches) | 248 | 7.75 | 6.77 | 17.5 | 61.6 |
| a side's game | 200 | 40.9 | | | 143.4 |
| NWL23 no blank | 1,685 | 1.04 | 1.01 | 1.56 | 2.41 |
| one blank | 280 | 3.94 | 3.61 | 7.08 | 13.9 |
| two blanks | 17 | 11.4 | 8.8 | 29.5 | 29.5 |
| one tile in the bag | 60 | 42.9 | 40.1 | 76.9 | 85.0 |
| bag empty | 291 | 7.86 | 7.30 | 16.8 | 56.6 |
| a side's game | 200 | 39.5 | | | 103.6 |

Rated players (12 games a pair of levels): no blank 1.4 to 1.6 s, one blank 5.6 to 7.2 s in the mean, worst 70.7 s (two blanks).

A sample of the simulation (2 plies): 2.5 s without a blank on the rack, 3.9 to 4.5 with one; worst 17. So about 25 iters a minute.

Pieces: rack and leaves 0.18 s, a player's tiles judged 0.19, a play laid 0.04, the board put aside or back 0.017, a word looked up 0.0008.

### With a time limit

60 games each. A limit is for one search, and also for the endgame and for one tile in the bag as a whole.

| | limit | blank racks cut | best play all the same | mean loss when cut |
|---|---|---|---|---|
| CSW24 | 10 s | 16 of 171 | 4 | 6.3 points |
| NWL23 | 10 s | 3 of 180 | 2 | 6.9 |
| CSW24 | 6 s | 112 of 192 | 82 | 2.1 |
| NWL23 | 6 s | 89 of 193 | 72 | 2.0 |

A search ends within 0.6 s of its limit; an endgame by up to 3 s at 10 s, and by 6 s in the worst case at 6 s. With one tile in the bag and 6 or 10 s, it mostly gives up and plays the best by equity.

Limits up to 8 s search a blank twice, first as its 4 likeliest letters (`HURRY` in `src/platform.h`). At 6 s that lowered the loss from about 120 points over 63 blank racks to 47 over 66 (CSW24, 25 games). Without a limit it would make blanks 45% slower, so it is off there.

### What the last speed work gave

Search alone, 100 games, mean, CSW24 / NWL23:

| | no blank | one blank | two blanks |
|---|---|---|---|
| before | 0.906 / 0.832 s | 5.04 / 4.01 | 16.7 / 11.8 |
| after: line rows kept, loads unrolled, points of a beginning from sums by set | 0.846 / 0.774 | 4.58 / 3.66 | 15.0 / 10.7 |

The rack went from 0.213 to 0.183 s. Tried and dropped: always searching a blank in two parts.

## To settle before joining `screen`

**1. RAM.** The engine's table of beginnings and the screen's saves want the same banks. `TABN` sets the table's size: `TABN=2 host/mk.sh` uses banks 3 and 4 and leaves 1 and 2 free.

| table | one blank, search alone, CSW24 (74 racks) | two blanks (3 racks) |
|---|---|---|
| 4 banks (1-4) | 4.2 s | 31 s |
| 3 banks (2-4) | 5.1 | 35 |
| 2 banks (3-4) | 7.2 | 38 |
| 1 bank (4) | 10.2 | 40 |

Without a blank it makes no difference. Whole turns with 2 banks: one blank 7.2 s (CSW24) and 5.8 s (NWL23), a side's game 46.9 and 44.0 s. With a 10 s limit 54 of 195 and 38 of 200 blank racks are cut, not 16 and 3.

*Proposal:* `TABN=2`. Bank 1: best plays (7,260 bytes), clocks, the last simulations. Bank 2: the two saves (5.8 KB) and most simulations (2,640 bytes do not all fit beside them, about 250 are over). The screen's own `board_stash` goes: the engine's needs 2 KB at the end of bank 4. `keep.c` must leave bank 5. If best plays are packed (24 bytes to about 10), look at 3 banks again. This layout is worked out on paper, not built.

**2. Bank 0.** `$6000-$67FF` is fixed (below). C's variables here run from `$6800` to `$7AA8`; the screen's come on top and must end below its `$7E00`.

**3. Zero page.** During a search the engine uses all of it except `$90-$A7` (measured in the whole game; `play/PLAY.md` has the layout as built). It saves only `$00-$1F`. The screen's `$90-$A7` are free of it. C must keep nothing in `$20-$8F` across `e_call`.

**4. Internal RAM.** `$0100-$0188` and `$0300-$07FF` are the engine's during a search. The processor's stack came down to `$01C4` and C's to `$028F` here; the screen's C needs more, so measure again.

**5. The multiplier** (`$5205/$5206`) must not be touched by the interrupt.

## For `screen`: the calls

All of `common/engine.h`, `sim.h`, `game.h` as they are. `src/bank127.s` must be in bank 127:

| | |
|---|---|
| `e_call`, `e_fits`, `rom_byte`, `wk_at`, `leaf_at` | used by the C; they put the windows back from `curg` (`$91`) and `ramb` (`$90`) |
| `e_tick` | call in the interrupt, once a frame, buttons held in A. Changes A and Y |
| `$FFE0` | must hold `jmp e_place_c`, for the rated players |
| `e_limit` | frames a search may take, 0 any |
| `e_short` | counts the searches cut by the limit |
| `cutkeys` | buttons that stop a search; `simcut` is then set, and the caller clears it |

A limit does not stop a search that has no play yet.

ROM banks: words from 0 (48 or 66 banks), leaves 4, rated players 16 or 32, C's constants 116, C 118-121, assembly 123 (set-up, exchanges), 124 (rack, board, words), 125 (search), 127. `tools/rom.py` packs them.

## RAM

| | |
|---|---|
| bank 0 `$6000-$67FF` | board, crosses, leaves, best 16 plays, rack: addresses in `src/eng.inc`, given to C by the linker script |
| banks `TABB`-4 | beginnings, 8 bytes each: 3,840 with 4 banks, 1,792 with 2. Last 2 KB of bank 4: the board put aside |
| bank 5 `$6000-$79FF` | crossed letters, line rows, starts, bounds. Lives from move to move |

## How it searches

The 5150's method (`magpie-dos/pc5150/DESIGN.md`): every way to lay k tiles that begins a word is worked out once a rack, then joined to the board from each starting square, best bound first. New here: a table that fills up keeps what it has of the last level; the lines' rows are kept and only those that changed are made again; words are cut off when points so far, best points to come and best leave are not enough. Read `src/search_n.h` first: the assembly does the same step by step.

## Files

| | |
|---|---|
| `src/*_n.h` | the C twin |
| `src/set.s, gen.s, gen2.s, gen3.s, e2.s, ends.s, place.s, switch.s, zp.s` | the assembly (ca65); `eng.inc`, `map.inc` its addresses |
| `src/bank127.s`, `nes_engine.h`, `platform.h` | the C side (llvm-mos) |
| `tools/patch.py`, `cold.py`, `simc.py` | make the NES's C from `common/`; they stop if a text has changed there |
| `tools/rom.py`, `prof.py`, `longb.py` | pack the ROM; where cycles go; lengthen branches that do not reach |
| `tools/mkdawgn.cpp`, `mknw.py` | words. Leaves come from `magpie-dos/pc5150/host/mklv8.py` |
| `host/pos.c`, `asm.c`, `rom.c`, `dbg.sh` | the three comparisons; the first start where two searches part |

## Build and test

From this folder; needs cc65 and llvm-mos (`~/sources/llvm-mos-dl`).

```
host/mk.sh                                         # everything; TABN=2, DICTS=CSW24
./build/asm_CSW24 CSW24 ../../common 0 40          # assembly beside the twin, games 0 to 39; a last 15: best 15 wanted
./build/rom_CSW24 CSW24 ../../common 0 20          # whole turns of the ROM; then two levels, then a limit in seconds
CHECK=1 ./build/rom_CSW24 CSW24 ../../common 0 20  # and tiles laid by a player, good and bad
SIM=2,30,6 ./build/rom_CSW24 CSW24 ../../common 0 3  # and simulations: plies, samples, every so many turns
./build/asmp_CSW24 CSW24 ../../common 0 40; python3 tools/prof.py CSW24 125   # profile of a bank
```

`build/*.nw`, `*.lv8` and `*.txt` are inputs that `mk.sh` does not make: keep them.

## To change in common/ later

- `u8 nerf` defined where a port can place it (`rom.py` edits a copy)
- `board_stash` out of `sim.c`, or behind a switch
- two blanks as 12 letters, and the search in two parts, as options of `generate`
- `crs` is not in C's reach here: read it through a function (`e_fits`)

## Not done

- Joined to the screen, the saves and the pads; real hardware, Mesen, PAL.
- Simulation with other plies than 2, and with a time limit; the review as a whole.
- One tile in the bag is slow, and few cases finish under a limit.
- Timings with the screen's interrupt drawing.
