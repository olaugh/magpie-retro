# MAGPIE on retro machines

A crossword game with a strong computer opponent and proper analysis afterwards, written for old consoles and computers. It brings the ideas of [MAGPIE](https://github.com/jvc56/MAGPIE) to them: a full tournament dictionary, a complete search for plays, leave values, and Monte Carlo simulation on the machine itself.

<table>
<tr><td align="center" valign="top" width="33%"><img src="docs/pictures/genesis.png" width="270" alt="MAGPIE on the Sega Genesis"><br>Sega Genesis</td><td align="center" valign="top" width="33%"><img src="docs/pictures/snes.png" width="270" alt="MAGPIE on the Super NES"><br>Super NES</td><td align="center" valign="top" width="33%"><img src="docs/pictures/gameboy.png" width="270" alt="MAGPIE on the Game Boy Color"><br>Game Boy Color</td></tr>
<tr><td align="center" valign="top" width="33%"><img src="docs/pictures/nes.png" width="270" alt="MAGPIE on the NES"><br>NES</td><td align="center" valign="top" width="33%"><img src="ports/magpie-tg16/pictures/game-dark.png" width="270" alt="MAGPIE on the TurboGrafx-16"><br>TurboGrafx-16</td><td align="center" valign="top" width="33%"><img src="ports/magpie-neogeo/pictures/game-board-large-light-x3.png" width="270" alt="MAGPIE on the Neo Geo"><br>Neo Geo</td></tr>
<tr><td align="center" valign="top" width="33%"><img src="ports/magpie-jaguar/pictures/heat-map-x3.png" width="270" alt="MAGPIE on the Atari Jaguar"><br>Atari Jaguar</td><td align="center" valign="top" width="33%"><img src="ports/magpie-n64/pictures/turn_3d.png" width="270" alt="MAGPIE on the Nintendo 64"><br>Nintendo 64</td><td align="center" valign="top" width="33%"><img src="ports/magpie-psx/pictures/turn_light.png" width="270" alt="MAGPIE on the PlayStation"><br>PlayStation</td></tr>
<tr><td align="center" valign="top" width="33%"><img src="ports/magpie-gamecube/pictures/simulation.png" width="270" alt="MAGPIE on the GameCube"><br>GameCube</td><td align="center" valign="top" width="33%"><img src="ports/magpie-dos/pictures/pc5150-CGA320-game-dark.png" width="270" alt="MAGPIE on the IBM PC 5150, CGA"><br>IBM PC 5150, CGA</td><td align="center" valign="top" width="33%"><img src="ports/magpie-dos/pictures/pentium-S1024-sim-dark.png" width="270" alt="MAGPIE on the Pentium MMX, DOS"><br>Pentium MMX, DOS</td></tr>
<tr><td align="center" valign="top" width="33%"><img src="ports/magpie-68k/pictures/st_highlight_game.png" width="270" alt="MAGPIE on the Atari ST"><br>Atari ST</td><td align="center" valign="top" width="33%"><img src="ports/magpie-68k/pictures/amiga-review-interlaced-light.png" width="270" alt="MAGPIE on the Amiga"><br>Amiga</td><td align="center" valign="top" width="33%"><img src="ports/magpie-psp/pictures/turn.png" width="270" alt="MAGPIE on the PSP (trial)"><br>PSP (trial)</td></tr>
</table>

## What it does

- **Plays with a full dictionary**, NWL23 or CSW24, and finds every legal play.
- **Reviews your game**: each turn is graded against the best plays, and can be simulated with win percentages.
- **Shows heat maps** of where the replies land, on the machines that have the colors or patterns for it.
- **Plays weaker on purpose**, on most machines: rated opponents who miss words the way people do.
- **Fits each machine**: gamepad on consoles, keyboard and mouse on computers, light and dark boards, clocks, saved games.

Not every port has every feature.

## The ports

| Machine | Folder | State |
|---|---|---|
| Sega Genesis | [`magpie-retro/play`](ports/magpie-retro/play) | playable |
| Super NES | [`magpie-snes`](ports/magpie-snes) | playable |
| Game Boy (Color) | [`magpie-gameboy`](ports/magpie-gameboy) | playable |
| NES | [`magpie-nes`](ports/magpie-nes) | playable, behind the others in features |
| TurboGrafx-16 / PC Engine | [`magpie-tg16`](ports/magpie-tg16) | playable |
| Neo Geo | [`magpie-neogeo`](ports/magpie-neogeo) | playable |
| Atari Jaguar | [`magpie-jaguar`](ports/magpie-jaguar) | playable |
| Nintendo 64 | [`magpie-n64`](ports/magpie-n64) | playable, tiles in 3D |
| PlayStation | [`magpie-psx`](ports/magpie-psx) | playable, tiles in 3D |
| GameCube | [`magpie-gamecube`](ports/magpie-gamecube) | playable; the opponent simulates during the game |
| IBM PC 5150 and Pentium MMX, DOS | [`magpie-dos`](ports/magpie-dos) | playable, Hercules and CGA to 1024 x 768 |
| Atari ST and Falcon, Amiga | [`magpie-68k`](ports/magpie-68k) | playable |
| Wii | [`magpie-wii`](ports/magpie-wii) | in progress |
| Atari Lynx | [`magpie-lynx`](ports/magpie-lynx) | in progress, not playable yet |
| Picotron | [`magpie-picotron`](ports/magpie-picotron) | playable in Picotron |
| PSP | [`magpie-psp`](ports/magpie-psp) | trial |
| Master System, Game Gear | [`magpie-sms`](ports/magpie-sms) | screens only |
| TI-Nspire CX II | [`magpie-nspire`](ports/magpie-nspire) | parked |

**"Playable" means in an emulator.** A robot plays whole games there and checks the screen and every move. None of the ports has been tried on a real machine yet.

## Building

The ports are offered as source only, without finished cartridges or discs. [`ports/README.md`](ports/README.md) says what is needed besides this repository (compilers, emulators, word data) and how the folders depend on one another. Each port's `README.md` or `DESIGN.md` has the rest, with measurements and the reasons for its decisions.

## What else is here

| | |
|---|---|
| [`ports/common`](ports/common) | the engine, rules, review and simulation that many ports share |
| [`historical`](historical/README.md) | tools and patches for running old Scrabble engines and games: Crab, Monty, Quackle, Macondo and others. No old software itself |
| [`docs/GENESIS-ENGINE.md`](docs/GENESIS-ENGINE.md) | the first Genesis engine, where this repository began, with its cycle-counting tests |
| [web page](https://olaugh.github.io/magpie-retro/) | that first engine playing against itself, in the browser |

## Credits

- Algorithms and the original program: [MAGPIE](https://github.com/jvc56/MAGPIE)
- KWG and KLV formats: [Wolges](https://github.com/andy-k/wolges)
- Tile letters on the larger screens: [Inter](https://rsms.me/inter/), SIL Open Font License
