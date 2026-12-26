# TI-Nspire CX II: what a program has to know

Read from two sources, both in `../tools-dl/nspire-sdk/`:

* `ndless/`: github.com/ndless-nspire/Ndless at 37d61aa (6 November 2026; r2023). Paths below start inside it; `res/` stands for `ndless/src/resources/`, `sdk/` for `ndless-sdk/`.
* `firebird/`: github.com/nspire-emus/firebird at f75e590 (1 November 2026). Paths start with `fb/` for `firebird/core/`.

**Nothing here was tried on a calculator or in Firebird.** Each fact is what the named lines say. Where something is a guess or comes from memory, it says so.
What was run is in the last chapter. The freetype submodule was not fetched (it is not on GitHub and we do not need it).

## 1. The .tns file

**What the calculator does.** Ndless hooks the place where the OS would say "format not recognized" (`res/ploaderhook.c:433-444`, `res/install.c:195-200`), so a file
the OS does not take for a document of its own reaches Ndless. It looks at the first 4 bytes (`res/ploaderhook.c:305-340`):

| first bytes | format | loader |
|---|---|---|
| `Zehn` | Zehn, the one to use | `res/zehn_loader.cpp:86-317` |
| `PRG\0` | the first 20 KB are searched, word by word, for a Zehn header, which is then loaded alone (`res/ploaderhook.c:76-111`). Without one the raw file is run from byte 4 | the same |
| `bFLT` | uClinux flat file, big endian header, no gzip, no shared libraries | `res/bflt.c:49-60, 70-150` |

The SDK always puts a loader of its own in front (`sdk/bin/make-prg`, `sdk/tools/zehn_loader`), for Ndless versions that knew no Zehn. No CX II Ndless is that old.
We put 12 bytes in front (`PRG\0`, `mov r0,#1`, `bx lr`), so our files go the way every SDK program goes; `mktns.py --bare` leaves them out.

**Zehn** (`sdk/include/zehn.h`, public domain), little endian, 8 words: `Zehn`, 1, file size, relocations, flags, bytes of extra data, memory size, entry offset.
Then the relocations, the flags (both one word: type in the low 8 bits, value in the high 24), the extra data (strings; a multiple of 4), the image.
Memory size counts the header and tables too: image and bss get `memory - (header + tables + extra)` (`zehn_loader.cpp:120`); what the file lacks is zeroed (163).

Relocations (`zehn.h:34-41`, `zehn_loader.cpp:269-310`): 0 add the load address to the word there; 1 the same for a GOT up to 0xFFFFFFFF; 2 set the word to 0; 3 (must be first) the image is zlib
compressed; 4 some relocation is unaligned. Offsets have 24 bits: **relocated words must lie in the first 16 MB**. An unknown type stops the loading.

Flags (`zehn.h:55-71`, `zehn_loader.cpp:171-243`): 0-3 oldest and newest Ndless version (times 10) and revision, 4 colour, 5 clickpad, 6 touchpad, 7 32 MB, 8 name, 9 author, 10 version, 11 notice
(shown when the file is opened with CAT held, 246), 12 "runs on HW-W", 13 "uses lcd_blit" (information only).

**CX II support is flag 12.** No flag bears the CX II's name. Without flag 12 the CX II shows a warning box and runs the program in a compatibility mode: another frame buffer, other LCD timing,
the LCD controller unmapped (`ploaderhook.c:385-386`, `lcd_compat.c:219-286`). genzehn sets it when the program uses `lcd_blit` (`sdk/tools/genzehn/genzehn.cpp:385-414`), so using `lcd_init`/`lcd_blit` and declaring it belong together.
We also set the oldest Ndless to version 52 revision 2016 (below).

**There is no flag for the clock.** `set_cpu_speed` returns 0 and does nothing on the CX II (`sdk/libndls/set_cpu_speed.c:25-27`). A program runs at whatever the OS has set.

**Memory and position.** The image goes to a `malloc` of the OS heap (`zehn_loader.cpp:122`, `res/emu.c`), and `malloc` "doesn't always return a correctly aligned (8 bytes) pointer"
(`sdk/libsyscalls/stdlib.cpp:109`). **So the image may start 4 past a multiple of 8**, and no alignment above 4 asked of the compiler or linker holds. ldrd/strd to static data would be wrong;
our build refuses any. Memory from `ns_alloc` is aligned to 32.

