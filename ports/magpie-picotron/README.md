# MAGPIE for Picotron

<img src="pictures/your-turn.png" width="480" alt="MAGPIE on Picotron: your turn">

A Lua port of MAGPIE for [Picotron](https://www.lexaloffle.com/picotron.php), Lexaloffle's fantasy workstation. Play against MAGPIE or watch it play itself, with clocks and a review of each turn afterwards.

## Carts

`tools/mkcart.sh` (below) makes `carts/magpie-nwl23.p64` (22.9 MB) and `carts/magpie-csw24.p64` (27.6 MB). Like the other ports, the finished carts are not in Git. They hold MAGPIE's word graph (`.kwg`), leaves and PAT tables as data, not a plain word list.

Copy a cart into Picotron's drive (on macOS `~/Library/Application Support/Picotron/drive`), then in Picotron's terminal type `load magpie-nwl23.p64` and press Ctrl+R, or double-click it in the file navigator. Arrow keys or the mouse choose in the menu; Enter starts.

## What is in it

- `game/engine.lua`: move search: score, leaves with the pool shift at weight 1.2, the pre-endgame table, MAGPIE's tie order
- `game/pat.lua`: PAT, MAGPIE's defensive term
- both follow MAGPIE main at `58905d4`
- `game/rules.lua`: the game without drawing; `game/ui.lua` drawing; `game/game.lua` menu, input, clocks, review; `game/main.lua` the cart's entry
- data, in the cart: `kwg`, `m` (letters below each node), `su` (letters anywhere below), `lvr` (leaves by rank), `rtc`/`rts` (PAT run tables), `ut` (utility), and `patdata.lua` (PAT weights, made by `tools/dump.c`)

Clocks add up whole seconds of `stat(86)`, because `time()` runs slow when frames overrun. The search runs in a coroutine and yields on `stat(1)`. Overtime costs 10 points for each minute begun. Six scoreless turns end the game. When the clock allows, MAGPIE runs two-ply simulations (`game/sim.lua`) and solves endgames (`game/endgame.lua`).

Each lexicon saves its game separately: NWL23 in `/appdata/magpie.pod`, others in `/appdata/magpie_<lexicon>.pod`.

**Known gap:** CSW24's `.pat` sets `exact_fresh_runs`, which `pat.lua` does not implement. It uses the older approximation (the hook flexibility of the tile facing the triple-word square), so with CSW24 the PAT term can differ from desktop MAGPIE when a run of new tiles faces a TWS. NWL23 does not use that option. `tools/cmp.py` has been run against desktop MAGPIE for NWL23 only.

## Building

    tools/mkcart.sh <MAGPIE checkout> NWL23     # or CSW24

The checkout should be MAGPIE `58905d4`, with its `./download_data.sh` run (it fetches the lexica, leaves, PAT and pre-endgame tables from MAGPIE-DATA). The script needs a C compiler and Picotron (`PICOTRON=` its binary; the macOS app by default). It compiles `tools/dump.c` against MAGPIE's sources, writes the tables to `build/<lexicon>`, converts them to Picotron userdata in headless Picotron (`tools/pack.lua`), packs the cart and copies it to `carts/`. About a minute for each lexicon. A fresh checkout and download give the same tables, byte for byte, as the carts built before this port came here.

## Tools

- `tools/play.py <home> <prefix> <step>...`: drives the real game in headless Picotron and takes pictures (`CART=<file.p64>` plays a cart)
- `tools/wintest.py <home> <seconds> [cvc]`: opens a window and measures the frame rate (`CART=` as above). On the M2, 27 December 2026: 60 fps in the menu, on your turn and while dragging; drawing drops to about 30 fps while MAGPIE thinks, updates stay at 60
- `tools/gen.lua` + `tools/cmp.py`: self-play positions compared with desktop MAGPIE (`MAGPIE=` a checkout with `bin/magpie` built, `LEX=`)
- `tools/games.lua`: whole games through `rules.lua`, checked as they go; `tools/timing.lua`, `tools/want.lua`: turn times on the virtual clock of `sim/`
- the desktop scripts run under `sim/picosim` and read `build/<lexicon>` (`PICO_DATA=` another folder)

`sim/` is picosim: Picotron's Lua run natively under a virtual clock, with each opcode's cost measured on Picotron 0.2.1b (see `sim/README.md`). It includes the Lua 5.4.8 source (MIT licence), changed only in `lvm.c` and `llex.c`.

## Pictures

<img src="pictures/two-computers.png" width="320" alt="MAGPIE playing itself"> <img src="pictures/review.png" width="320" alt="Review of a game"> <img src="pictures/exchange.png" width="320" alt="An exchange">
