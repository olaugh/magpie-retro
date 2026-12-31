# MAGPIE for PICO-8

A port of MAGPIE's static player for PICO-8, with look-ahead at the end of the game. Two cartridge sets, NWL23 and CSW24. The cartridges hold the word list, so they are built locally and not kept in Git.

## Building
Needs the Picotron port's tables first (`../magpie-picotron/tools/mkcart.sh <MAGPIE> NWL23`, or `CSW24`) and Python with numpy and scipy:

    MAGPIE=<checkout with its data> python3 data.py    # data cartridges and consts_<lex>.lua
    python3 cart.py                                     # the game cartridge

`LEX=CSW24` in front picks CSW24. Everything lands in `build/`: put `nwl*.p8` in a folder with `magpie_nwl.p8` renamed to `magpie.p8` (`csw` likewise) and open that.

Playing: arrows move, X places or confirms, O goes back or opens the menu (exchange, shuffle, leave game).
With a keyboard, type letters, Enter plays, Backspace takes back, Tab shuffles, - exchanges. The mouse also works.

## Files
- `engine.lua` loading and move search; `game.lua` rules, drawing, input
- `data.py` writes the data cartridges, `cart.py` the game cartridge, both into `build/`. CSW24's own weights that sit in the engine's code are put in by `cart.py`.
- `sim/`: PICO-8 in native code on PICO-8's clock, and the tests of thinking longer (see `sim/README.md`)

## Tests (headless; add LEX=CSW24 for that list)
- `games.sh <seed> ...` whole computer games: tiles counted, frames and memory watched
- `play8.py <prefix> <step> ...` drives the real game by pad, keys or mouse and takes pictures (`PICO8=` its binary)
- `tokens.py <files>` counts tokens (limit 8,192)

## Limits
- Memory: 2,048 KB. CSW24 peaks at 1,887. Half the short leaves sit at 0x8000 and the utility table at 0.
- Leaves of 5 and 6 tiles are worked out from smaller ones; some defensive details are simplified too.
  Together that costs about 0.03 points a turn against exact MAGPIE (racks without a blank: 4,020 NWL23 positions, 622 CSW24).

## End of the game (2026-12-28)
With 5 or fewer tiles in the bag `choose` in `game.lua` plays on to the end from the best static plays (16 with 0-2 in the bag, else 9), on a copy of the position (`st`, `set`), using the game's own `commit`.
- Bag empty: the other side's 3 best answers are each played out. Otherwise: once for each unseen tile that may come next; after each round the best 9 less one for each tile in the bag go on. MAGPIE never uses the real hidden tiles.
- The static rating counts as one round for each tile in the bag: it steadies the choice while there are few rounds.
- A win counts 40 points more than a loss. The numbers in the list of plays are then (mostly) the change in the final lead, with that bonus.
- At most a quarter of the clock that is left goes to one turn (30 s with no clock); then the best so far is played.
- `tick` puts the real position back before each frame is drawn.
- Gain over static play on such a turn, the cartridge's own code in `sim`, judged by full MAGPIE playing on to the end (`sim/late`), NWL23, with standard errors:
  1 in the bag +8.3 points (1.5), wins +2.2% (1.3); 2 in the bag about +9 (1.3), wins +2% (0.9), both with 800 s left;
  3-5 in the bag, 187 new positions: +1.9 points / +1.0% wins with 120 s left, +2.6 (0.7) / +1.8% (0.5) with 240 s, +3.0 (0.7) / +2.2% (0.6) with 1,000 s.
- CSW24, 3-5 in the bag (235 positions): +1.6 / +2.3 / +3.2 points and +0.0 / +0.3 / +0.8% wins (0.4) with 120 / 240 / 1,000 s; 1 in the bag about +8, 2 about +6.
- Tried and left out: simulating with more in the bag. 6-8: no clear gain. 9 and up: about 0.25 points a turn at best for 1-2 minutes of thinking (`sim/mid`, 415 positions).
- Memory, checked at the fullest moment: up to 1,887 KB of 2,048 (CSW24), 1,566 (NWL23). That is the ordinary search with a rack of 7 different tiles, not the look-ahead (up to 1,652).
- 8,190 of 8,192 tokens used.
