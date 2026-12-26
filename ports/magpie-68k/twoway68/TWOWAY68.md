# Two DAWGs, one read forward and one backward, on a 68000 with 2 MB

Best static play for the Atari ST (68000, 8 MHz), with an Amiga 500 beside it. All times are **emulated clocks** (Moira in `tools/r68.cpp`, a bare machine without system, interrupts or ROM, `-st -m 2048`). Nothing here ran on real hardware.

## Verdict

**It works, and it is the fastest search we have for a 68000, but the second graph buys little.**

- CSW24, a turn as in games: 0.54 s with today's one-DAWG engine (`../engine`), 0.43 s with the two-way one: 20% less. Two blanks fall from 10.8 to 2.7 s.
- Most of that does not come from reading backward. One DAWG with the same 4 byte arcs, the same assembly and a larger prefix table takes 0.45 s, in 900 KB less for the graph. Against that the second graph saves **4 to 5%** (0.020 s in CSW24, 0.016 in NWL23): 2% without a blank, 4 to 6% with one, 25 to 29% with two, while the *worst* turn gets longer (8.0 to 9.8 s).
- In CSW24 it fills the machine: see the memory map.

Recommended for 2 MB: one forward DAWG, 4 byte arcs, 21600 prefixes, this directory's assembly (`-DONEWAY`), and the memory saved for whole leaves and rated players. Two-way makes sense for NWL23, where it fits with room, if turns with two blanks or simulations matter.
The GADDAG search of the Genesis version is 2.8 times slower than two-way on the same clock (1.19 s), and cannot be used in 2 MB: its table is 4.4 MB (NWL23 3.4). It was timed with 8 MB of emulated memory.

Why so little: with bounds and best-first order a turn without a blank walks about 60 starts at 10,000 to 20,000 clocks each. No direction is cheap enough to pay for choosing it, so the search goes forward only there; all it gains is in the cross checks. With blanks, long runs of open squares before a tile are cheaper from the other end.

## Timings

Positions from whole games of the engine with itself (games 100 to 129; not those used for tuning, 500 to 511), blanks added for enough of them, means weighted by how often phase and blanks come up in games. A turn: rack and lines set up, search, one play put on the board (the cross checks). The seconds in the first tables use 8.00 MHz; at the ST's 8.02 they are 0.3% less.

**CSW24, Atari ST** (s: mean / median / 95% / worst)

| | positions | one DAWG, 3 byte arcs (engine/) | one DAWG, 4 byte, 5400 prefixes | one DAWG, 4 byte, 21600 | **two-way, 5400 a side** | GADDAG, needs 4-5 MB |
|---|---|---|---|---|---|---|
| no blank | 559 | 0.33 / 0.32 / 0.57 / 0.81 | 0.30 / 0.29 / 0.48 / 0.66 | 0.30 / 0.29 / 0.48 / 0.66 | 0.29 / 0.29 / 0.47 / 0.65 | 0.67 / 0.60 / 1.39 / 2.49 |
| one blank | 336 | 1.54 / 1.46 / 2.86 / 5.66 | 1.24 / 1.20 / 2.25 / 4.43 | 1.24 / 1.20 / 2.25 / 4.43 | 1.16 / 1.09 / 2.20 / 4.26 | 3.98 / 3.31 / 9.32 / 17.78 |
| two blanks | 82 | 10.82 / 8.00 / 30.89 / 32.49 | 7.65 / 6.01 / 22.12 / 23.10 | 3.53 / 3.45 / 7.56 / 7.97 | 2.65 / 2.27 / 5.77 / 9.79 | 13.49 / 12.20 / 31.00 / 33.16 |
| opening | 36 | 0.23 / 0.13 / 0.75 / 3.57 | 0.22 / 0.13 / 0.74 / 3.45 | 0.22 / 0.13 / 0.74 / 3.45 | 0.22 / 0.12 / 0.73 / 3.44 | 0.31 / 0.18 / 0.97 / 11.62 |
| bag over 60 | 282 | 0.54 / 0.35 / 1.76 / 29.93 | 0.46 / 0.31 / 1.39 / 21.81 | 0.45 / 0.31 / 1.37 / 7.59 | 0.44 / 0.30 / 1.36 / 9.79 | 1.29 / 0.72 / 5.04 / 29.90 |
| 26 to 60 | 364 | 0.63 / 0.38 / 2.03 / 32.49 | 0.53 / 0.34 / 1.61 / 23.10 | 0.50 / 0.34 / 1.59 / 7.97 | 0.48 / 0.33 / 1.51 / 8.96 | 1.41 / 0.77 / 5.77 / 33.16 |
| 1 to 25 | 227 | 0.55 / 0.36 / 1.93 / 4.26 | 0.48 / 0.33 / 1.52 / 3.34 | 0.48 / 0.33 / 1.52 / 3.34 | 0.45 / 0.32 / 1.38 / 3.12 | 1.24 / 0.71 / 4.34 / 13.81 |
| bag empty | 68 | 0.29 / 0.18 / 1.17 / 2.25 | 0.27 / 0.18 / 0.98 / 1.79 | 0.27 / 0.18 / 0.98 / 1.79 | 0.24 / 0.17 / 0.63 / 1.81 | 0.54 / 0.29 / 2.22 / 5.47 |
| all | 977 | 0.54 / 0.34 / 1.83 / 32.49 | 0.46 / 0.31 / 1.46 / 23.10 | 0.45 / 0.31 / 1.43 / 7.97 | 0.43 / 0.30 / 1.35 / 9.79 | 1.19 / 0.68 / 4.69 / 33.16 |