**Starting** (`ploaderhook.c:234-424`): stack grown to 128 KB (166-228; a table says on which OS, and all CX II ones are in it); interrupts masked (342); waits for the keys to come up (343);
screen saved (346-355); watchdog off (382); LCD hardware cursor off (388-394); caches cleaned (396); then `int entry(int argc, char **argv)`, ARM state, svc mode, `argv[0]` the full path of the .tns (367).
On return the screen is put back (407-408), keys awaited again, interrupts restored, memory freed. **0xDEAD as a result means "could not run"** (414) to Ndless: never return it.
The SDK's own start code is `sdk/system/crt0.S` (saves r4-r12 and lr, standard files, constructors, main, exit); ours is `sdk/start.S` in this folder.

**System calls** (`res/ints.c:42-121`): `swi N`, arguments and result as for a C function, up to 4 (`sdk/include/syscall.h:7-76`). Numbers in `sdk/include/syscall-list.h`: 0-376 are functions of the OS, found through
a table for each OS version; 0x200000 + n are Ndless's own (411-426); 0x800000 + n gives the address of an OS variable. The handler works only from svc mode, and destroys lr (47).
A Thumb swi holds 8 bits only, so call from ARM code. One system call may call another, no deeper (56, 118-120).

**How the SDK links**: arm-none-eabi-gcc, `-mcpu=arm926ej-s`, `ld --emit-relocs -T sdk/system/ldscript` at address 0 (`sdk/bin/arm-none-eabi-ld.gold`, `sdk/bin/nspire-gcc`), then genzehn turns R_ARM_ABS32 and R_ARM_TARGET1 into type 0 and leaves the pc-relative ones (`genzehn.cpp:505-529`).
genzehn needs boost and the SDK newlib and libstdc++, so we do without: see 5.

## 2. Screen, keys, clock, files, memory, idling

**Screen.** 320x240, RGB565, rows from the top, no gaps. `lcd_init(type)` is Ndless call 15, `nl_lcd_blit(type)` call 13 gives the address of a function `void f(const void *picture)`; type 0 is `SCR_320x240_565`.
On the CX II the function is a plain `memcpy` of 153,600 bytes to the address in LCD register 0xC0000010 (`res/syscalls.c:126-129, 174-200`), since `is_hww` is false for all its OS versions (zeros in `lcd_compat.c:15-31`, used at 322).
`lcd_init` sets only the pixel format in 0xC0000018 bits 1-3 (`syscalls.c:212-289`): 6 for 565, 4 for 555, 3 for 8 bits with the palette at 0xC0000200 (two 15-bit colours a word). `lcd_init(-1)` before leaving. There is no double buffer: draw in RAM, blit the finished picture.
Type 4 (8 bits) moves half the bytes; whether the CX II shows it right is not said anywhere we read, so 565 is the safe choice.

*Do not give the LCD another address.* The panel is really 240x320 and scanned so (320 lines: `install.c:163-165`), and yet the frame at 0xA8000000 is laid out 320x240 (`fb/mem.c:263-264`, `lcd.c:201-273`). The compatibility mode has to reprogram the panel to show a buffer in ordinary RAM.
From memory, not from these sources: that memory turns the picture in hardware. Writing at the address found in 0xC0000010 is what Ndless does; pointing the controller elsewhere is not.

The LCD controller is a PL111 with a frame-end bit in 0xC0000020 (cleared through 0xC0000028; `fb/lcd.c:306-325, 345-350, 408-411`), so waiting for the frame's end may be possible if tearing shows. Untested; the SDK does not do it.

**Keys.** Halfwords at 0x900E0010 + 2 * row, 11 columns, 1 = down on CX and CX II (`sdk/libndls/isKeyPressed.c:11`, `fb/keypad.cpp:91-128`), scanned by the hardware all the time, so several keys at once can be read. Rows and bits: `sdk/include/keys.h` (public domain), **the last two numbers of `KEYTPAD_`**, the touchpad column.
Ours are in `sdk/nspire.h`. All 26 letters have keys of their own; the digits, enter, ret, esc, tab, del, shift, ctrl, menu, doc, var and so on too. ON is apart: bit 8 of 0x90140810, 0 = down (`on_key_pressed.c:25-27`, `fb/cx2.cpp:57-59`).

**The arrows are not keys but clicks on the touchpad**: system calls 75 and 76 (`sdk/libndls/touchpad.c`), which Ndless makes alike for both kinds of pad found in CX IIs, since r2016 (`res/syscalls.c:306-423`, commit ff7d23f). Registers 0-10: touched, nearness, x, y (big endian, y grows upwards), speeds, clicked.
Page 0x10 registers 4-7 give the largest x and y. Thirds of the pad make 8 directions and the middle (`touchpad.c:56-72`). It is read over a slow bus: once a frame. `any_key_pressed` watches the matrix and the click.

