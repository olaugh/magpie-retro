# The screens of the MS-DOS version

`screen/` draws the consoles' picture on eight PC screens. The same C is compiled by DJGPP (32 bits, for the Pentium MMX) and by Open Watcom (8086 code,
large model, for the IBM PC 5150). Nothing here has run on a real machine; see "Tested" for what ran where.

## Files

| file | what |
|---|---|
| `screen/vid.h` | everything a program needs: `vid_detect`, `vid_set`, `vid_theme`, `vid_leave`, `g_fill`, `g_bits`, `g_glyph`, `g_text`, `d_square`, `d_rack`, `d_coords`, the `Layout` and `Font` types |
| `screen/vmem.h` | the only file that knows how video memory, ports and INT 10h are reached: far pointers, a selector in FS (DJGPP), or a pretend card (host) |
| `screen/video.c` | detection, modes, palettes |
| `screen/pixels.c` | the four pixel writers: 1 bit, 2 bits, four planes, bytes |
| `screen/draw.c` | squares, tiles, rack, with the marks that stand for colors where there are 2 or 4 |
| `screen/layout.c` | one line a mode: where everything goes and which fonts |
| `screen/fonts.c` | made by `tools/mkfonts.py`; do not edit |
| `screen/big.h` | a copy of `common/big.h` with one change (below) |
| `screen/vsim.c` | the pretend card, EGA latches included, for tests on the Mac |

Define `BIGMODES` for the 32-bit program: it adds the three 256-color modes. `make COMMON=/path/to/common`, `make speed`, `test/run.sh`.

## Modes

| | screen | colors | square | width / height on a 4:3 monitor | panel | letters a line |
|---|---|---|---|---|---|---|
| 0 | CGA 320x200 | 4 | 14x12 | 0.97 | 100 | 19 |
| 1 | CGA 640x200 | 2 | 28x12 | 0.97 | 200 | 24 |
| 2 | Hercules 720x348 | 2 | 32x20 | 1.03 | 216 | 26 |
| 3 | EGA 640x350 | 16 of 64 | 28x20 | 1.02 | 200 | 24 |
| 4 | VGA 640x480 | 16 | 28x28 | 1 | 200 | 24 |
| 5 | SVGA 640x480 | 256 | 28x28 | 1 | 200 | 24 |
| 6 | SVGA 800x600 | 256 | 35x35 | 1 | 248 | 24 |
| 7 | SVGA 1024x768 | 256 | 45x45 | 1 | 312 | 25 |

Two sizes differ from the first plan, for whole bytes: Hercules 32 instead of 31 wide (every square starts on a byte and is four bytes), CGA 640x200 28 instead
of 29 (a square starts on a byte or in its middle, never elsewhere). The panel starts on a byte and its letters are 8 wide in modes 1 to 5.

`vid_best()` proposes 800x600, then 640x480 in 256 colors, VGA, EGA, Hercules, CGA 640x200, CGA 320x200. 1024x768 is left to the person's choice.

What the card must be:
- EGA 640x350 needs 128 KB on the card and an enhanced color monitor, both read from the BIOS. Otherwise only the CGA modes are offered.
- Hercules needs a Hercules card. On a Pentium that is a second card beside the VGA; then it is offered too (written, never tried: no emulator here had both).
- CGA 320x200 uses BIOS mode 5, cyan, red and white on black. On an EGA or VGA the palette registers are set to the same three, since those cards show magenta there.
- VESA: the mode list is searched for 8-bit packed modes of the three sizes. A linear frame buffer is used if the card is VBE 2 and has one, else 64 KB windows.
  `vid_banked = 1` forces windows. Window changes go through INT 10h, only when the window really moves.

## Colors

