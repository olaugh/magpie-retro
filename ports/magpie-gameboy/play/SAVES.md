# Battery saves on the Game Boy

The settings, the game, its clocks and the review come back after the power was off. The title offers LAST GAME when there is one. `save.c`
does here what `common/keep.c` does on the other consoles, with the same rules but its own layout.

## The RAM

32 KB, 4 banks of 8 KB at $A000 (MBC5 + RAM + battery). Work RAM is too small, so part of it is working memory: the game in play (`G`), the
cross sets, the picture and the board put aside. Nothing of that is trusted at the start: it is filled from the records, or cleared.

| bank | where | what | how many |
|---|---|---|---|
| 0 | $A000 | the game in play, working memory | |
| 0 | $AB00, $B800 | simulations, second of each pair | 13 (turns 34 and up), 17 |
| 0 | $B000 | cross sets, working memory | |
| 1 | $A000 | a turn's best plays | 60, 129 apart |
| 1, 3 | $BE40 | clocks, once a second | 2 in turn |
| 2 | $A000 | the picture, working memory | |
| 2 | $A900 | settings and game | first of 2 in turn |
| 2 | $B400 | simulations, first of each pair | 30, 96 apart |
| 3 | $A000 | the board put aside, working memory | |
| 3 | $B000 | settings and game | second of 2 in turn |

In a game of MAGPIE against itself every turn has a simulation, and one record only, without a second copy: turn n is number n of the same 60 places,
so pair n / 2. Turns after the 46th (`KEPTS` in `common/app.h`) are not kept. Two of the settings are shared by bits, as on the other consoles: the first is
MAGPIE's level and, from bit 4, that of MAGPIE 1; the second is who starts, in bit 2 the kind of game, in bits 3 and 4 the pace, its low bit the other way round (0 is NORMAL).

A record starts with 8 bytes: sum (4), game number, sequence number.

## When the power goes off while writing

A record's sum is set to zero, the rest is written, the sum comes last. The sum covers the record's kind and number, the version (`KV` in
`save.c`) and the dictionary. A state always goes over the older of the two, so the one before is still whole. Plays and simulations are
written before the state whose grades rest on them. If neither state is good (new, noise, an older version), the RAM is cleared and the
settings are as shipped. **Change `KV` when the meaning of a record changes but not its length.**

The cartridge's RAM is shut while the program waits for a button or the next picture. While MAGPIE thinks it is open, since the game in play
and the cross sets are in it: a crash or a slowly dying supply then can spoil records in the bank
that is open, which their sums show. The two of a pair are in different banks, so the game itself is not lost: it is that turn or the one before.

MAGPIE's clock is counted, and so saved, between the pieces of its search. On the gray machine one piece, all plays through one square with a blank
on the rack, can take many seconds: after a cut its clock may be that much behind (`robotcut.h` prints the most seen). The person's is at most a second behind.

## Tests

- `common/tools/gbrobot.sh dmg|cgb GAMES SEED` with `CUT=n TEAR=n JUNK=n` (and `EXCH=n`, one turn in n an exchange): see `robotcut.h`.
- `common/tools/oldsave.sh`: damaged saves, and with `OLD="ROM SYM"` the save of another version.