**NWL23, Atari ST** (s: mean / median / 95% / worst)

| | positions | one DAWG, 3 byte arcs (engine/) | one DAWG, 4 byte, 5400 prefixes | one DAWG, 4 byte, 21600 | **two-way, 5400 a side** | GADDAG, needs 4-5 MB |
|---|---|---|---|---|---|---|
| no blank | 593 | 0.30 / 0.29 / 0.50 / 0.68 | 0.27 / 0.27 / 0.44 / 0.54 | 0.27 / 0.27 / 0.44 / 0.54 | 0.27 / 0.27 / 0.43 / 0.53 | 0.59 / 0.54 / 1.24 / 2.06 |
| one blank | 342 | 1.38 / 1.26 / 2.77 / 5.56 | 1.10 / 0.98 / 2.19 / 3.38 | 1.09 / 0.98 / 2.19 / 2.79 | 1.05 / 0.96 / 2.12 / 2.83 | 3.72 / 3.41 / 8.36 / 13.76 |
| two blanks | 82 | 8.60 / 6.28 / 19.80 / 34.09 | 6.25 / 4.21 / 14.19 / 23.27 | 3.32 / 3.54 / 5.82 / 6.79 | 2.35 / 2.30 / 5.16 / 7.96 | 13.29 / 9.93 / 25.68 / 45.73 |
| opening | 36 | 0.18 / 0.12 / 0.65 / 3.51 | 0.18 / 0.12 / 0.63 / 3.30 | 0.18 / 0.12 / 0.63 / 3.30 | 0.17 / 0.11 / 0.63 / 3.29 | 0.34 / 0.16 / 1.28 / 12.90 |
| bag over 60 | 286 | 0.53 / 0.31 / 1.82 / 34.09 | 0.44 / 0.28 / 1.39 / 23.27 | 0.43 / 0.28 / 1.39 / 6.79 | 0.43 / 0.28 / 1.43 / 7.96 | 1.19 / 0.61 / 4.75 / 45.73 |
| 26 to 60 | 379 | 0.55 / 0.35 / 1.76 / 25.59 | 0.47 / 0.32 / 1.36 / 17.96 | 0.45 / 0.32 / 1.36 / 6.34 | 0.43 / 0.31 / 1.32 / 5.17 | 1.21 / 0.66 / 5.23 / 30.45 |
| 1 to 25 | 244 | 0.54 / 0.33 / 1.64 / 12.83 | 0.46 / 0.30 / 1.32 / 9.76 | 0.45 / 0.30 / 1.32 / 4.59 | 0.42 / 0.29 / 1.26 / 3.10 | 1.25 / 0.65 / 4.63 / 25.68 |
| bag empty | 72 | 0.26 / 0.18 / 0.49 / 2.69 | 0.24 / 0.18 / 0.45 / 2.19 | 0.24 / 0.18 / 0.45 / 2.19 | 0.23 / 0.17 / 0.43 / 2.07 | 0.69 / 0.28 / 1.74 / 13.76 |
| all | 1017 | 0.49 / 0.31 / 1.64 / 34.09 | 0.42 / 0.29 / 1.32 / 23.27 | 0.41 / 0.29 / 1.32 / 6.79 | 0.39 / 0.28 / 1.26 / 7.96 | 1.12 / 0.59 / 4.63 / 45.73 |

