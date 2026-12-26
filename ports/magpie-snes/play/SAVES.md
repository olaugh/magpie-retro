# Battery saves on the Super NES

The settings, the game, its clocks and the review come back after the power was off. The title offers LAST GAME when there is one.
`common/keep.c` decides what is saved and when. `svio` and `svload` in `hw.s` do the work, the C code's bank being nearly full; `svload` is
`keep_load` of `keep.c` in assembly, and `sn.c` checks at compile time the lengths and offsets it relies on.

## The RAM

- 32 KB, 8 KB a bank at $B0-$B3:6000-7FFF, for both ROMs. NWL23 (4 MB HiROM) also shows it at $30. For CSW24 (6 MB ExHiROM) snes9x
  (`Map_ExtendedHiROMMap`) and the sd2snes / FXPak (`verilog/sd2snes_base/address.v`) decode banks $20-$3F and $A0-$BF, the same as for HiROM.
- Header: $FFD6 = $02 (ROM, RAM, battery), $FFD8 = $05 (32 KB). `rom.py` works out the checksum, and puts both headers in the ExHiROM.

## The records

Each starts with an 18-byte head: sum (4), game number, sequence number, seed, eight settings. Two of them are shared by bits: the first is MAGPIE's level and, from bit 4, the level of MAGPIE 1 in a watched game; the second is who starts, from bit 2 YOU VS MAGPIE / MAGPIE VS MAGPIE, in bits 3 and 4 the pace, its low bit the other way round (0 is NORMAL); bits 5 to 7 are free. All 0 in saves from before.

| where | what | how many |
|---|---|---|
| $B0:6000 | settings and game (`Game`, 2754 bytes) | 2 in turn, $C00 apart |
| $B0:7800 | clocks, once a second | 2 in turn, $40 apart |
| $B1:6000, $B2:6000 | a turn's best plays: even turns, odd turns | 30 each, 139 apart |
| $B1:7080, $B2:7080 | a turn's simulation, 2 in turn, one in each bank; in a game of MAGPIE against itself one each for turns 1 to 46, no second copy | 30 each, 106 apart |

$B3 is free.

## When the power goes off while writing

A record's sum is set to zero, the rest is written, the sum comes last. The sum covers the record's kind and number, the version (`KV` in
`keep.h`, `SVVER` in `hw.s`) and the dictionary. A state always goes over the older of the two, so the one before is still whole. Plays and
simulations are written before the state whose grades rest on them. If neither state is good (new, noise, another version, the other
dictionary) the RAM is zeroed and the game starts with the shipped settings. **Change `KV` and `SVVER` when a record's meaning changes and its length
does not.**

A turn whose plays are broken counts as not analyzed, and is analyzed again. What a cut can lose: the turn being written, tiles laid but not played, and some of the clock: it is saved each time it is
seen to change, once a second for the person, but for MAGPIE only between pieces of its search, which can be several seconds apart (9 s was the most seen).
If the cut falls into the clock's own record, the one before it counts.

A game stopped with NEW GAME, REVIEW GAME is over: LAST GAME leads to its review, not back to the board.

## Time

Saving the state takes about 24 ms, once a turn and after a change of settings; clocks well under 1 ms a second. Interrupts stay on: frames are
counted and the pads read as always.

## Tests

`ENDAT=n` as well: the game is stopped at turn n with NEW GAME, REVIEW GAME. `common/tools/robotcut.h`, on the emulator: `CUT=10 TEAR=300 JUNK=60 JUDGE=25 tools/snrobot.sh 1 SEED`, with `DICT=CSW24` for the other ROM. `sx` has
`W FILE` and `L FILE` to save the RAM and start with it. Not tried on a real console or a flash cartridge.
