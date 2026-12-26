# magpie-wii: state at the restart of the Mac, 26 December 2026

A working paper for whoever goes on; README.md and DESIGN.md (both still to be written) replace it. The brief is beside it: port-brief.md (binding). All paths are from this directory.

## The task
Finished, playable MAGPIE for the Nintendo Wii, from magpie-gamecube (read-only, as everything outside this directory and /private/tmp/claude-501/magpie-wii). In order: boot as a homebrew .dol; Wii Remote (pointing and dragging, sideways, buttons only, Classic Controller, GameCube pad, USB keyboard); 480p in 16:9 and 4:3 with nothing oblong; use of the memory; stronger play; saves; HOME, power, reset, battery and disconnection. Tests windowless, play.sh for the owner (never open it), at the end a report (the brief says what is in it).

Later messages from the coordinator, which pass on the owner's wishes for the memory:
1. Speed with ONE lexicon comes first; both on one download is second; separate US and UK releases are fine. Do not hold both in memory if that costs speed. Both may ship together, one loaded at a time, if loading is bearable. This replaces "both lexica loaded at once".
2. The owner proposes the word map (WMP) without the two-blank tables. Order of trials: first the compact map of magpie-nspire/wmp (cwmp.h, mkcwmp.cpp builder, wgen.c search, wtest.c test; no RESULTS.md there): NWL23 7,659,392 bytes, CSW24 10,735,040; two blanks by trying each letter for one and the one-blank table for the other. On a simulated ARM926 best play 0.7M cycles against 1.9M (no blank), 0.8M against 17.3M (one), 1.4M against 45.3M (two), against the graph search in plain C. Never timed on a PowerPC. Time it in MEM1 and in MEM2.
   Then the larger ones: without two blanks 40.2 MB (NWL23), 55.5 MB (CSW24), from play/pentium-dos/{NWL23,CSW24}.WMP, 32-byte entries; tighter entries (32-bit fingerprint and 26-bit mask, 8 bytes; a false hit is harmless if the lookup that follows compares the whole key).
   Also the full KWG with GADDAG (4.7, 6.0 MB). Measure whole searches and whole playouts with recorded real positions and a cache and wait model, against the GameCube engine; prefetch (dcbt) may matter. Keep the map only if it wins; report the numbers either way. Plays must stay identical to the reference engine's, blanks included. magpie-dos/p5sim/README.md may help to judge the model.
   Measured here: 48,580 KB of MEM2 were free with the heat maps already in it (one for each of MAXTURNS turns), 2,989 KB of MEM1 with both lexica (995 and 1,234 KB) and 8 MB of endgame tables in it. MEM2 usable: 90000800 to the word at 80003128, about 933E0000.

## Works, tested in the emulator
- Emulator: build/dolphin/Binaries/wiiemu, windowless (tools/emu/emu.cpp, remote.h, edit.py, cost.h; tools/mkemu.sh). Its head comment lists the script's commands. The remote's camera dots come from Dolphin's own reckoning, so signs are checked independently.
- build/magpie.dol starts directly; remote connects over our own Bluetooth stack (wii/bt.c); title, new game, MAGPIE thinks, pointer, hover, drag and drop, click to hold, light and dark, 16:9. The sensor bar below the television (-low) as well as above.
- Whole games by the robot, seed 1 to 4 and 7, level STATIC PLAYS, untimed, both lexica: pointer, remote sideways, Classic Controller, GameCube pad. Each 0 BAD, 0 texts cut, all plays the same as the Mac build's best (tools/checkgame.py). Texts in work/early/t1 to t7.txt. Early pictures in work/early/*.png.