**CSW24: where the time goes** (mean s, all positions)

| | rack and lines prepared | search | cross checks | turn |
|---|---|---|---|---|
| one DAWG, 3 byte arcs (engine/) | 0.037 | 0.486 | 0.013 | 0.536 |
| one DAWG, 4 byte, 5400 prefixes | 0.037 | 0.409 | 0.012 | 0.458 |
| one DAWG, 4 byte, 21600 | 0.037 | 0.398 | 0.012 | 0.447 |
| **two-way, 5400 a side** | 0.037 | 0.385 | 0.005 | 0.427 |
| GADDAG, needs 4-5 MB | 0.040 | 1.144 | 0.010 | 1.194 |

**NWL23** (mean s, all positions)

| | rack and lines prepared | search | cross checks | turn |
|---|---|---|---|---|
| one DAWG, 3 byte arcs (engine/) | 0.037 | 0.446 | 0.012 | 0.495 |
| one DAWG, 4 byte, 5400 prefixes | 0.037 | 0.374 | 0.011 | 0.422 |
| one DAWG, 4 byte, 21600 | 0.037 | 0.362 | 0.011 | 0.410 |
| **two-way, 5400 a side** | 0.037 | 0.353 | 0.004 | 0.394 |
| GADDAG, needs 4-5 MB | 0.041 | 1.070 | 0.009 | 1.120 |

**CSW24, two-way, by size of the prefix tables, ST** (s: mean / median / 95% / worst)

| | positions | 2000 a side | 3000 a side | 4000 a side | 5400 a side |
|---|---|---|---|---|---|
| no blank | 559 | 0.29 / 0.29 / 0.47 / 0.65 | 0.29 / 0.29 / 0.47 / 0.65 | 0.29 / 0.29 / 0.47 / 0.65 | 0.29 / 0.29 / 0.47 / 0.65 |
| one blank | 336 | 1.55 / 1.22 / 4.30 / 13.78 | 1.33 / 1.14 / 3.06 / 8.37 | 1.20 / 1.10 / 2.41 / 4.26 | 1.16 / 1.09 / 2.20 / 4.26 |
| two blanks | 82 | 3.10 / 2.54 / 6.90 / 12.26 | 2.97 / 2.50 / 7.07 / 12.44 | 2.75 / 2.27 / 7.24 / 9.79 | 2.65 / 2.27 / 5.77 / 9.79 |
| all | 977 | 0.49 / 0.30 / 1.68 / 13.78 | 0.45 / 0.30 / 1.44 / 12.44 | 0.43 / 0.30 / 1.42 / 9.79 | 0.43 / 0.30 / 1.35 / 9.79 |

**CSW24, Amiga 500, 7.09 MHz, memory shared with 4 bitplanes in high resolution** (s: mean / median / 95% / worst)

