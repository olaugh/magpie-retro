# MAGPIE on the Atari Lynx: what stands in the way

**Verdict.** It can be done as one 512 KB cartridge per lexicon, at full strength, inside a 5 minute clock. Three things do not fit: the rated players' word table, a simulated review, and both lexica on one card. A search with two blanks needs a limit.

There is no playable game yet. There are two trials: the word search (`build/trial_CSW24.lnx`, `build/trial_NWL23.lnx`) and the screen (`build/screen.lnx`). Both start in two emulators. Nothing has run on a real Lynx.

(m) measured here, (e) estimated, (r) only read.

## Problems, worst first

1. **The rated players' table does not fit.** CSW24's words take 205 of the card's 256 blocks (m). The table is 262,144 bytes, 128 blocks more. NWL23 has room for its table (64 blocks) or for the program, not both. *Decide:* weaken the rated players without the table, or need a card above 512 KB. The two SD cards sold for the Lynx are listed with a 512K limit (r, 1).
2. **RAM.** The search trial holds about 43 KB, the screen 8 KB. `common/` alone is 53,862 bytes of code and 16,111 of data (m, compiled with SDCC for the 65C02, not linked or run). So the program must be loaded from the card in parts, and the search and the game's screens cannot be in memory together. Loading 24 KB: about 50 ms (e).
3. **Two blanks.** With all 26 letters 58 s mean, 88 worst (m, 5 positions). With the 12 likeliest letters 25 s mean, 66 worst (m, 27 positions). The limit is needed, and the clock must be able to stop a search.
4. **No simulated review.** One sample of one play is at least two searches, about 5 s (e). Grades would come from equity alone. Endgames that search dozens of lines are too slow for the same reason.
5. **Saves are tiny.** The EEPROM of the trial (93C46) holds 128 bytes; a packed game is about 100 (e). Settings and one game fit, no history. The larger 93C66 and 93C86 hold 512 and 2,048 bytes, but the ElCheapoSD card is listed with the 93C46 only (r, 1).
6. **CSW24 is tight in ROM.** After words, tables and leaves of one byte each, 34 blocks (69,632 bytes) remain for the program; about 66 KB are wanted (e). One byte a leaf costs at most 1/8 point per leaf (m); its effect on strength is not measured.
7. **Letters are 5 pixels high on the full board.** They can be read in the emulator's picture; on the small, dim screen of the real machine nobody has looked.
8. **Drawing is visible.** A whole screen takes 0.2 to 0.55 s (m). Redraw only what changes.
9. **cc65 2.19 returns the high byte of an EEPROM read in Y, not X,** so C sees a wrong number. A four-line way round it works in both emulators (m).
10. **The cartridge's extra address line** rests high on early machines and low on later ones (r, 2). It is not used here, which is one more reason to stay at 512 KB.

## Time of a search

The Lynx cannot address its cartridge: it picks one of 256 blocks and reads bytes in order. Two ways were tried.

- **Ask for each word list as it is needed**, with 16 KB of cache: 1.2 s, 13 s and 200 s for no blank, one and two, for the port and copying alone (a model run on real searches). Dropped.
- **Turn the search round:** the words are laid out so that reading only goes forward, and 16 starting squares wait for their lists at once. Written in assembly and timed:

| Gearlynx, seconds | positions | mean | 90% | worst |
|---|---|---|---|---|
| CSW24, no blank | 655 | 2.23 | 3.52 | 5.67 |
| CSW24, one blank, 26 letters | 109 | 11.27 | 20.24 | 30.42 |
| CSW24, one blank, 12 letters | 80 | 8.51 | 14.58 | 22.30 |
| CSW24, two blanks, 26 letters | 5 | 57.64 | 88.32 | 88.32 |
| CSW24, two blanks, 12 letters | 27 | 25.43 | 44.83 | 66.10 |
| NWL23, no blank | 649 | 1.87 | 2.99 | 6.59 |
| NWL23, one blank, 26 letters | 117 | 9.75 | 16.48 | 26.04 |
| NWL23, two blanks, 12 letters | 21 | 20.54 | 36.94 | 38.14 |

The rows come from different sets of games, so compare them loosely. Each result was compared with the best equity of the finished 68000 engine. The few that differ (1 in 655, 1 in 109, 1 in 649; 9 in 854 in longer Handy runs) are too low because the test data stops at 199 starting squares: all 9 of the Handy ones have exactly 199. The game must allow more.

**Not in these times:** preparing the turn (0.5 to 1.5 s, e) and reading back the word itself (0.2 to 0.3 s, e). Empty boards and turns with an empty bag were not timed.

**A game (e):** about 11 turns without a blank and 1 or 2 with one: 50 to 60 s a side. 5 minutes is enough unless both blanks come at once late on a short clock; 10 and 25 are easy.

## Screen

All pictures were drawn by the machine from `samplepos`; both emulators give the same pixels.

- `pictures/across.png`: above, the full board of 6 pixel squares with seven lines of plays; below, 9 by 9 squares of 11 pixels and a small map.
- `pictures/turned.png`: the Lynx held upright, 102 by 160.
- `pictures/scene*_{a,t,z}.png`: the same at real size (across, turned, zoomed).

*Suggestion:* the full board across, zooming in while a word is laid. Turned has room for long plays, tile values and larger rack tiles, but the pad is then used sideways. Across, a play too long for its line has its score on the next; one of about 12 letters or more must also be broken, which is not done. Tile values fit only on the turned rack. Light colours and labels on the premium squares were not drawn; at 6 pixels labels will not be readable (e).

## Buttons (proposal, not tried)

Pad: move. A: lay the next letter, or choose. B: take back. Option 1: change direction. Option 2: zoom. Pause: menu (play, shuffle, exchange, pass, options). Laying a tile needs a letter picked from the rack, so the rack needs a cursor of its own.

## Emulators

- **Handy** (zlib licence): 130 to 200 times real speed; for the robot. Its times are 10 to 25% too low.
- **Gearlynx** (GPL 3): 20 to 30 times; models waits, screen and refresh; for times and as the cross-check.

No boot ROM is used: the start is emulated or the loader is unpacked by the test program. The encrypted loader is the free one that comes with cc65.

## Sources

1. atarilynxvault.com/pages/sd-flash-carts-for-atari-lynx
2. atarilynxvault.com/pages/atari-lynx-hardware-notes, and AtariAge, "AUDIN, reality and emulators"

## To build

`emu/build.sh`, then `build.sh` (`DICT=NWL23` for the other lexicon) and `shots.sh`. Timing: `build/bench_g build/trial_CSW24.lnx build/CSW24.pos 0`. The test positions come from `host/sweep.c`; it needs `build/engine_*.c`, a patched copy of the 68000 engine that no script makes yet.
