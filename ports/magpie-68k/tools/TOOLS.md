# Tools for the Atari ST and the Amiga

Nothing here has run on a real machine, nor with Atari's TOS or Commodore's Kickstart: see "Not tested".

    robot/build.sh                       # once: Hatari and vAmiga with the robot, from tools-dl/m68k-src, into tools-dl/m68k-tools
    make COMMON=/path/to/common run      # programs, disks, reference, all proof runs (about 40 s); pictures in $(B)/run
    ./run.sh st script.txt --memsize 1 --monitor mono --disk-a x.st
    ./run.sh amiga script.txt --chip 1024 --slow 1024 --df0 x.adf

`COMMON` is ../../common by default. `B` (default /private/tmp/claude-501/m68k/tools) takes everything that is built.

## Emulators

| | ST | Amiga |
|---|---|---|
| program | Hatari (GitHub 893432a), a patched copy | robot/vamiga.cpp around vAmiga's core (GitHub 6691bdd, unchanged) |
| ROM | EmuTOS 5428e0d, built here: etos192us.img (60 Hz), etos192uk.img (50 Hz), etos256us.img | AROS 2026-08-20, as shipped in vAmiga's repository |
| window | none: SDL's "dummy" driver; macOS does not list it as an application | none: a command line program |
| speed | 5000 pictures in about 10 s | 10000 pictures in about 25 s |

EmuTOS for 192 KB was 242 bytes too long with gcc 16, so it is built with `CONF_WITH_FORMAT`, `CONF_WITH_EASTER_EGG` and `CONF_WITH_SEARCH` 0 (desktop functions).
`tools-dl/m68k-src/aros-rom`, left by an earlier run, matches no file in vAmiga's repository and is not used.
Hatari's changes are in robot/hatari_patch.py: one call a picture (video.c), one an instruction while measuring (newcpu.c), the script's name from `$ROBOT` (main.c).

## The robot's script (robot/robot.c)

One command a line, `#` for remarks. Time is counted in the machine's pictures. Exit code: 0, the number after `quit`, or 2 when something did not happen.

| | |
|---|---|
| `wait N` | N pictures |
| `until "text" [N]` | until the program's log has the text, after the last one found; at most N pictures (3000), else timeout.png and exit 2. `expect "text"`: at once |
| `key K [N]`, `keydown K`, `keyup K` | a character or esc return space tab backspace delete up down left right help undo shift ctrl alt f1 to f10, or 0x and a scan code. US keyboard |
| `type TEXT` | one key after the other |
| `mouse DX DY` | as the hand moves it |
| `at X Y` | to that place on the screen; needs `t_pointer` in the program |
| `click l`, `button l down` | l or r |
| `shot f.png` | the picture without borders, one pixel for one; two pictures later, so that what was just drawn is on it |
| `dump ADDRESS SIZE file`, `poke ADDRESS BYTE` | memory; an address may be a symbol |
| `sym file` | `nm`'s output for the program |
| `clock A B` | CPU clocks from each arrival at A to the next at B: count, mean, least, most |
| `profile on`, `profile off` | clocks and calls of every function between the two |
| `log file`, `say text`, `report`, `quit [N]` | |

The program's side is mach/log.c: `t_init`, `t_str`, `t_num`, `t_hex`, `t_nl`, `t_pointer`, `t_end`. The log is a ring of 8 KB in memory that the emulator reads,
so it costs no device and stays harmless on a real machine. `view.py A in.png out.png` shows a picture in the monitor's proportions.

## Programs and disks

- `exe/st.ld`, `exe/amiga.ld`: link at 0 with `--emit-relocs`; `exe/elf2exe.py st|amiga in.elf out` makes a TOS program or an AmigaDOS load file.
- `exe/pack.c`, `exe/unpack.s`: a TOS program packed to about 55%, which unpacks itself in memory to where it would have been loaded (symbols stay right). For the ST's CSW24 disk.
  Sections `.chip` and `.chipbss` become hunks in chip memory (written, not yet exercised by a program).
- `exe/mkst.py`: a 720 KB disk; a program in AUTO/ starts by itself. `exe/mkadf.py`: an 880 KB disk, old file system (what 1.2 and 1.3 start from), own boot block (exe/bootblock.s), s/startup-sequence.
- `mach/`: what a port needs of a machine (mach.h): screens, palette, keys, mouse, files, memory, time. The ST part has its own mouse handler and pointer, so a program works from AUTO and from the desktop.
  The Amiga part uses an Intuition screen and window and only calls that 1.2 has, by the published tables.
- **Alignment**: m68k-elf-gcc puts `u8` arrays at odd addresses. A buffer that the system or word instructions read must be declared as `u16` or `u32`, or aligned. This was the one crash on the Amiga.
- Several arguments with side effects (`f(rnd(), rnd())`) are evaluated in another order than on the host.

## Drawing (draw/)