**Clock.** Three pairs of SP804 timers, at 0x90010000 (fast, and an error in Firebird: `fb/misc.c:586-587`), 0x900C0000 and 0x900D0000 (32768 Hz, `misc.c:643`, interrupts 18 and 19). The OS keeps its tick in the last one, which `msleep` borrows and gives back (`sdk/libndls/sleep.c:40-72`).
0x900C0000 is free: nSDL counts with it (disassembly of `SDL_systimer.o` in `sdk/lib/libSDL.a`: 10 to +0x80 to choose 32768 Hz, 0x82 to +8 for free running, reads +4, divides by 33 for milliseconds). So a tick is 1/32768 s; 1/60 s is 546.13.
nSDL is older than the CX II; Firebird has both timers there. In case the timer stands still on the real one, `ns_start` notices and time becomes the sum of the sleeps.

**Files.** System calls fopen, fread, fwrite, fclose, unlink, rename, stat, mkdir (0-3, 19, 20, 18, 15). All of them, and the touchpad's, have addresses for all 12 CX II systems (checked in `ndless/src/tools/MakeSyscalls/idc/`).
Call 297 `get_documents_dir` gives the documents folder with its slash (`ploaderhook.c:437`). The current folder is not the program's: take the folder from `argv[0]` (`enable_relative_paths.c` does the same through `NU_Set_Current_Dir`; two places of the SDK disagree on what that returns, `enable_relative_paths.c:30` and `stdlib.cpp:495`, so we make full paths).
Every file has a `.tns` ending ("all files have a .tns extension", `ploaderhook.c:258`; Ndless's own settings are `ndless.cfg.tns`): name a word list `NWL23.lex.tns`, a saved game `magpie.sav.tns`. `x.lex.tns` could be tied to a program in `ndless.cfg.tns` as `ext.lex=magpie`, and then opens it with the path as argv[1] (252-279).

**Memory.** 64 MB of SDRAM (`fb/flash.cpp:802-803`) shared with the OS. How much of the heap is free is not in the sources; Ndless itself takes blocks of 12 MB on 64 MB models for debugging (`res/emu.c:70-78`). Our lexicon and leaves (4.1 MB) are well inside. Always look at what `malloc` returns.
Data can go into the .tns (`.incbin`, after everything with pointers in it) or be read from files. The 256 KB at 0xA4000000 (`fb/mem.c:260-261`) are the OS's flash code's (`fb/coproc.cpp:66-71`): keep off.

**Idling.** "Wait for interrupt": `mcr p15, 0, r0, c7, c0, 4`; it wakes on a pending interrupt even though they are masked. `idle()` waits for the OS's tick (`sdk/libndls/idle.c`), whose rate the sources do not give; `msleep(ms)` halts for a chosen time and has the CX II in mind. `ns_until` does the latter to 1/32768 s.
With interrupts masked the OS neither dims nor switches off by itself, so an idle program should leave or darken on its own. The backlight is a PWM at 0x90130014 (value, lower is brighter) and +0x18 (period) (`fb/cx2.cpp:147-171`); seen in the emulator only.

## 3. The processor

* ARM926EJ-S, ARMv5TE: no divide instruction, no unaligned loads, 16x16 multiplies, `clz`, `pld`. `fb/coproc.cpp:9-11`.
* **396 MHz**, bus 198 MHz, peripherals 99 MHz, as Firebird sets them for the CX II (`fb/cx2.cpp:25-28`). Clock register 0x90140030 = 0x21020303 (15); Firebird does not decode it, so if the OS lowers the clock at times, it would not tell. (The older CX: 132 MHz, `fb/flash.cpp:765`.)
* **Caches: 16 KB instructions, 8 KB data, both 4-way, lines of 32 bytes**, as decoded from the one constant Firebird returns for every model (0x1D112152, `fb/coproc.cpp:12-14`). It could be the first Nspire's value. The truth for a CX II is one `mrc p15, 0, r0, c0, c0, 1` away and should be shown by the first build that reaches a real one.
* **RAM timing: not known.** Firebird counts one cycle an instruction and nothing for memory (`fb/cpu.cpp:104`). The controller is an FTDDR3030 (`fb/cx2.cpp:113`), so DDR. Speeds measured in Firebird or qemu therefore say little: a word graph walked at random misses an 8 KB cache nearly always, and that will decide the engine's speed. Measure on hardware with `ns_ticks`.

## 4. Versions and licences

CX II systems Ndless knows (`res/utils.c:181-240`; plain, CX II-T and CAS each); on any other it restarts the calculator (241-242):

| OS | since Ndless | |
|---|---|---|
| 5.2.0.771 | r2015, 12 September 2020 (00e47db) | first with CX II support |
| 5.3.0.564 | r2017, 2 April 2021 (3e57e9b) | CX II-T needs r2018 |
| 6.2.0.333 | r2020, 25 August 2025 (272a403) | |
| 6.4.0.74 | r2022, 31 May 2026 (0bdfdd5, 13529e4) | |

The current one is r2023, "OS <= v6.4.0.74" (`README.md`). Any version between these is unsupported. r2016 made the newer touchpads work, so we ask for 52.2016.

Licences:
* Ndless is under the Mozilla Public License 1.1 unless a folder says otherwise (`README.md`, "Legal stuff"). Public domain: `sdk/include` (key and call numbers, Zehn's layout) and `sdk/system` (start code, linker script), by their `LICENSE.txt`. MPL: `libndls`; and by the README's rule `libsyscalls` and `genzehn`, which bear no notice (`libsyscalls/realpath.c` is BSD).
* A program linked with libndls stays ours (3.7, Larger Works). Duties when giving it out: say in its documentation or notice that the MPL parts are under the MPL and where their source is (3.6), and publish the source of those files if we changed them (3.2), for 12 months at least.
* nSDL is LGPL 2.1, nspire-io LGPL 3: linked statically, users must be able to relink. Firebird is GPL 3: read for facts, nothing copied.
* **Our program is linked with none of it.** `sdk/` here is written by us from the facts above and the public domain headers, so no duty comes from Ndless. The user needs Ndless installed; we do not give it out. This is a reading of the licences, not legal advice.

## 5. Building here

Apple's clang (`-target armv5te-none-eabi -mcpu=arm926ej-s`), `ld.lld` and `llvm-objcopy` of `/Users/john/sources/llvm-mos-dl`, python3. No gcc, newlib, boost.

    make -C hello            # hello/build/hello.tns
    make -C test             # both programs in the stand-in calculator, some seconds
    test/run.sh X.tns [KEYS] # any program there; pictures and files in test/build/docs

* `sdk/nspire.mk`: set NAME, TITLE, SRCS, include it. `COMMON` defaults to `../common`; add `-I$(COMMON)` to CFLAGS and the shared files to SRCS.
* `sdk/nspire.h`, `nspire.c`: screen, clock, sleep, keys, pad, files, memory. `sdk/start.S`: start, exit, system calls. `sdk/rt.S`: division, memcpy and the like. No printf, no floating point, no 64-bit division: the linker will say so if one is wanted.
* `sdk/mktns.py`: ELF to .tns. Takes 32-bit absolute relocations, skips pc-relative ones, refuses others.
* `sdk/checktns.py`: run on every build; its own parser. The program is linked a second time at another address; the .tns relocated to that address must equal that link byte for byte, so a relocation missing, spare or wrong shows.
* `test/mock.c`: loads a .tns on qemu's versatilepb (an ARM926EJ-S too) by the rules of chapter 1, at an address 4 past a multiple of 8, in memory full of rubbish, with the MMU mapping the addresses of chapter 2, alignment faults on, scripted keys, and the state left behind checked. qemu's clock is tied to the instruction count: runs repeat exactly, and say nothing of speed.

**Run and good**: both programs build; the relocation check; hello in the mock (picture upright with its corners, 60 pictures in 60 ticks, leaves on a key); the self test (division, memory functions, files, keys, pad, ON, sleeps, exit from depth). The checker refuses files with a relocation moved, a byte changed, a wrong header or a cut end; the build refuses ldrd.
**Not shown by that**: anything the mock and we misread alike: that the real OS accepts the file, the picture's direction on the panel, the second timer on a CX II, that the timer's interrupt wakes the CPU, the touchpad's answers, flash writes with interrupts masked, free memory, speed.

First things to look at on a calculator: hello's corners (red top left), whether its line takes 4 seconds to run down, whether any key ends it and the OS's screen comes back.

## User's decision, 24 December 2026: the game may take over the calculator
The user expected the program to take over completely, and a reboot on leaving is fine. So tables may go where the OS is, up to about 48 MB of the 64 as a plan; nothing about it has been measured. This is design, not yet built or tried:
* Keep a normal mode (OS untouched, small tables, returns to the OS). Takeover comes on top of it, if a large word map proves worth it. Whoever writes the port starts with the normal mode, but keeps all table memory behind one allocator so that takeover can be added.
* Files can only be read while the OS lives. So: load everything, packed, into heap the OS gives us; then mask interrupts, move our code, stack, vectors and page tables to memory of our own, and only then unpack over the OS. No system call after that point, `ns_exit` included: leaving is a reset of the machine.
* Files cannot be written after that point either. A saved game or changed options need another way, or are written before takeover. Do not write raw flash.
* Ndless must be started again after a reboot, unless its persistent installation is used (`README.md` of Ndless, "Persistent Installation", OS 6.2.0 to 6.4.0; it warns of reboot loops).
