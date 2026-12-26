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
| `magpie-psp` | PSP | trial |
| `magpie-wii`, `magpie-lynx` | Wii, Atari Lynx | in progress: `STATUS.md` in each |
| `magpie-sms` | Master System, Game Gear | screens only |
| `magpie-nspire` | TI-Nspire CX II | parked; its compact word map is in `wmp/` |

All tests so far ran in emulators, not on real machines.

## Building

Each folder has its own `README.md` or `DESIGN.md` and `Makefile` or `mk.sh`. Not in Git, and needed beside these folders:

- `tools-dl/`: compilers, emulators and libraries, named in each port's documents;
- `words/` in some ports: made from the lexicon files in `/data` by `tools/words.sh`.

Some scripts still hold absolute paths of the machine they were written on.
`collect-ports.sh` copies the sources here from the working folders; it takes only listed kinds of file.
The letters of the larger tiles come from Inter (SIL Open Font License, `*/dxtiles/Inter-LICENSE.txt`).
