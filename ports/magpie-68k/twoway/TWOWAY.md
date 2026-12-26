# A second word graph, of the words reversed: what it saves

The idea (the user's): with about 2 MB there is room for a DAWG but not for the GADDAG, so keep the dictionary forward and backward, and search each anchor the better way round.

**Answer.** The idea is right, but the gain is in the racks with a blank. Finding the best play costs 19% fewer clocks on average for the walking of the graph, about 14% for the whole turn: 1 to 2% without a blank, 26% with one, 51% with two. It takes 669 KB. **On a 2 MB Amiga 1200 or ST: do not build it first.** The same memory does more as larger tables of rack beginnings (190 KB more, two blanks 2.3 times as fast) and the whole table of leaves (393 KB). If turns with a blank are still too slow after that, it is the next thing to do, with 3 byte arcs, on the ST with ease, on the 1200 with 256 colors only just.

## How it was measured
* `twoway.c`, portable C, counts arcs, nodes, tiles laid and so on. 2699 positions from 14000 games the frozen engine plays with itself, CSW24, 300 for each of no blank, one, two x early (59 or more in the bag), middle (21 to 58), late. Empty boards are left out: there both graphs do the same.
* Means are weighted back to how often each kind occurs (blank in 15% of turns).
* **Exact**: each of the nine ways to make the whole set of plays gave the frozen engine's plays, scores and equities, by count and by a 64 bit sum, on all 2699 positions. All ways with bounds found the engine's best equity. No difference. 2.9 million cross checks: both graphs agree with the engine.
* **Clocks** are counts times the 68000 clocks of the loops in `magpie-68k/engine/src/search68.s` (a copy of 24 December, 17:55). Checked on the same 10 games in the clock exact emulator r68 (Moira): foretold 527 million, measured 570 with the ten first plays, which the forecast leaves out. No waiting for the screen's memory accesses is in it.
* **Assumed, not measured**: no 68000 code of the two way search was run for this. (Another agent is writing one, `magpie-68k/twoway68`; its timings, when it has them, count for more than the estimates here.) Choosing a direction is charged at 90 clocks a square looked at, a run at 2900 (what the C around a run costs today). The estimates were computed in floating point; a 68000 would use small tables. They were fitted on other games (100000 up) than those tested; the two knobs of the choice on games 0 to 199.
* `common/tools/gx.cpp` was not needed: r68 is quicker to use and does the same.

## The whole set of plays (no bounds), thousands of clocks
Mean / median / 95th percentile, tables of 5400 entries.

| | all, as in games | no blank | one blank | two blanks |
|---|---|---|---|---|
| 1. forward only | 8666 / 3133 / 32905 | 3068 / 2713 / 6294 | 30311 / 24689 / 62571 | 331104 / 292801 / 748188 |
| backward only | 10945 / 3768 / 38996 | 3789 / 3227 / 8592 | 40814 / 28992 / 125025 | 358137 / 305866 / 884575 |
| 2. a direction for each line, by estimate | 6949 / 3012 / 27694 | 3009 / 2653 / 6258 | 24745 / 21509 / 53561 | 158071 / 127192 / 387986 |
| the same, in hindsight | 6474 / 2797 / 26399 | 2734 / 2434 / 5645 | 23370 / 20889 / 48439 | 149980 / 120632 / 371037 |
| 3. anchors with walls, cheapest first, by estimate | 6379 / 2892 / 26232 | 2859 / 2475 / 5884 | 22845 / 19931 / 48310 | 124818 / 94185 / 318488 |
| the same, best order and directions in hindsight | 5865 / 2616 / 24351 | 2557 / 2281 / 5162 | 21274 / 18869 / 43541 | 118970 / 90973 / 304313 |
| pairs (below), by estimate | 6193 / 2920 / 26312 | 2936 / 2571 / 6040 | 22652 / 19789 / 47963 | 79344 / 68325 / 172645 |
| pairs, in hindsight | 5584 / 2587 / 24123 | 2551 / 2270 / 5162 | 20772 / 18711 / 42093 | 77900 / 66669 / 171214 |
| 4. GADDAG (164 clocks an arc, from the emulator) | 14301 / 6051 / 64144 | 6034 / 5270 / 12965 | 55837 / 48659 / 124282 | 207436 / 180869 / 444808 |

* "Forward only" is Appel and Jacobson with the left parts made once for each rack instead of at every anchor, as the 68000 engine does. Made anew at each anchor: 103088 arcs instead of 41149.
* The walls work as hoped. Simply taking the cheapest anchor and direction first is as good as the best order by the same estimates (6379 against 6342).
* **Pairs** are a wider form of the walls. Every play is a pair (first square, last square). A run covers one start with all its ends, or one end with all its starts, and a pair is taken from one run only. No order of anchors is needed. The best choice is a least cut.
* "In hindsight" uses the true clocks of every run, but not the cost of making the tables of beginnings, so it is a close guide and not a strict bound.

## The best play, with bounds: what a turn really does
| Kclk | all, as in games | no blank | one blank | two blanks |
|---|---|---|---|---|
| **tables of 5400 entries (63 KB each, as now)** | | | | |
| forward only (the engine of today) | 3672 / 1691 / 14091 | 1663 / 1496 / 3484 | 12248 / 10950 / 26398 | 95424 / 70104 / 264071 |
| backward only | 4438 / 2048 / 16554 | 2086 / 1796 / 4628 | 14939 / 12786 / 33578 | 98410 / 71967 / 277432 |
| direction for each line | 3367 / 1928 / 12653 | 1914 / 1730 / 3955 | 10597 / 9686 / 22225 | 39243 / 28304 / 117000 |
| **direction for each run** | 2692 / 1609 / 9751 | 1624 / 1453 / 3428 | 8312 / 7402 / 18219 | 20038 / 15097 / 56975 |
| hindsight, best play known from the start | 2291 / 1268 / 9047 | 1269 / 1163 / 2593 | 7708 / 7299 / 14527 | 17880 / 14005 / 47808 |
| GADDAG (164 an arc) | 8334 / 4218 / 35564 | 4224 / 3655 / 9214 | 29681 / 26347 / 69680 | 83785 / 69964 / 194345 |
| **tables of 21600 entries (253 KB each)** | | | | |
| forward only | 3310 / 1691 / 13658 | 1663 / 1496 / 3484 | 11623 / 10795 / 24637 | 40683 / 32245 / 93304 |
| direction for each run | 2686 / 1609 / 9680 | 1624 / 1453 / 3428 | 8290 / 7374 / 18219 | 19470 / 14880 / 53888 |

| Kclk, 5400 entries | early | middle | late |
|---|---|---|---|
| forward only | 3539 / 1781 / 13784 | 4158 / 1918 / 14983 | 3213 / 1413 / 13219 |
| direction for each run | 3083 / 1832 / 11452 | 3016 / 1911 / 10996 | 2040 / 1308 / 7846 |

* **Direction for each run**: take the pair with the best bound. It lies in one forward run (its start) and one backward run (its end). Go backward if that is estimated to cost less than half as much. The bounds are the ones the engine works out already; they must be kept for each pair (13 KB).
* **How much gain is left with bounds**: against today's engine 27%, about the same as without bounds (29%). But the forward engine with larger tables gets a part of it alone; against that the second graph gives 19%.
* Without a blank there is nearly nothing (2%), and in 56% of those turns two ways is slightly dearer. 24% would be there in hindsight, so a better estimate could win a little more. With one blank it is dearer in 15%.
* Knowing the best play from the start gains the forward search nothing: its order is already as good as it can be.

### Counts, mean of a turn as in games
| | arcs | of them for the tables | nodes | tiles laid | plays valued |
|---|---|---|---|---|---|
| all plays: forward only | 41149 | 4470 | 9124 | 5945 | 1504 |
| line, by estimate | 38414 | 7241 | 6994 | 5848 | 1504 |
| anchors with walls, by estimate | 35466 | 6259 | 6351 | 5850 | 1504 |
| pairs, by estimate | 35689 | 5516 | 6248 | 5828 | 1504 |
| pairs, hindsight | 32224 | 6740 | 5596 | 5150 | 1504 |
| GADDAG | 87205 | 0 | 16566 | 14423 | 1514 |
| bounds: forward only | 19358 | 4334 | 3749 | 2490 | 5 |
| bounds: direction for each run | 16616 | 4168 | 2628 | 2126 | 5 |
| bounds: GADDAG | 50822 | 0 | 9623 | 7859 | 742 |

With bounds, "plays valued" is those good enough to be recorded (for the GADDAG, all whose score was summed); 649 words ended forward, 572 two ways.

### A whole turn
Leaves, bounds, cross checks and playing the tiles cost about 1.23 million clocks beside the walking (emulator, 218 turns). With tables of 21600:

| 68000 clocks, mean | forward | both | |
|---|---|---|---|
| all | 4.54 M (0.57 s at 8 MHz) | 3.92 M (0.49 s) | -14% |
| no blank | 2.89 M (0.36 s) | 2.85 M (0.36 s) | -1% |
| one blank | 12.9 M (1.6 s) | 9.5 M (1.2 s) | -26% |
| two blanks | 41.9 M (5.2 s) | 20.7 M (2.6 s) | -51% |

An Amiga 1200 has twice the clock rate and a 68020, so half these times or less (not measured).

## Which arcs
| | forward | backward | both | scan, an arc | going to the child |
|---|---|---|---|---|---|
| 4 bytes | 715 KB | 957 KB | 1672 KB | 40 | 62 |
| **3 bytes in two planes** | **519 KB** | **669 KB** | **1188 KB** | **36** | 86, or 102 with the table |
| arc-compressed, balanced | 488 KB | 697 KB | 1185 KB | 147 | 171 to 413 |
| arc-compressed, smallest | 473 KB | 652 KB | 1125 KB | not timed | not timed |

Sizes are of files that were built. All words were read back from the 3 byte ones. The 4 byte sizes share tails only; the others let a list be any part of another. Clocks measured by `loops.sh`, code in `loops.s`. The two main loops:

```
1: move.b (a0)+,d0      | two planes: H E A letter
   btst   d0,d7         | a letter to try?  (the number counts modulo 32)
   bne.s  hit
   add.b  d0,d0         | E: the last arc
   bpl.s  1b            | 36 clocks

1: move.l d6,d1         | arc-compressed: d6 the bit where the record's upper 8 bits start
   lsr.l  #3,d1
   move.b 1(a3,d1.l),d0
   lsl.w  #8,d0
   move.b (a3,d1.l),d0
   moveq  #7,d1
   and.w  d6,d1
   lsr.w  d1,d0
   add.l  d5,d6         | the next record
   move.b d0,d1
   lsr.b  #3,d1
   btst   d1,d7
   bne.s  hit
   btst   #1,d0
   beq.s  1b            | 147 clocks
```

* **What holds an 18 bit address in 3 bytes**: a plane of bytes (letter 5 bits, word ends, last of list, and one bit H) and a plane of 16 bit places inside a region of 65536 arcs. H as "this region or the next" does for the forward graph (3 regions, 4667 arcs copied) but not for the backward one, which needs four: too many lists are out of reach. What works: **the arc's letter and H together name the region**, through a table of 54 entries. 225287 arcs, only 2986 copied, 684906 bytes, all words read back (`mkdawg4.cpp`). The tables above charge the backward graph 86 clocks for a child, not 102; that is under 1% of the walking.
* Bounds, whole mix, Kclk mean / median / 95%, forward then both ways, tables of 5400: 3 bytes 3672 / 1691 / 14091 and 2692 / 1609 / 9751; 4 bytes 3676 / 1704 / 14067 and 2698 / 1618 / 9766; arc-compressed 6270 / 3019 / 23719 and 4906 / 2930 / 18015.
* So 4 bytes buy nothing, and arc-compressed (balanced, the one timed) is 1.7 to 1.8 times as slow to save 3 KB; the smallest would save 63 KB and be slower still. The backward graph does not compress as well: balanced it is larger than with plain 3 byte arcs. The arc-compressed clocks rest on an assumed mix of children (45% near, 40% popular, 15% escapes, about their shares of the forward file).

## Cross checks
160 arcs a check forward, 37 if the better graph may be taken. 44% of the checks ask for letters in front of a word: 301 arcs forward, 34 backward. There are 10 checks a turn, so it saves about 50000 clocks, **1% of a turn, 6 ms**. A backward graph only for cross checks is not worth any memory.

## 1 MB machines and the 640 KB PC
The full backward graph fits neither. A backward graph of short words only, tables of 5400 entries, 804 positions, bounds, Kclk mean:

| words up to | 3 byte arcs | all | no blank | one blank | two blanks |
|---|---|---|---|---|---|
| none | 0 | 3591 | 1634 | 12102 | 92392 |
| 6 letters | 103 KB | 3518 (-2%) | 1617 | 11852 | 87867 |
| 7 | 192 KB | 3382 (-6%) | 1615 | 11175 | 80314 |
| 8 | 306 KB | 3197 (-11%) | 1620 | 10449 | 62814 |
| 9 | 426 KB | 3109 (-13%) | 1630 | 10077 | 54052 |

190 KB for longer tables of beginnings gives 10% on average and 2.3 times the speed with two blanks: better than the 7 letter graph, and it needs no second search and may be given back when the turn is over. For the PC, whose 640 KB the forward graph nearly fills, there is nothing here. 8088 clocks were not measured.

## Memory of a 2 MB machine
| KB | forward only | both graphs |
|---|---|---|
| graphs | 519 | 1188 |
| tables of beginnings | 253 | 126 (two of 5400: as fast, both ways, as two of 21600) |
| leaves | 393 (whole) | 63 (compact) or 393 |
| **left, of 2048** | **883** | **671, or 341 with whole leaves** |
| after a 1200's 640x480 in 256 colors (300) | 583 | 371, or 41 |
| after an ST's screen (32) | 851 | 639, or 309 |

Program, system and stack come out of what is left. They were not measured; some 200 to 350 KB is a guess. So on the 1200 with 256 colors both graphs mean giving up the whole table of leaves, that is, some strength for speed.

## Recommendation for a 2 MB Amiga 1200 or ST
1. Forward DAWG, 3 bytes an arc in two planes, as `magpie-68k/engine` has it. Not 4 bytes, not arc-compressed.
2. Let its tables of beginnings grow to 21600 entries where there is memory. `from` in an entry is 16 bits of bytes today and must become wider. This is cheap to do and takes the worst turns down most.
3. Whole leaves.
4. The backward graph only if turns with a blank are still felt to be slow, or if many searches a turn are wanted (simulation). Then: 3 bytes an arc with the region table, direction for each run, and forward alone when the rack has no blank. That keeps the gain and spares the choosing where it does not pay.

## Files
`build.sh`, `run.sh` build and run everything (run.sh was put together from the steps as they were run, and not run as a whole); `results.txt` all tables, with the line, wall and pair plans under bounds; `twoway.c` the generator; `count_engine.py` the frozen engine with counters; `costs.py`, `tables.py`; `mkgraph.cpp`, `mkdawg4.cpp` graphs; `loops.s`, `loops.sh` the timed loops.
