# MAGPIEdx's squares and tiles in 256 colors
The user, 24 December 2026: "if possible the svga mode should use the same tile design as magpiedx, with optional antialiasing", and then: "i want modes for different tile styles with upper or lower case blanks just like magpiedx". This module draws the board's squares, the tiles, the coordinates, the rack, the typing arrow and the dragged tile for the three SVGA modes of the 32-bit program, in all of MAGPIEdx's looks. Interface: `dxtiles.h`. Add `dxtiles.c` and `dxdata.c` to the program; nothing else is needed.

## The looks
Three variables hold them. All 0 is MAGPIEdx's default (`gui/src/appearance.rs`). After a change draw everything again; the palette stays, every look is in it. A change of theme needs the other palette, and drawing everything again too.

| In the menu (MAGPIEdx: Settings, Appearance) | Choices, the default first | Set |
|---|---|---|
| Tiles | Flat; Raised | `dx_opt`, bit `DX_RAISED` |
| Blanks' letters | Lower case (e); Upper case (E) | `dx_opt`, bit `DX_UPPER` |
| Blanks marked | Inset square; Thin circle; Color only; Tinted disc; Tinted tile | `dx_mark` = `DX_INSET`, `DX_CIRCLE`, `DX_COLOR`, `DX_DISC`, `DX_TINT` |
| Blank mark thickness (shown for square and circle only) | 100% (normal); 1, 2, 3, 4 pixels | `dx_line` = 0; 1 to 4 |
| Premium squares | Filled with their colors; Plain, no color | `dx_opt`, bit `DX_PLAIN` |
| Label premium squares (TW, DW, TL, DL) | on; off | `dx_opt`, bit `DX_NOLABELS` (the game's `nolabels`) |
| Letter scores (subscripts) on the tiles | on; off | `dx_opt`, bit `DX_NOPOINTS` (the game's `nopoints`) |
| Antialiasing (ours) | on; off | `dx_opt`, bit `DX_SHARP` |

MAGPIEdx's own order in the list of marks is Thin circle, Color only, Inset square, Tinted disc, Tinted tile, and Raised before Flat. Its thickness is in percent, 25 to 200; at these sizes that comes to few whole pixels, so the steps are pixels. Normal is 1, 2, 2 pixels for the square and 1, 1, 2 for the circle at 640, 800, 1024. MAGPIEdx's third choice for premium squares, plain under the heat map, has no use here.

What the marks do, as there: with the square and the tinted tile a blank's letter has the tiles' ink, with the others it is red; in the circle and on the disc it is .78 as large; no blank has a value. **A blank being placed is not tinted** by Tinted tile: it keeps its player's color, so only its case and its missing value tell it. In the rack a blank is always a red `?`, and a dragged one has no mark.

Raised: a sheen from 32% white at the top to nothing at 55% of the height and 5% black at the foot, a light top edge, a foot of 3 pixels (2 at 640) 22% darker, and a shadow 1 lower and blurred by 2. The sheen has 10 bands, 3 with antialiasing off. A held tile has the sheen but no edge, foot or shadow.

## Use from the drawing library and the game
* **Size**: `const DxSize *z = &dx_size[vid.mode - M_S640]`. Its `pitch`, `sq`, `rw`, `rh` are the `sw`, `tw`, `rw`, `rh` of `screen/layout.c` as it was on 24 December (28 27 38 39, 35 34 47 48, 45 44 58 59). If a layout changes one of these, change `MODES` in `tools/mkdx.py` and run it.
* **640x480** keeps its squares of 28, a board of 420 pixels: 14 rows of coordinates, 420 of board, 5 for the held tile's rise and ring, and 39 of rack make 478 of 480. The panel has 200 columns. Squares of 29 would fit only with a rack of 29 pixels instead of 39, hardly larger than the board's tiles, and leave 189 columns for the panel with these margins.
* **Where**: everything is drawn into ordinary memory, at a pointer with a pitch. It does not know video memory, banks or selectors. Either keep a copy of the screen (480,000 bytes at 800x600, 786,432 at 1024x768) and copy the changed rectangle, which a dragged tile needs anyway, or draw one square in a small buffer and copy that. `screen` had no such copy call when this was written; in `pixels.c` it would be, beside `byte_fill` (written here, not compiled or tried):

```c
void g_copy(u16 x, u16 y, const u8 *s, u16 pitch, u16 w, u16 h) { u32 o = (u32)y * vpitch + x, fit, p, k, n; const u8 *q;
  for (; h--; o += vpitch, s += pitch) for (q = s, n = 0; n < w; n += k, q += k) { p = vseek(o + n, &fit); k = w - n; if (k > fit) k = fit; movedata(_my_ds(), (unsigned)q, vsel, p, k); } }
```

* **Ground**: fill the part left of the panel with `DX_GROUND` first. This is MAGPIEdx's panel color (#1c1f26, or white), not `C_BG`; the round corners, the coordinates and the shadows are blended with it, so on another color they show an edge.
* **Palette**: entries 32 to 191, for each theme one palette for all looks. After `vid_theme(light)` load `dx_colors(light)` (160 times red, green, blue, already 6 bits) from entry 32 on, for example `outportb(0x3C8, DX_FIRST)` and then 480 bytes to 0x3C9; then call `dx_shades` with all 256 colors as loaded. 0 to 31 stay as `vid_theme` sets them. **`dx_colors` also chooses the theme** that all calls after it draw in: call it before drawing, and draw everything again after it. (Until 24 December both themes shared their pixel values and only the palette had to change; `shared/show.c` calls it first and draws everything, so it needs no change.)
* **Squares**: `dx_square(p, pitch, z, bonus, flags)`, bonus as in `engine.h`; `DX_STAR` for the center while it is empty. `DX_ACROSS` or `DX_DOWN` is the typing arrow, `DX_TARGET` the outline where a dragged tile would go.
* **Tiles**: `dx_tile(p, pitch, z, tile, face, flags)`, tile as in the engine (1 to 26, `| BLANK`). Faces: `Q_TILE` is `DX_TILE`, `Q_LAST` is `DX_LAST`, `Q_PEND` is `DX_PLACED` for the first player and `DX_PLACED2` for the second (MAGPIEdx tints them with the player's color, blue and green).
* **Gaps: new, and needed for raised tiles**. Their shadows lie in the gaps of one pixel between the squares. After each `dx_square` or `dx_tile` call `dx_gap(p, pitch, z, around)`; `around` has a bit for each of the 3 x 3 squares round this one that holds a tile, bit 4 itself, and 0 beyond the edge. The order does not matter, and one call is enough when one square changes. With flat tiles it only clears the gaps; call it there too when the style was just changed, or fill all with `DX_GROUND`:

```c
for (a = i = 0; i < 9; i++) a |= taken(row + i / 3 - 1, col + i % 3 - 1) << i;
dx_gap(p, pitch, z, a);
```

* **Rack**: `dx_rack_row` draws all seven, the held one last because its ring touches its neighbors; prefer it to `dx_rack`, which clears a little of the neighbors' shadows. A held tile rises and gets a ring; MAGPIEdx shows nothing for an empty place, and so does this. `DX_MARKED`, amber, is for tiles chosen for exchange: ours, MAGPIEdx has no such state. `dx_caret` is the bar where a dragged tile would go in.
* **Dragged tile**: `dx_drag` clips at the picture's edges and draws no value and no mark, as MAGPIEdx. `dx_drag_box` says what to restore after it, and is not clipped. The box is larger than before: the shadow now reaches 12, 14, 19 pixels beside the tile, and above it too.
* `dx_drag` takes every face in both sizes. In the rack's size a blank is tile 0, as in `dx_rack`; a letter with `DX_BLANK` is taken for one too.
* In a ring (`DX_HELD`, `DX_TARGET`) a board tile's value moves to the left, by 1 or 2 pixels, so that it stays whole and one pixel free of the ring.
* `dx_points` can point to another language's values, at most 10.

Nothing but `dx_drag` clips. The other calls stay inside their square or tile, `dx_gap` one pixel round it, `dx_rack` inside its tile and `held` columns and `held + rise` rows more, `dx_coords` inside 14, 18, 22 rows above and 16, 20, 24 columns left of the board.

## Colors
Each pair of colors that meet has a ramp of 16 steps; for a raised tile's letters, values and marks one for each band of the sheen. That makes about 650 different colors for flat tiles and 1,900 for raised in each theme, and `mkdx.py` finds the 160 entries that serve them. Each theme has a palette and tables (`dx_ramp`, `dx_face`) of its own. Before, one table served both, every entry had to fit a pair of colors, and light corners of blue and green tiles and the gray star came out tinted.

| Oklab distance x 100, tint counted 1.6 times | average | worst |
|---|---|---|
| one table for both themes, before | 3.13 flat, 2.78 raised | 10.25 |
| dark | 2.29 flat, 2.16 raised | 6.33 |
| light | 2.09 flat, 2.05 raised | 5.78 |

Large areas are off by 0.3 on average, 1.4 at worst. In channels of 255 the light theme's steps are off by 8 on average; 4 of 658 (flat) and 7 of 1,892 (raised) by more than 20, the worst by 32. A palette for each style alone would bring 1.80 (dark) and 1.71 (light) for flat and nothing for raised (`mkdx.py --apart`), so there is one for both. 32 for the panel, 160 here, **64 free** (192 to 255).

Colors are blended as a browser does it, in sRGB. 6 bits a channel move the pure colors by up to 2 or 3 of 255: the light theme's plain squares are a little less blue than MAGPIEdx's.

## Shapes
Every shape is text art, to be read and edited: the smooth ones in `gray/`, one character a level, those for antialiasing off in `bits/`. Neither is made from the other. `mkdx.py` reads both. Only the raised faces are made by rule.

`tools/outlines.swift` reads the outlines out of MAGPIEdx's own files (Inter 800 for letters, 600 for values, labels and coordinates) into `outlines.txt`. `tools/shapes.py` moves stems and bars to whole pixels, heights to whole rows, and makes masks of 16 levels: the plain coverage from which the smooth shapes started, now used only to compare and to check.

    python3 tools/mkdx.py                       makes dxdata.c and dxdata.h, 10 seconds
    python3 tools/checkbits.py [-v]             looks over the one-bit shapes and their places, 10 seconds
    python3 tools/bitsheet.py pictures          the sheets of enlarged one-bit shapes
    python3 tools/checkgrays.py [-v] [DIR]      looks over the smooth shapes and their places
    python3 tools/plain.py DIR                  plain coverage of the outlines as text art, the "before"
    python3 tools/graysheet.py DIR pictures     the sheets of enlarged smooth shapes; DIR as made by plain.py
    cc -o dxtest dxtest.c dxtiles.c dxdata.c    dxtest check; dxtest MODE LIGHT OPT MARK LINE OUT.raw [plain | sheet]; dxtest time MODE OPT
    python3 tools/raw2png.py OUT.raw WIDTH OUT.png
    ORACLE=... python3 compare/compare.py WORK  the comparison below; with "sides" only the pictures side by side
    python3 compare/sheet.py WORK OUT.png       the sheet of blanks

`Inter-LICENSE.txt` (SIL Open Font License 1.1) must go with the program: `outlines.txt` and `dxdata.c` are made from Inter.

## Antialiasing on: the smooth letters
The user, 24 December 2026, after asking for perfect bitmaps with antialiasing off: "actually probably even for the antialiased versions. as good as they are they can probably be improved pixel by pixel".

`gray/` has the same files as `bits/`, for the same places and heights. A name, then rows: `.` is nothing, `1` to `9` and `a` to `e` are levels 1 to 14, `#` is full ink. `tools/grays.py` tells the few rules. After a change run `mkdx.py`, then `checkgrays.py`.

What was done to plain coverage:
* **Stems and bars** are full ink on whole pixels, the same in all letters of a size: 2, 3, 4, 4, 5, 5, 6 pixels for stems, 2, 2, 3, 3, 4, 4, 5 for bars. Gray is left where a curve or a slanted stroke needs it.
* **Round letters end on the line.** No faint row is drawn beyond it: at these heights Inter's own overshoot is under half a pixel.
* **Levels are set for the eye**, 15 x coverage^1.4. Blending is in sRGB, where a pixel half covered already takes three quarters of the light, so plain coverage made every edge too dark and filled the corners of A V W M w.
* **Terminals end sharp or on a slope, never in a flat pale row**: a row of two equal faint grays under a bar is a smear (c and m at 12 had one).
* Symmetric letters are symmetric in every level; b d p q share a bowl, C G O Q a corner, h n u an arch.
* Numbers, premium labels and coordinates were drawn by hand for reading. **Labels at 640 and 800 have stems of 1 full pixel with a gray one beside it, 1.2 and 1.47 pixels in all**, for MAGPIEdx's semi-bold; with 1 clean pixel they looked like a light typeface. Against the app's they take 0.89 to 0.97 of the ink in the dark theme and 1.06 to 1.12 in the light at 800 (Chrome draws light on dark heavier; before 0.71 to 0.75 and 0.80 to 0.90), at 640 0.97 to 1.11 and 1.17 to 1.30: there they are a row higher than the app's. Numbers stand 2, 2, 3 pixels from the board tile's edge and 3, 4, 5 from the rack tile's.
* The star and the typing arrow were moved to pixel lines. The disc has the outline of the circle.

Left as plain coverage, because it was already best: circles, frames of the square, rounded corners. Only their pixels of level 1, too faint to see, were removed.

`checkgrays.py` tests heights, full ink in the first and last row, stem and bar widths, gray edges along straight strokes, light spots in strokes, symmetry, shared bowls and arches, one dot for i and j, the hook of g no shorter than p and q, evenness of A V W v w, darkness, and the free pixels between letter, number, square and circle. Plain coverage fails it in more than 450 places, 317 of them pixels of level 1. All drawn shapes are in rule but for these, which are meant:

* T of the labels at 6 and 7 is not the same left and right by whole pixels: its stem of 1.2 or 1.47 stands in the middle of a bar 4 longer.
* The dots of i and j are round, so their first row is less than a stem.
* E and H at 21 and 26: an odd number of rows is left over, the lower opening has one more.
* W at 15: its two inner strokes are still one under the peak, so a stroke there is heavier.
* `W/circle` at 15 is narrow, to stand free in the circle, and 12% lighter than the mean.
* The tail of Q goes below the line, as in Inter, and touches the 10 on the 640 board and on all three racks. The letter lies on top.
* M V W Y in a circle at 640 come to the pixel beside it.

Not tested by rule, only looked at: the thinner middle strokes of a, e and s at the small sizes, and the widths in K M N Q R X Y S k y.

Darkness is the light a letter takes from an ivory tile, with the palette's own shades, against the area of Inter's outline. The spread (standard deviation) within an alphabet is 1.9 to 5.4%; all letters are within 10% of the mean, but at 10 A is 1.10 and the narrow `W/circle` 0.86, and at 15 `W/circle` 0.87.

The shades are shared by all looks, so a middle level can be off by 8 of 255 in one channel on average, a few by 20 to 32. The numbers, labels and coordinates use few levels, those the palette serves better.

Pictures: `pictures/gray_letters10.png` to `26`, `gray_values`, `gray_coords`, `gray_labels`, `gray_marks`. Each shape three times, a large Inter letter, plain coverage, and as drawn; under each row both at true size.

## Antialiasing off: the bitmaps
The user, 24 December 2026: "if we have antialiasing off, i'd like us to really perfect the bitmaps for the tiles". Every one-bit shape is text art in `bits/`: a name, then rows of `#` and `.` (`tools/bits.py` tells the few rules). After a change run `mkdx.py`, then `checkbits.py`.

| File | Where | Stem, bar | Small letters: height, below the line |
|---|---|---|---|
| `letters10.txt` | 640, blanks in a circle or on a disc | 2, 2 | 7, 3 |
| `letters12.txt` | 640 board; 800 circle and disc | 3, 2 | 9, 3 |
| `letters15.txt` | 800 board; 1024 circle and disc | 4, 3 | 12, 4 |
| `letters17.txt` | 640 rack | 4, 3 | |
| `letters20.txt` | 1024 board | 5, 4 | 15, 6 |
| `letters21.txt` | 800 rack | 5, 4 | |
| `letters26.txt` | 1024 rack | 6, 5 | |
| `values5` to `10` | numbers: 640, 800, 1024 board 5, 6, 7; rack 7, 8, 10 | 1, 1; at 10: 2, 1 | |
| `labels6, 7, 9` | the letters of DL TL DW TW | 1, 1; at 9: 2, 1 | |
| `coords7, 9, 10` | A to O, 0 to 9 | 2, 1; at 10: 2, 2 | |
| `marks640, 800, 1024` | star, typing arrow, circle and corner of the square 1 to 4 thick, disc | | |

The number in the name is the height of a capital. A tile lifted, held or dragged has the shapes of its place, board or rack, so there are no others. The sizes are those of the smooth letters, and no height is passed by round letters.

How they are placed: in the middle of the tile by count; where half a pixel is left over (the same parity is not possible for every letter), to the side that brings the letter's weight nearer to the middle. `move N` after a name shifts one letter; none needs it now. Numbers end at one column, 3, 4, 4 pixels from the board tile's edge and 3, 4, 5 from the rack tile's, and begin at least one free row under the letter's line; with antialiasing on they are 2, 2, 3 from the board tile's edge, nearer MAGPIEdx. So a number touches neither its letter nor the ring of a held tile. In a circle or on a disc g j p q y stand one row higher, and W has a narrower shape of its own (`W/circle`; at 10 it is the only one).

`checkbits.py` tests, for every shape: height, all stems and all bars of one thickness, symmetry (A H I M O T U V W X Y, o v w x; N S Z s z turned round; K upper against lower), the steps of slanted edges (lengths that differ by one at most), the steps of curves (level ones only shorter, upright ones only longer), the same bowl in C G O Q, the same corner in B P R, one bowl in b d p q, one arch in h n u and m, no lone pixel, no opening of one pixel, the right number of closed counters, at least two free rows in the mouth of G, no notch in the foot of Q, 9 as 6 turned round, O unlike 0 in the coordinates, and the disc's outline that of the circle. Then the places in `dxdata.c`: free pixels between letter, number, ring, square and circle, and pairs that must be told apart. All is in rule but for these, which are meant:

* i, j and f pass the ascender by one row, as in Inter (not at 10); t is lower than it, as there.
* The middle bar of a and e is one pixel thinner at 10, that of e at 15 and 20, and so are the middle strokes of a at 15 and of s at 10: the height does not hold three bars and two openings.
* H at 21 and 26: an odd number of rows is left over, the lower opening has one more.
* D has the round corner of O, not the smaller one of B P R, as in Inter.
* Between the stem and the arch or bowl of b d h m n p q r u, and at the foot of a, there is a notch 1 pixel wide (2 at 20): it keeps the join from being a blot.
* l has a curved foot to the right, Inter's own other form of it, with antialiasing on too; its usual l is the same stroke as I. The foot is short, at 15 and 20 above all: a longer one makes it an L. The rules for its darkness count the foot in, and it is not asked to be symmetric.
* The tail of Q ends on the line instead of a pixel below it: the 10 stands there. From 17 on its head is joined to the bowl; at 10, 12 and 15 one free pixel stays between them, without it the tail is a block.
* At 10, C and G have their lower right corner one row lower than O.
* g's bowl is one row shorter than that of q, so that the tail has air.

Darkness is the ink of a letter against the ink of Inter's outline at that size. Within a size all are within 14% of the mean (17% at 10, where a pixel is 2 to 4%); V is mostly the lightest and X, Y, w the darkest. As a whole the letters have 0.92 to 1.13 of the outline's ink, small letters at 15 and 20 the most, since a stem of 3.6 pixels is 4.

With the normal thickness no letter touches a blank's mark. With a thicker one some do, since the mark grows inward: the square at 3 pixels W, f, i, j at 640 and W at 800, at 4 most letters at 640, nine at 800, W g j p q y at 1024; the circle at 2 pixels the wide letters at 640 and M, W, m at 800, at 3 and 4 more, at 1024 from 3 on.

Pictures: `pictures/bits_letters10.png` to `26` have each letter beside Inter, by family; `bits_values`, `bits_coords`, `bits_labels`, `bits_marks`; the boards end in `_sharp`.

## Size and speed
DJGPP, -O2 for the Pentium MMX: code 10.0 KB, data 111.7 KB (57 KB of shapes, 35 KB of raised faces and 11 KB of ramps for both themes), 6.8 KB of buffers. No floating point.

Not timed on a Pentium. Counted in DOSBox-X at a fixed 100,000 instructions a millisecond, in thousands of instructions:

| | 640 flat | 800 flat | 800 raised | 1024 raised |
|---|---|---|---|---|
| the whole board, squares, tiles and gaps | 760 | 930 | 2,070 | 2,430 |
| the rack | 60 | 80 | 260 | 340 |
| a dragged tile | 130 | 190 | 190 | 300 |

At 233 MHz, if an instruction takes one to one and a half cycles (an assumption), a whole board is 4 to 6 milliseconds flat and 9 to 13 raised, a dragged tile about 1, without the copy to the screen. `dx_shades` is 14 million instructions, 60 to 90 milliseconds: only after a change of theme.

## Against MAGPIEdx
`compare/` compiles MAGPIEdx's own `board_image.rs` and `appearance.rs`, unchanged, and draws turn 16 of a real game (`samplepos/`) with them ("picture"); and shows the same position with its `main.css` in headless Chrome ("app"). The 15 x 15 squares, mean difference a channel out of 255, and the share of pixels where no channel is off by more than 12:

| | ours / app | ours / picture | ours / picture with the 800 letters | antialiasing off / app | picture with the 800 letters / app |
|---|---|---|---|---|---|
| 640 dark flat | 4.15, 95.2% | 5.72, 93.6% | 5.47, 93.8% | 4.33, 95.8% | 4.34, 92.7% |
| 640 dark raised | 4.81, 94.2% | 6.16, 93.3% | 5.91, 93.4% | 5.31, 94.4% | 5.22, 91.5% |
| 640 light flat | 3.39, 96.1% | 4.71, 94.0% | 4.46, 94.1% | 3.44, 96.0% | 3.40, 93.4% |
| 640 light raised | 4.34, 94.2% | 5.16, 94.1% | 4.90, 94.2% | 4.63, 94.3% | 4.28, 92.9% |
| 800 dark flat | 2.98, 97.2% | 3.87, 96.6% | 3.19, 96.9% | 3.58, 96.9% | 1.81, 96.5% |
| 800 dark raised | 3.19, 97.3% | 4.46, 95.6% | 3.77, 95.9% | 4.09, 96.7% | 2.37, 95.4% |
| 800 light flat | 2.42, 97.5% | 3.32, 96.9% | 2.65, 97.2% | 2.88, 97.1% | 1.71, 96.8% |
| 800 light raised | 2.84, 97.0% | 4.08, 95.4% | 3.39, 95.7% | 3.52, 96.7% | 2.29, 95.7% |
| 1024 dark flat | 2.80, 97.5% | 4.19, 96.1% | 3.43, 96.4% | 3.11, 97.6% | 1.79, 96.4% |
| 1024 dark raised | 2.99, 97.4% | 4.61, 95.4% | 3.84, 95.7% | 3.61, 97.5% | 2.07, 95.8% |
| 1024 light flat | 2.17, 97.6% | 3.39, 96.0% | 2.63, 96.2% | 2.45, 97.5% | 1.27, 96.3% |
| 1024 light raised | 2.49, 97.4% | 4.07, 95.5% | 3.30, 95.8% | 3.04, 97.2% | 1.81, 96.4% |

The square of its blank alone, ours / app, 800 light:

| | flat, lower | flat, upper | raised, lower | raised, upper |
|---|---|---|---|---|
| Inset square | 3.37, 95.8% | 4.01, 94.9% | 4.23, 93.7% | 4.93, 92.9% |
| Thin circle | 7.00, 85.2% | 7.79, 82.9% | 8.33, 83.3% | 9.11, 81.4% |
| Color only | 2.50, 97.1% | 2.97, 96.2% | 3.36, 94.9% | 3.91, 94.0% |
| Tinted disc | 3.22, 94.8% | 3.70, 92.8% | 3.71, 92.7% | 4.29, 90.7% |
| Tinted tile | 2.51, 97.1% | 3.06, 96.2% | 4.14, 94.2% | 4.74, 93.4% |

The circle differs most because its line is on whole pixels, half a pixel higher than the app's. Plain premium squares: 2.3, 97.6%. (Until 24 December 2026 the sample was a made-up board with fewer tiles; tiles differ more than empty squares, so its figures were about 0.2 to 0.8 lower. Comparisons in the next paragraph are from that board.)

Against the app, the drawn smooth letters were nearer than plain coverage at 640 (3.35 instead of 3.56, dark flat) and further at 800 and 1024 (2.92 instead of 2.66, 2.60 instead of 2.43; all with the palette of then): the app blurs an edge that lies between two pixels, and here that was given up on purpose. At 640 the heavier labels cost 0.4 by this measure, since they are larger than the app's; at 800 they and the palettes gained 0.3.

The app and the picture differ from each other because **the picture's tile letters are lighter than the app's**. `board_image.rs` asks for the family "Inter" at weight 800, but `inter-tiles-800.woff2` calls its family "Inter ExtraBold", so the renderer takes the labels' semi-bold for the capitals. We follow the app. (A fault in MAGPIEdx; not touched.)

Where the sizes force a departure, or we chose one:
* Strokes and heights of tile letters are whole pixels: a letter's stem is 3, 4, 5 pixels where the exact size gives 2.9, 3.6, 4.7. Letters are placed on whole pixels, so some stand half a pixel off the middle.
* Values would be 4, 5, 6 pixels high; they are 5, 6, 7, to be read. Premium labels are 6, 7, 9, a row more than exact at 640; their stems are 1.2, 1.47, 2 pixels, those of the coordinates 2. Coordinates are 7, 9, 10 rows high (the app's 12 pixels are 9); two figures of that size would not fit left of the board at 640. With antialiasing off the labels' stems are 1, 1, 2.
* Gaps are 1 pixel, as in the app (the picture has 0.7, 0.9, 1.2). Corner radii are the picture's, scaled (tiles 2.9, 3.6, 4.6); the app keeps 4 at every size.
* The rack has gaps of 2, 3, 4 pixels where the app has 5 to 8, and a held tile rises 3, 4, 6 instead of 6, its ring at 640 is 2 wide instead of 3: that is the room between board and rack.
* **A dragged tile in the raised style keeps sheen, edge and foot**, as was asked. In MAGPIEdx it turns flat while it is dragged (`tile-drag.js` copies only its color). It also keeps the chosen case.
* A dragged tile is opaque (MAGPIEdx: 90%), its corners are never smooth because anything can lie under them. Its shadow has MAGPIEdx's depth and blur, mixed from 9 depths in a pattern of dots. Where it cannot be dropped it is a paler ivory tile instead of a half transparent one.
* A raised tile's shadow is drawn in the gaps only; the 3% that would fall on the second pixel, on the square to the left and above, is left out.
* The star is a drawn shape: MAGPIEdx's font files have none, and it takes the system's.
* Heat map: `dx_square` with `DX_HEAT(n)`, n from 1 to `DX_HEATS` (11), or'ed to the flags. Palette entries 192 to 255 (`dx_heat_colors`, of the theme chosen): 11 for each kind of square, then 9 shades for labels. Call `dx_heat_ready(dac)` after each change of palette. `tools/mkheat.py` makes `dxheatdat.h`; with `-v` it says how far off the colors are. `dxtest check` draws every heated square in every size and look.
* Not here: players' marks, the score badge, colors and letter sizes of one's own, rows labelled with letters. None is on by default.

Pictures: `pictures/`. `blanks_800x600_light.png` has every mark, case and style; in the others every letter on the four faces and the states are right of the board, where the panel will be.
