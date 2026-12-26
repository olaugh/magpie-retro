# Battery saves on the Genesis

The settings, the game, its clocks and the review come back after the power was off. The title offers LAST GAME when there is one.
`common/keep.c` decides what is saved and when; `sv` in `md.c` moves it. The Super NES has the same records in other places.

## The RAM

- 32 KB in the odd bytes of $200001-$20FFFF. Header: `RA`, $F8, $20, then those two addresses.
- The ROM is a full 4 MB, so the RAM lies over its upper half. $A130F1: 1 RAM in, 3 RAM in and write protected, 2 ROM.
- It is in for 32 words at a time, with interrupts off (about a third of a millisecond), then 2 is written again. The code that does it
  and all it reads are below $20000 or in work RAM. The start-up code writes 2 first, in case RESET was pressed while the RAM was in.

## The records

Byte numbers count the RAM's own bytes (address = $200001 + 2 x number). Each record starts with an 18-byte head: sum (4), game number,
sequence number, seed, eight settings. Two of them are shared by bits: the first is MAGPIE's level and, from bit 4, the level of MAGPIE 1 in a watched game; the second is who starts, from bit 2 YOU VS MAGPIE / MAGPIE VS MAGPIE, in bits 3 and 4 the pace, its low bit the other way round (0 is NORMAL); bits 5 to 7 are free. All 0 in saves from before.

| from | what | how many |
|---|---|---|
| 64 | settings and game (`Game`, 2816 bytes) | 2 in turn, 3072 apart |
| 6208 | clocks, once a second | 2 in turn, 64 apart |
| 6336 | a turn's best plays | 60, 140 apart |
| 14736 | a turn's simulation; in a game of MAGPIE against itself one each for turns 1 to 46, no second copy | 30 x 2 in turn, 106 apart |

21,032 of the 32,768 bytes are used. The first 64 and the last are left alone: Sega's advice, as plutiedev.com/saving-sram has it, is not to trust
the first and the last byte.

## When the power goes off while writing

A record's sum is set to zero, the rest is written, the sum comes last. The sum covers the record's kind and number, the version (`KV` in
`keep.h`) and the dictionary. A state always goes over the older of the two, so the one before is still whole. Plays and simulations are
written before the state whose grades rest on them. If neither state is good (new, noise, another version) the RAM is zeroed and the game
starts with the shipped settings. **Change `KV` when a record's meaning changes and its length does not.**

A turn whose plays are broken counts as not analyzed, and is analyzed again. What a cut can lose: the turn being written, tiles laid but not played, and some of the clock: it is saved each time it is
seen to change, once a second for the person, but for MAGPIE only between pieces of its search, which can be several seconds apart (9 s was the most seen).
If the cut falls into the clock's own record, the one before it counts.

A game stopped with NEW GAME, REVIEW GAME is over: LAST GAME leads to its review, not back to the board.

## Time

Saving the state takes about 15 ms, once a turn and after a change of settings; clocks well under 1 ms a second. Frames are still counted.

## Tests

`ENDAT=n` as well: the game is stopped at turn n with NEW GAME, REVIEW GAME. `common/tools/robotcut.h`, on the emulator: `CUT=10 TEAR=300 JUNK=60 JUDGE=25 tools/gx ...` (see its head). `gx` has `W FILE` and `L FILE` to save the
RAM and start with it. Not tried on a real console or a flash cartridge.
