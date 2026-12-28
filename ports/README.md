# MAGPIE on old machines

Every port, side by side, because they share code by relative path. `common/` holds the engine, the rules, the review and the simulation; each `magpie-*` folder holds one machine.

| Folder | Machine | State, 26 December 2026 |
|---|---|---|
| `magpie-retro` | Sega Genesis (`play/`; the older engine and its tests are at the top of this repository) | plays, robot tested |
| `magpie-snes`, `magpie-gameboy` | SNES, Game Boy (Color) | plays, robot tested |
| `magpie-dos` | IBM PC 5150 with 640 KB; Pentium MMX | plays, robot tested |
| `magpie-68k` | Atari ST and Falcon, Amiga | plays, robot tested |
| `magpie-tg16`, `magpie-neogeo`, `magpie-jaguar` | TurboGrafx-16, Neo Geo, Jaguar | plays, robot tested |
| `magpie-n64`, `magpie-psx`, `magpie-gamecube` | Nintendo 64, PlayStation, GameCube | plays, robot tested |
| `magpie-nes` | NES | plays; needs adapting to the present `common/` |
| `magpie-picotron` | Picotron (fantasy workstation), in Lua | plays, robot tested in headless Picotron |
| `magpie-psp` | PSP | trial |
| `magpie-wii`, `magpie-lynx` | Wii, Atari Lynx | in progress: `STATUS.md` in each |
| `magpie-sms` | Master System, Game Gear | screens only |
| `magpie-nspire` | TI-Nspire CX II | parked; its compact word map is in `wmp/` |

All tests so far ran in emulators, not on real machines.

## Building

Each folder has its own `README.md` or `DESIGN.md` and `Makefile` or `mk.sh`. Not in Git, and needed beside these folders:

- `tools-dl/`: compilers, emulators and libraries, named in each port's documents;
- `words/` in some ports: made from the lexicon files in `/data` by `tools/words.sh`.

- `common/build/`: made by `common/tools/mklex.cpp` (word graph and leaves, from `/data`) and `common/tools/mkwk.cpp` (tables of the weaker players, which also reads a word feature file that is not here). The ports with a `common` folder of their own want `nerf_NWL23.h` and `nerf_CSW24.h` in its `build/`.

From a fresh clone with these files supplied, the Genesis, Jaguar, Neo Geo and GameCube programs come out byte for byte as in the working folders. The others have not been tried from a clone.
To do: `magpie-neogeo/build/{CSW24,NWL23}.bank` (the words in the cartridge's banks) have no rule in its Makefile yet.

Some scripts still hold absolute paths of the machine they were written on.
`collect-ports.sh` copies the sources here from the working folders; it takes only listed kinds of file.
The letters of the larger tiles come from Inter (SIL Open Font License, `*/dxtiles/Inter-LICENSE.txt`).