| | positions | one DAWG, 3 byte | one DAWG, 4 byte, 21600 | **two-way** |
|---|---|---|---|---|
| no blank | 559 | 0.83 / 0.80 / 1.43 / 2.06 | 0.76 / 0.75 / 1.22 / 1.68 | 0.74 / 0.73 / 1.21 / 1.66 |
| one blank | 336 | 3.89 / 3.67 / 7.23 / 14.32 | 3.15 / 3.06 / 5.72 / 11.27 | 2.95 / 2.77 / 5.60 / 10.82 |
| two blanks | 82 | 27.43 / 20.28 / 78.45 / 82.36 | 8.98 / 8.89 / 19.26 / 20.27 | 6.73 / 5.78 / 14.66 / 24.86 |
| all | 977 | 1.35 / 0.87 / 4.62 / 82.36 | 1.14 / 0.80 / 3.65 / 20.27 | 1.08 / 0.78 / 3.45 / 24.86 |

**CSW24, Amiga 500, memory not shared** (s: mean / median / 95% / worst)

| | positions | one DAWG, 3 byte | one DAWG, 4 byte, 21600 | **two-way** |
|---|---|---|---|---|
| no blank | 559 | 0.35 / 0.34 / 0.61 / 0.88 | 0.32 / 0.32 / 0.52 / 0.71 | 0.32 / 0.31 / 0.51 / 0.71 |
| one blank | 336 | 1.65 / 1.56 / 3.07 / 6.08 | 1.34 / 1.30 / 2.43 / 4.79 | 1.25 / 1.18 / 2.38 / 4.60 |
| two blanks | 82 | 11.65 / 8.61 / 33.31 / 34.97 | 3.81 / 3.78 / 8.18 / 8.61 | 2.86 / 2.45 / 6.22 / 10.55 |
| all | 977 | 0.58 / 0.37 / 1.96 / 34.97 | 0.48 / 0.34 / 1.55 / 8.61 | 0.46 / 0.33 / 1.47 / 10.55 |

The first column is `../engine` as copied on Dec 24 at 18:35, with its DESIGN.md finished; it was unfinished when first copied (17:58, 18:08). Its search files did not change between 18:08 and 18:45. Columns 2 to 4 are one source: 3 to 4 byte arcs and more preparation in assembly are in all of them. Columns 2 and 3 have one graph.
GADDAG with whole leaves, the others with the small table (`.lv4`), so a few of its searches differ slightly.

**Amiga 1200, not emulated.** The 68EC020 at 14.2 MHz has twice the clock of the 500, and 32 bit chip memory. If it is 2 to 2.5 times a 500 with memory not shared, which is an assumption, a turn of CSW24 takes 0.19 to 0.23 s two-way, 0.19 to 0.24 with one DAWG, and more with many bitplanes. The order of the methods should hold. The letter sits in the top byte of an address: right for a 68000 and a 68EC020, **wrong on an accelerator with a full 68030 or later**, which needs the byte masked off.

## Directions chosen

Share of walks that go backward, counted on the Mac with the same positions:

| | no blank | one blank | two blanks |
|---|---|---|---|
| CSW24 | 0 (never offered) | 14% of 60 a turn | 34% of 31 |
| NWL23 | 0 | 17% of 61 | 38% of 36 |
| CSW24, arcs a turn, one graph / two | 8,978 / 8,978 | 59,935 / 53,659 | 249,284 / 112,596 |

Tried and dropped: a fixed direction for each line or anchor (fewer squares after than before): slower for all but two blanks. A choice for each run of squares when its turn comes, by a table of costs (`src/cost2.h`), came close to the choice in hindsight in a model of the clocks: 1.25 against 1.22 s with a blank, 2.19 against 2.12 with two, on the tuning positions.

## Simulation

Sample: the 8 best plays, 24 iterations, CSW24, ST. Seconds an iteration:

| | 2 plies, 49 positions, mean / worst | 4 plies, 17 positions |
|---|---|---|
| one DAWG, 3 byte (engine/) | 1.41 / 5.78 | 2.55 / 6.37 |
| one DAWG, 4 byte, 5400 | 1.16 / 4.30 | 2.11 / 4.86 |
| one DAWG, 4 byte, 21600 | 1.05 / 2.79 | 1.94 / 3.50 |
| **two-way** | 0.99 / 2.71 | 1.76 / 3.09 |
| GADDAG | 3.10 / 11.94 | 5.78 / 14.98 |