## Written, never run or never tested
- wii/sd.c, store.h (saves on the SD card, FAT16/32, /apps/magpie/MAGPIE.SAV or MAGPIEJ.SAV): every run so far was without a card.
- HOME menu, power, reset, remote lost, low battery (shared/ui.c: own(), house(), off_now(); wii/ios.c: sys_leave()); USB keyboard; Nunchuk; letter picking by click; options DISPLAY, screen shape, how the remote is held; signs on the rack while R is held (t3.c, stamp()); sight of the camera moving, flat tiles.
- 4:3 (-43): a run with pictures was stopped by the restart, none has been looked at. Interlaced (-int), PAL (-pal).
- build/magpie.dol is older than the last changes of wii/in_wii.c and shared/ui.c: make it again first. build/robot.dol is up to date.

## Not begun
- tools/emu/play.mm is still the GameCube's: must become wiiplay (mouse as pointer, remote.h, SD image, no EXI card), then play.sh.
- tools/*.sh but robot.sh and shots.sh still speak of gcemu, .iso and mkdisc.py (same.sh, shot.sh, pictures.sh, savetest.sh, egrun.sh, egcon.sh, pegcon.sh, matches.sh, hostmatch.sh). mkcard.py, mkdisc.py: not needed here.
- cost.h is the GameCube's model (L2 9, memory 70 cycles): adapt to 729 MHz and give MEM2 its own, slower figure.
- Engine work as above; stronger settings; match against the GameCube's settings (hostmatch CLOCK_SCALE: GameCube 20/28, Wii about 13.3/18.7 for each side).
- JOHN image (make build/john.dol), apps/magpie/ with boot.dol, meta.xml, icon.png 128x48; sametest, egbench, pegbench, matchtest on the Wii; robot games with clocks, FULL POWER, watching.
- README.md, DESIGN.md with licences (Dolphin GPL-2.0-or-later; libogc2 zlib, lwbt BSD, wiiuse as references read), pictures/ from real games.

## Next steps, exactly
    cd /Users/john/sources/dec24-consoles/magpie-wii
    nice make -j4 build/magpie.dol build/robot.dol
    tools/robot.sh t5 5 1 0 0 1 2 2          # NAME SEED GAMES LEXICON WATCH CLOCK LEVEL LEVEL2; seed % 4: 0 pad, 1 pointer, 2 sideways, 3 classic; seed % 3: 0 as the console's menu, 1 16:9, 2 4:3
    tools/shots.sh build/magpie.dol OUTDIR [-43] f 100 p 650 130 f 20 k a 4 f 60 s 1      # OUTDIR/1.png as the television shows it; S=2 twice as large
1. Pictures in 4:3 and 16:9 from real games, looked at enlarged. With the first good one a short message to the main session (SendMessage, to be loaded by ToolSearch).
2. SD card: make a FAT16 and a FAT32 image, -sd IMAGE; then power cuts with the script's "cut N" (tools/savetest.sh to be adapted).
3. HOME, power, reset, off 0, on 0, bat 5, -kbd.
4. Engine measurements, in the order above. 5. The rest of "Not begun".

## Decisions taken
- .dol, no disc image: nothing of Nintendo's is needed and Dolphin starts it directly. Own code for the system software's mailbox, Bluetooth and SD; nothing linked. Only remotes that the console already knows (no pairing).
- The picture is 720 x 480 dots; places are in units a line high (wii/t3.h, Geo). Panel dot for dot, board and tiles four times as large and made small; round signs have their own drawing for 16:9.
- 16:9: rack under the panel. 4:3: rack under the board.
- Buttons, upright: A click, or lay when it does not point; B back; 1 turn the arrow; 2 play; - unseen; + menu; HOME. Sideways: 2, 1, B, A are the pad's A, B, X, Y (wii/in_wii.c).
- Panel texts name a GameCube pad's buttons; panel.c shows those of what is held.
- A game lies on the SD card in two copies, the older one is written.

## Open
- Both lexica in one program or two builds: after the measurements. Now both are embedded.
- Memory for the endgame's table: more of MEM2, after the word map's needs are known.

## Defect seen in the GameCube's copy, not changed there
magpie-gamecube/shared/ui.c, wait_event(): with an idle function that has nothing to do (a review without a simulation) working() is never called, so what moves on the screen stands still there. Fixed here only.
Robot traces: seed + 4096 prints every press and key.
