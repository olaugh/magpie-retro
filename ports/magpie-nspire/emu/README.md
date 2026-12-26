# A machine for the TI-Nspire CX II port

`nsx` runs a program built for the calculator's processor (ARM926EJ-S, ARMv5TE, ARM and Thumb) without a calculator, counts the cycles it
takes, keeps the picture it draws, holds keys down, and lets `common/tools/robot.c` play whole games through it. It is no emulator of the
calculator: no operating system, no Ndless, no hardware registers. A program reaches the outside only through the hooks below.

    make [COMMON=/path/to/common]       # build/nsx. COMMON is ../../common from here
    make test                           # all the checks, about 20 s; needs qemu-system-arm

## What a program must be

- A 32-bit little endian ARM ELF executable linked at fixed addresses inside the RAM: 64 MB at `0x10000000` (`-ram`, `-base`).
  `guest/emu.ld` links at `0x10000000`; `--defsym=ORG=0x...` puts it elsewhere. Keep the symbols: the robot and the profile need them.
- It starts in ARM or Thumb, as bit 0 of the entry address says, with `r0` = start and `r1` = end of the free RAM, `sp` = end of the RAM (the stack
  has the megabyte above `r1`), `lr` = an address that ends the program with `r0` as its code when jumped to. Memory not loaded is 0.
- There are no interrupts and no supervisor mode; `cpsr` reads as user mode. A load, store or jump outside the RAM, a misaligned
  one, or an instruction ARMv5TE does not have stops the program with its address and function named (`nsx` returns 3).

## The hooks

`svc #n`, arguments in `r0`-`r3`, the answer in `r0` (and `r1`); all other registers and the flags stay.

| n | arguments | answer |
|---|---|---|
| 0 | code | ends the program |
| 1 | character | printed |
| 2 | address, length | printed |
| 3 | | sleeps to the start of the next frame (60 a second); its number |
| 4 | | the keys held now, 64 bits; `nsx k` and the robot use the low 8 as `app.h` has them: up 1, down 2, left 4, right 8, B 16, C 32, A 64, start 128 |
| 5 | | the frame's number |
| 6 | | ticks, 32768 a second |
| 7 | | cycles, 64 bits (only here) |
| 8 | 320 x 240 pixels, RGB 565 | copied to the screen |
| 9 | file name | its size, -1 if there is none |
| 10 | file name, address, length, offset | bytes read, -1 |
| 11 | file name, address, length | bytes written, -1; needs `-w` |
| 12 | | code was changed in memory: decode it again, empty the caches. Without this changed code is not noticed |
| 13 | microseconds | sleeps |

File names have no directory: they are looked for in `-dir`.

`guest/nspsys.h` declares these as C functions; `guest/sys_emu.c` is the one file that knows the numbers. On the calculator the same functions
would come from a `sys_ndless.c` in its place, with Ndless's own startup instead of `guest/start.s`. Read in the Ndless sources, not
tried: `sys_blit` = `lcd_blit(p, SCR_320x240_565)` after `lcd_init(SCR_320x240_565)`; `sys_keys` = `isKeyPressed(...)` for each key;
`sys_file_*` = `fopen` and so on; `sys_sleep` = `msleep`, in thousandths; ticks from the 32768 Hz timer `msleep` uses. `sys_cycles` has
nothing there. `guest/rt.s` has the division, 64-bit and memory routines clang calls (there is no compiler-rt for this processor here);
the port may use it on the calculator too.

## nsx

    nsx [options] PROGRAM.elf [commands]          no commands: runs until the program ends and returns its code

| command | |
|---|---|
| `f N`, `x S` | runs N frames, S seconds |
| `e` | runs until the program ends |
| `k KEYS N` | holds keys (`U D L R B C A S`, or `#hex`) for N frames, then 4 without |
| `h KEYS` | holds from now on (`h ''` lets go) |
| `s FILE.ppm` | saves the screen |
| `b`, `w`, `l A` | prints a byte, 16 or 32 bits. An address is a symbol, `symbol+n` or hex |
| `d A N` | N 16-bit numbers |
| `u A VALUE N` | runs until the byte is VALUE (hex), at most N frames |
| `S FILE` | writes the symbols as the robot reads them |
| `R LEX LVS GAMES SEED` | the robot: whole games, every play, endgame and simulation checked. 0 if nothing was wrong. The program's symbols are passed by themselves |

`-time` prints guest time, cache misses and speed; `-prof N` the functions the time went to, looked at every N cycles; `-q` drops what the program
prints. The robot's own settings (`JUDGE`, `PIC`, `THINK`, `CLOCK` ...) come from the environment as for `gx`:

    nsx -dir $C/build build/mini.elf f 95 R $C/build/NWL23.gen.lex $C/build/NWL23.gen.lvs 1 5

`mini.elf` (`test/mini.c`) is the whole game with the plainest console layer, to prove the harness; it is not the port. The robot needs
the globals `app.h`, `game.h`, `sim.h` name, not `static`, in the ELF's symbols, and a layout of `Game` as clang gives it (it is: `align` 1, little endian).

`nspemu.h` is the same as a C library, for other robots: `emu_new`, `emu_load`, `emu_keys`, `emu_frames`, `emu_sym`, `emu_r8` ...

## Time

Guest time is cycles / 396 MHz (`-mhz`). Sleeping costs nothing here, so a game runs at 40 to 90 times the calculator's speed; pure computation
runs at 2 to 4 times. Everything is deterministic.

The core: one instruction a cycle, plus: shift by a register 1; load, then use 1 (bytes and halfwords 2; also one instruction later 1); load with a shifted
offset 1; LDM and STM a cycle a register, at least 2; MUL 2, long multiplies 3, 2 more with flags; 16-bit multiplies 1; the use of a product in the next
instruction 1, unless a multiply adds it; taken branches and BX 3, loads of the pc 5, LDM with pc 4 more than its registers. There is no branch prediction. These follow
GCC's `arm926ejs.md` (branches apart: it does not model them) and otherwise what is remembered of ARM's manual, which was not at hand. `test/cyc.py` lists what is assumed, one line each.
An interlock is counted from the instructions before it in memory, whether or not their conditions held.

The caches: 16 KB code, 8 KB data, 4 ways, lines of 32 bytes: the cache type register Firebird returns, as is 396 MHz for the CX II. Assumed: write back,
lines taken on reads only, replaced round robin, a write buffer of 4. `-ikb 0 -dkb 0`: never a miss.

**Guesses**, for want of a calculator to measure: the RAM (`-lat` 40 cycles to the first word of a line, `-word` 4 for each further one, `-wr` 20 for a
single write), a file's bytes (`-disk` 100 cycles each), a hook (`-svc` 100). Page table walks are not counted unless `-tlb 4096` (or whatever a page
is) is given. The picture: `-blit 2` turns it pixel by pixel as Ndless does for screens mounted on edge, about 4 ms; 1 copies it straight; 0 is free.
Run what matters with, say, `-lat 80 -word 8` too before believing a time.

## What is checked

`test/gen.py` makes random instructions of every class of ARMv5TE, ARM and Thumb; `test/check.c` runs each with 24 sets of registers, and registers, flags and
memory must come out as in qemu's ARM926 (`test/compare.sh SEED N`). `test/prog.c` is ordinary C at four optimizations. Not compared: what the
architecture leaves undefined, coprocessor instructions (there are none here), misaligned access. The timing has nothing to be compared with: `cyc` and `mem` only show that the model
does what is written above.