`draw.h` has the calls of magpie-dos/screen/vid.h: `g_fill g_bits g_char g_text d_square d_rack d_coords`, colors as in common/big.h, `lay` the line of the layout table. New: `d_hit` (what the mouse is on),
`g_charon` (a letter on a known ground: skips planes where nothing changes), `d_begin(layout, light)`. Loops: pix68.s; the same in C: pixc.c.
`g_width g_tight g_ink` (text.c): widths; 10 to 15 are one character each (`[` to `` ` ``) drawn from `lay->pair`, about one and a half letters wide. `cuts` counts text that fits in no way.
`g_play` (plays.c): a play of a list, one line, its figures in columns at the right (`WIN%` tab `EQ`), small letters where the panel is narrow (`PL_SMALL`), with brackets or by weight (`d_styled`, `d_styles()`).
Hand-drawn letters: `digits.txt` (figures, pairs), `tails.txt` (Q), `weights.txt` (bold, light, small); mkfonts.py puts them into fonts.c. `make lists`: lists of plays on every screen, on the host (`test/lists.c`), real plays and the longest there can be.
Copies and their changes: `mkfonts.py` (own font list, even row lengths, output), `board.c` (headers, `d_hit`, strokes worked out once, grounds told), `big.h` (none), `test/demo.c` (headers; since then the drawing is shared: `../../samplepos/drawpos.h`, positions of a real game), all of 24 December 2026.
`draw/theme.c` uses the tables of video.c; the four colors are chosen: near-black, blue, red, ivory.

| screen | pixel, width / height | square | is it square | text, columns of the panel |
|---|---|---|---|---|
| ST 640x400 | 1.0 | 24x24 | 1.000 | 8x14, 30 |
| ST 640x200, 50 Hz / 60 Hz | .461 / .384 | 26x12 / 28x11 | .999 / .977 | 8x8, 27 / 24 |
| ST 320x200, 50 Hz / 60 Hz | .922 / .767 | 13x12 / 14x11 | .999 / .976 | 5x8, 21 / 18 |
| Amiga 640x256 / 640x200 | .520 / .4286 | 27x14 / 28x12 | 1.003 / 1.000 | 8x11 / 8x8, 26 / 24 |
| Amiga 640x512 / 640x400 | 1.04 / .857 | 27x28 / 28x24 | 1.003 / 1.000 | 8x14, 26 / 24 |

The pixel shapes are computed from the dot clocks and the 50 and 60 Hz standards, and for the ST's monochrome monitor taken as square, not measured on monitors, whose size controls also change them.
`layoutcheck.py` checks that nothing overlaps or leaves its tile. Where the widest rack or tile letters share a few pixels' room with the points it says so.
The panel of the 60 Hz 320x200 screen has 18 columns, fewer than the consoles' panels were written for: words must be checked there.

## Measured (emulated clocks; ST 8.02 MHz, Amiga PAL 7.09 MHz; program in slow memory, which shares the bus as chip memory does)

| | ST mono | ST 4 colors | ST 16 | Amiga 4 colors | Amiga 16 |
|---|---|---|---|---|---|
| a tile | 17800 (2.2 ms) | 19300 | 15600 | 27900 (3.9 ms) | 99500 (14 ms) |
| a panel letter | 3900 | 3700 | 4000 | 5300 | 20400 |
| the whole board | 4.0 M (0.50 s) | 4.3 M | 4.0 M | 5.8 M (0.82 s) | 19.3 M (2.7 s) |

**An Amiga screen of 640 pixels in 16 colors takes most of the processor's time.** The same loop of memory instructions, 20000 rounds, in picture lines:
1 plane 2842, 2 planes 2767, 3 planes 3767, 4 planes 7018 (NTSC 2838, 2831, 3664, 6371). So at 4 planes the machine runs at 40 percent of its speed, at 3 planes at 74, at 2 at full speed.
For the search and the simulation: 4 colors as the normal screen, or the planes switched off while it thinks. Fast memory should escape this; not measured.

500 KB from a floppy: ST 23.6 s; Amiga 36.2 s (old file system, AROS). A 6 byte file saved takes the Amiga many seconds more.
Largest free memory seen by the test program (about 65 KB with its stack and log): ST 1 MB 892 KB from AUTO, 881 KB from the desktop; ST 512 KB 368 KB, so a dictionary of 473 KB does not fit there in memory.
AROS itself needs about 1 MB: on a 512 + 512 KB Amiga it left 6 KB, so the runs use 1 + 1 MB.

## Not tested

- Real machines. TOS 1.0 to 1.62 and Kickstart 1.2, 1.3 and later: their ROMs are not used here. In particular the free memory of a 1 MB Amiga under Kickstart, the speed of its file system, `Setscreen` and the mouse vector under Atari's TOS, starting from the Workbench.
- Amigas with fast memory, or a 68010 and up; the STE, TT and Falcon. Keyboards other than US ones.
- Only one emulator for each machine; FS-UAE was not used, as it opens a window.

## READ THIS TOO: keyboard and mouse
The user wants keyboard and mouse on every desktop computer and no pad buttons (A, B, C, START) anywhere. The rules, keys, mouse actions and faults to repair are in `/Users/john/sources/dec24-consoles/DESKTOP.md`; they are binding for the ports and for reviewers.