`c` is the consoles' number: 0-15 the board's colors left of `vid.l->panx`, the panel's from there on.
- 256 colors: exactly the consoles' (`colors[4][16]` in common/big.c), and two more at the panel's end, `T_BLANK` and `T_BLANKM`: the red of a blank's letter in a play without brackets, and the same in a muted line. With 16 or 4 colors the panel takes `T_BAD` for both. 16 colors: both palettes folded into one (`map16`, `egamap`).
- 1 and 2 bits: a color is a pattern of 4 rows laid on the screen's grid. DL sparse dots, TL a checkerboard, DW thin stripes, TW thick stripes; labels in a clear box.
- 2 colors: a blank is a tile in negative with its zero; the last play has the corner folded; a tile laid but not played has a dotted edge; the rack tile picked is in
  negative, one marked for exchange has its corner folded. Light is the negative of dark, so tiles are then black.
- 4 colors: last play cyan, blank letters red, laid tiles framed in red.
- After `g_fill(.., T_SEL)` in the panel, text inside that rectangle takes the other set of colors (modes 0-2), until something wider than 8 pixels is filled over it.
  So `panel.c` needs no change for its selected lines. Text must be drawn after its background, as the consoles do.
- In modes 0-2 `vid_theme` changes what is drawn, not what is shown: draw everything again after it.

## Fonts

`tools/mkfonts.py` draws each alphabet for its size and its pixels: an upright stroke has `sx` whole pixels and a flat one `sy`, chosen so that they look alike on the
monitor (CGA 640x200: 2 and 1; Hercules tiles: 3 and 2; VGA: 3 and 3). CGA 320x200 takes the consoles' own letters, but for M and W: theirs are four pixels wide and read as H, ours five, and `put` in `panel.c` leaves a pixel after them; the 7x7 capitals of CGA 640x200 are drawn by hand
in the script. The figures and `% . , : - +` of all six panel alphabets, and 10 to 15, are drawn by hand in `tools/digits.txt`, not by rule: change them there, then `make fonts`.
32-90 as in ASCII, small letters for `ex` and for blanks inside a word. `[ \ ] ^ _ `` stand for 10 to 15 as on the consoles, but are letters of a font of their own (`f_pair...`, `pair` in the
layout), 12 to 13 pixels wide where the others are 8 (8 for 5, 16 for 10, 18 for 12): a 1 with its flag, a gap of 2 or 3 pixels, a narrow figure. `g_text` and `put` in `panel.c` know them (`IS_PAIR`);
who adds up widths himself must too. The board's edge has the same figures and pairs; in the 256-color modes `dxtiles` draws the edge with its own.
`python3 tools/mkfonts.py out.png [names]` makes a picture of them. 26.3 KB of bitmaps for the 5150's modes, 24.8 KB more for 800x600 and 1024x768. No smoothing of edges.

The second weight for plays without brackets (`placed`, `through` and `odd` in the `Layout`; `W2`, `W3` in `layout.c`) is drawn by hand in `tools/weights.txt`: bold letters where the panel's own are thin, thin ones where they are bold (EGA, 800x600). `odd` is one letter, Y in EGA and W in 1024x768, that would look bold in the panel's own font; it is taken only in such plays, so that nothing else changes. CGA 640x200 and Hercules have none. `-DNOWEIGHTS` leaves all of it out.
Small l has a foot curved to the right in every font: without it, it is I. The foot is short, or it is L; one pixel in CGA 320x200.

## On the 5150

- Code 10.1 KB, near data about 1.5 KB, fonts 18.7 KB far, 5.2 KB far for kept squares.
- A square in the CGA and Hercules modes is kept after it is first drawn and put back as whole bytes. The panel's letters have a loop of their own.
- Four short loops are assembler inside `#pragma aux`, for Open Watcom. `VXW` (read, then write, for the EGA's latches) must be XCHG: Open Watcom drops a volatile read whose
  value is not used, and `*p = *p` too. The tests on EGA and VGA fail at once if it is written in C.
- gcc-ia16 gets plain C for the same. That branch has never been compiled.

Milliseconds, 86Box 5150 of 1982 (8088, 4.77 MHz), its BIOS clock; and Pentium MMX 233 with a Cirrus GD5446, also 86Box, where video memory speed is only roughly modelled:

| | 5150 CGA 640x200 | 5150 Hercules | 5150 EGA | Pentium VGA 16 | 800x600, windows | 1024x768, windows |
|---|---|---|---|---|---|---|
| tile | 2.1 | 2.0 | 7.8 | 0.04 | 0.15 | 0.24 |
| empty square | 1.5 | 1.6 | 2.7 | 0.01 | 0.10 | 0.16 |
| square with the cursor | 9.9 | 14.4 | 10.9 | 0.05 | 0.19 | 0.30 |
| rack tile | 9.3 | 19.4 | 12.4 | 0.08 | 0.26 | 0.38 |
| a panel line, 15 letters | 7.3 | 9.0 | 25 | 0.13 | 0.49 | 0.72 |
| whole sample screen | 915 | 1180 | 1730 | 16 | 81 | 130 |

CGA 320x200 on the 5150: 2.0, 1.5, 10.2, 7.5, 33, 1100. Its text is the slowest, for want of a loop of its own: letters 5 wide in 2 bits rarely start on a byte.

## Tested

`test/vtest.c` draws 1500 random fills and letters at any position, four times, then the sample screen dark and light. Each drawing also goes to a plain bitmap of one byte
a pixel; every pixel is then read back from video memory and compared.

- DOSBox-X without a window, `test/run.sh`: the 32-bit program on cga (modes 0, 1), hercules (2), ega (0, 1, 3), svga_s3 (0, 1, 3-7, linear) and svga_s3 with windows (5-7);
  the 8086 program on cga, hercules, ega, vgaonly (0, 1, 3, 4). No wrong pixel.
- 86Box, Pentium MMX 233, 192 MB, GD5446: modes 0, 1, 3-7, the last three through windows (this card's BIOS offered no linear buffer). No wrong pixel.
- The comparison says nothing about timing registers and palettes. For those DOSBox-X's video capture of `test/show.c` was looked at: modes 0, 1, 2, 3, 4, and mode 0 on a VGA.
  SVGA palettes and the return to text were not looked at on a screen.
- 86Box 5150: modes 1 (CGA), 2 (Hercules), 3 (EGA), and 0 were found, set, and drawn at the speeds above; their pixels were not compared there.
- DOSBox-X's Hercules never moves the sync bit by which the card is usually told from IBM's; detection then goes by its memory. In 86Box it is found too.

`samples/` has the sample screen in each mode, dark and light, read back from video memory and spread to 4:3. The positions are of a real game: `../samplepos`. Only the clocks are made up.

## The Pentium in 86Box

`tools/mkvm86.sh` copies dec18-mmxchess's machine to `$WORK/vm` with 192 MB and a 541 MB FAT16 disk (1100 cylinders); `tools/run86.sh` runs a batch file on it, hidden.
The board is the one copied, an ASUS TX97: its 430TX caches the first 64 MB only. `BOARD=` names another one; none has been tried, and each needs its own BIOS settings file.
`tools/run5150.sh` does the same for a 5150 from a floppy.

## Change to the shared code

`common/big.h`: heights of 8 bits do not reach line 479. In `screen/big.h` `g_fill` and `g_bits` take `GY` for y and h and `GROWS *` for the rows, which are `u8` and `const u8`
unless defined before; `vid.h` defines them as `u16` and far. `panel.c`, `hint.c` and the DOS copy of `big.c` will need the same type for their own y variables
(`rowy`, `clocky`, `y`, `h`, `msgend`), and their constants (PANX, ROWH, FONT ...) taken from `vid.l`.

## READ THIS TOO: keyboard and mouse
The user wants keyboard and mouse on every desktop computer and no pad buttons (A, B, C, START) anywhere. The rules, keys, mouse actions and faults to repair are in `/Users/john/sources/dec24-consoles/DESKTOP.md`; they are binding for the ports and for reviewers.