Cross checks do weigh more here, and the backward graph makes them 2.5 times faster (12.2 to 4.8 ms a play laid; the letters for a square alone 3.6 times). It is still only 5% at 2 plies and 9% at 4 against the best one-DAWG search. The wins counted were the same in all positions for the one-DAWG searches; two-way differed in 3 of 49 and 3 of 17, probably from equal plays (below); this was not traced.

## Tables and memory

| bytes | CSW24 | NWL23 |
|---|---|---|
| both graphs, 4 byte arcs | 1,589,888 | 1,143,036 |
| forward only, 4 byte arcs | 688,740 | 496,152 |
| forward only, 3 byte (engine/) | 531,350 | 373,724 |
| the GADDAG | 4,415,476 | 3,425,598 |

An arc: the child's address, with the letter and three flags in its top byte (last arc, word ends, no child). One `move.b` tests end and letter; going to the child is one `movea.l`. Addresses are made absolute once after loading: 3.1 s for CSW24, 2.2 for NWL23, one DAWG 1.3.

2 MB with CSW24, two-way:

| | bytes |
|---|---|
| system (assumed) | 102,400 |
| screen (assumed) | 32,768 |
| both graphs | 1,589,888 |
| leaves of 1 to 4 tiles, `.lv4` | 62,948 |
| engine and test program, code and data | 33,732 |
| its variables | 47,476 |
| prefixes, 5400 a side, 20 each | 216,000 |
| **left for the game's own program and stack** | **11,940** |

12 KB is not enough for a game. With 4000 prefixes a side 68 KB are left and a turn is 0.433 s instead of 0.427; with 3000, 108 KB and 0.453. Whole leaves (402,750) and the table for rated players (262,144) do not fit. In the timings the system and screen were not reserved, but the memory ended at 2 MB.
NWL23 two-way leaves 459 KB, enough for whole leaves (0.398 s a turn) or rated players. One DAWG of CSW24 with 21600 prefixes leaves 697 KB: whole leaves and rated players fit together.
CSW24's two graphs do not fit on one 720 KB or 880 KB disk unpacked; packing was not tried.

## Checked

- Mac, against the frozen engine, by equity and score of the best plays, whole leaves: CSW24 21,288 searches (9,154 + 12,134), NWL23 12,552: **0 different**. The same counts with one graph: 0 different. Blanks, limited blanks, rated players, empty and nearly empty bags are among them.
- Emulated 68000: every timing position gives the same equity as its reference: CSW24 977, NWL23 1,017 (the frozen engine; for CSW24 with the small leaves put into it, for NWL23 with whole leaves). NWL23 with the small leaves was compared with engine/ instead: 0 different.
- Assembly beside its C, call by call on those positions, both lexica: 230,857 walks from the start, 17,208 from the end, 11,755 prefix levels, 116,736 set-ups, 112,969 bounds, 12,650 cross checks, 157,512 lines and racks: 0 wrong.
- The table builder reads all words back in both directions.
- **Ties**: equal plays are not always settled alike. Two-way gives another play of the same equity than engine/ in 3 of 977 and 3 of 1,017 positions; the one-DAWG search never does. (A one-way search already differs from the GADDAG engine in this: 41 of 1,017 for two-way.)

## Not done

Real hardware; the Amiga 1200; a 3 byte format for both graphs (1,188 KB by `../twoway`'s count, which would leave room for whole leaves at some cost in speed); engine/'s own 3 byte search with 21600 prefixes (its assembly keeps the table within 64 KB); use of the search in the ST or Amiga port.

## Files

`src/` search (search2.h, .s), cross checks (cross2.h), graph (words2.h), costs, checks; the leaves and rack set-up come from engine/. `tools/mkdawg2.cpp` makes the graph, `tools/patch.py` the changed engine.c. `test/genpos.c` positions, `bench2.c` timings and simulations, `stats.py` the tables, `pos.c` the comparison. `tools/*.sh` are the scripts used; they work in /private/tmp/claude-501/twoway68/w and need the tables there.
