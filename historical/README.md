# Running historical Scrabble programs

Tools and patches that let old engines and games run again: builds, emulator helpers, line adapters, a referee, and records of the faults found.
**No historical program, machine ROM, system disk or word list is here.** Each engine's `README.md` says what is needed, where it came from and its hash.

| Folder | What |
|---|---|
| `engines/` | per engine: how to build and run it, adapters to one line protocol, `BUGS.md` |
| `patches/` | changes to historical sources, one reason each; originals are never changed |
| `automation/` | playing programs through their own screens; `referee/` runs matches |
| `emulators/`, `toolchains/` | a headless Archimedes and ARM2, compilers for RISC OS, SunOS and 4.3BSD builds |
| `machines/` | Windows 3.11, Windows XP and 3dfx machines, all without a network card |
| `tests/` | checks of the above |

Left out on purpose: ACBot and what is derived from its source (James A. Cherry's permission is needed first), and native re-creations of Maven. Some scripts and documents mention them, or files under `original/` and `disk-images/`, which are not here either. `automation/referee/players.py` lists players whose programs must be built or supplied first.
