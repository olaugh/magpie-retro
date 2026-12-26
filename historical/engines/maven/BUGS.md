# Faults of Maven by build
Rules: nothing is mended. Matches use the programs as released; a crash or an illegal play loses the game. No code or word lists here.

How a fault is known:
- **seen**: happened in the original Mac program (captures in `~/sources/jan14-aviary/research/mac-maven-analysis/analysis/toolchain`, rescored here by an independent scorer)
- **read**: read in the original's machine code for this file. Older prose in that analysis was not trusted
- **recon**: measured in the C reconstruction of the Mac program. That gives rates; it is not proof about the original

Mac addresses are CODE segment + offset including the 4-byte header; A5-n are globals. Windows addresses are those of `maventwl.exe`, whose code is the same in all three Windows builds. Tests: `work/test/mv.c`.

## Does Maven have to be restarted?
- **Mac, "Both" lists: yes, it matters.** Fault M1 lasts until the program is quit, so equal positions need not give equal answers. As users ran it, Maven stays open between games. State the choice for each match. Suggested: one launch per game, so that games are independent; the fault can still strike within a game.
- **Mac, one list: no effect found.** 150 games in a row without restart, and 550 games restarted each time (13,096 positions, looking at history within the game): each choice equal to that of a fresh start. The program's work memory filled with 0, 170 or 255 between searches gave identical results, and old contents kept from the search before gave identical results too (60 games). (recon)
- Windows: M1 is absent. 81,581 positions, asked game after game in one run, gave the same answers as separate starts of the native version.
- Simulation uses the clock and random numbers, so it never repeats exactly, in any build.

## Faults that change play
| # | builds | fault | known | effect | crash |
|---|---|---|---|---|---|
| M1 | Mac, "Both" lists only | **Buffer overrun.** The routine that lists the letters fitting a crossing word (CODE37+0x3ce, writes at +0x458 and +0x486) appends one letter per list and never checks the length. The buffer at A5-1778 has 32 bytes; with two lists a letter counts twice, so a blank on an open square can give up to 52. Next to it (A5-1746) is a constant table "this row has no word premium", read at CODE37+0x86c. Overwritten rows, from row 1 upward, lose their double and triple WORD squares until Maven is quit | **seen**, read, recon | Plays there are undervalued and the wrong score is also added to Maven's own total (CODE7+0x29c). Seen: ORGANDIE shown first at 61, true 149; UP 23, true 27; 7 wrong scores in 7,190 captured plays; damage after 363 of 732 searches. Recon, 150 games without restart: another first play in 343 of 3,524 positions (10%), 104 games touched, 22 plays with a wrong score. Restarted each game: 5 of 150 games touched. With one list: 0 wrong scores in about 5 million plays | not seen |
| M2 | Mac, all lists; all Windows | **Register used before it is set** in the late search (8-16 tiles unseen). CODE36+0x4da saves A2, reads four bytes through it at +0x59c to +0x5d4 and first sets it at +0x5f4. Windows: the same with EDI at 0x431b5f-0x431baa, set at 0x431c0d | **seen** (Mac, EBON and RETREAD captures), read in both | The bytes decide whether a possible reply is taken as already counted, so late plays are misvalued. The pointer is left by the scorer of the same play, so the result depends on the position, not on history. With the register set as clearly meant, the first play differs in 33 of 1,501 late positions with TWL98 (2.2%) and 26 of 1,037 with both lists; greatest change 19.5 points (recon) | not seen; possible through the check at +0x622, see W1. On Windows the pointer comes from the scorer's own table (0x43d14e), so it is readable |
| M3 | Mac; Windows | Table read one place too early (CODE36+0x72 to +0x92; Windows 0x431452-0x43148c) when a letter of a reply is supplied only by a blank | read in both, recon | reads the previous letter's last entry: a count of replies in late play is slightly wrong. Common; effect on the choice not measured | no, the memory is valid |
| M8 | Mac; all Windows | **A value worked out and dropped** in the late search: own rack keeps the Q and a blank but no U, and the bag will be empty. Mac CODE36+0x108c computes the worth of that, +0x10a4 jumps past the addition; Windows the same at 0x432b25 | read in both; in the native versions | plays that keep Q and blank are valued as if that were worth 0. Rare; effect not measured | no |
| M9 | Mac | **Sums cut to 16 bits** in the late search when a Q is exchanged or may still be in the bag (CODE36+0xab8 on). Windows does the same sums whole (0x432161, 0x432266, 0x432770) | read, **run**: 8 of 66,630 fresh Windows positions showed it | an exchange with the Q can be missing from the Mac's list or many points off. Rare | no |
| W6 | all Windows | **Empty function in the late search.** 0x432ee0 should add up the value of the tiles the opponent keeps (Mac CODE36+0x133a). It returns at once, so its callers (0x431619, 0x431ae0, 0x431dc0) use what the register EAX happens to hold: in its low half the number of tiles left | read, **run** (bare PC) | late plays misvalued; see W7 | no |
| W7 | all Windows | **Result never set.** 0x4313ea should count the ways the opponent can hold a reply. It returns the low half of its caller's stack address plus a small number, multiplied modulo 65,536 and capped. So Windows Maven mostly takes it that the opponent has the reply. The answer depends on where the stack lies: perhaps another play under another Windows. Our versions use the address seen under Windows XP (one measurement) | read, **run** | with W6 and M2 the main reason why Windows chooses another play in 47% of late positions | no |
| W8 | all Windows | **Stops itself in ordinary late play.** M2 on Windows: EDI points to 0x50a48c or into the tables at 0x50a4b0, and by chance the bytes there look like a play already counted. Then the check "score <= q->threat.score" or "q->tiles_played EQ tiles_played" (LATEANAL.CPP, lines 0x17c and 0x17b) fails and the program ends | **run**: 17 of 8,911 late positions of the golden data; the native version predicts all 17 | crash in 16 of 4,500 games with the Mac's words and 6 of 3,600 with the program's own list: together about 1 in 370 | **yes** |
| W9 | all Windows | **Stops itself when fewer than four different letters are unseen** in the late search (check "x_tile", LATEANAL.CPP line 0x63e, at 0x4339c6), for example with I and L only | read, **run**: 1 of 66,513 fresh positions | the program ends; as released this is a forfeit |
| G1 | Mac and Windows | **Two endgame positions taken for one.** Known positions are found by a 32-bit number made from 16 random values, and nothing checks that the position is really the same. Windows never seeds its generator, so the values depend only on how many random numbers were drawn since the start | read, **run** on Windows (game 2069 turn 119 of win2-MAVEN2: two different plays share one node; 353 rounds of search instead of 350, same list) | rarely another endgame value or play |

## Small ones (Mac)
| # | fault | known | effect |
|---|---|---|---|
| M4 | Simulation, refill of racks: a tick count at fp-132 (CODE31+0x7e0) is written only at +0x808, which is skipped when the bag cannot fill the rack; read at +0x870 | read | only disturbs which tile is left over when exactly one is; the choice is random anyway |
| M5 | Exchange path of the simulation (CODE31+0x184) takes the length of a word buffer that is not filled (fp-50, at +0x5c4) | read | none: used only for plays of 50 points or more, and an exchange scores 0 |
| M6 | Comparison of disk names (CODE23+0x17a) leaves out the last letter | read | could confuse disks named alike but for one letter |
| M7 | Other registers and locals: every engine segment (CODE 3, 4, 13, 28-32, 35-45, 53) searched by script for reads before writes. All other hits were read and are harmless: values read back into a register at exit, or paths that cannot happen. One of these is a safe guard in CODE37+0x1050, reached only for a play of no tiles | read | none |

M4 and M5 were first reported by the coordinating session and checked here independently, as was M2.

## Reported by users of the Windows builds, not checked
From the "Installation & Usage Notes" kept with the program:
- W1 (**explained 25 December 2026 by W8**: the same check fails in ordinary late play too, not only in simulation; what follows was written before): **simulating late in the game with "late-game" or "end-game" boxes ticked can crash.** Cause unknown. The program ends itself when an internal check fails (0x47029c), and it holds many: "++loop_count < 200", "optim >= pessim", "unscount - i < LENGTH(pascals_triangle)", "score <= q->threat.score". The last sits in the routine of M2. Its Mac counterpart (CODE36+0x622) stayed silent in about 230,000 passes of the released behaviour, but fired once in a test build where M1 was mended and the register of M2 set as meant (WHEEZLE after ELEGIZE). So the check can fail in principle, and M2 decides when it is reached: a possible cause, not a proven one. Simulating with both boxes ticked in the reconstruction (373 positions) raised nothing either. **For matches: do not tick them, or expect forfeits.**
- W2: Maven sometimes plays by itself and credits itself with the points; loading `analyze.mvn` avoids it.
- W3: a pass cannot be simulated. W4: tiles must often be dragged twice; letters come out garbled.

## Found by comparing the Windows tables with the Mac's
- W5 (all Windows builds; read): **digits lost in the stored statistics.** Several sums of squares are 10 or 100 times too small, as if printed to 6 digits and cut. Twelve stored values (LLL, FIY and ten for letters on or beside premium squares near the edge) are therefore not pulled toward 0 as the Mac does. Changes play a little; not measured apart. No crash.
- The other 37 different values are a different set of numbers, not shown to be a fault. See VERSIONS.md.

## Limits, not faults
- Exchanges are offered only up to 79 tiles on the board, a pass only from 86; between them neither unless there is no play.
- The opening play is always horizontal. At most 10 plays are ranked. The word lister stops at 1,000 words.
- "United Kingdom" alone lacks words common to both lists: play OSWI with "Both".
- maventwl.exe has no words over 12 letters and 134 false ones; MAVENDD.EXE lacks most long words (VERSIONS.md).
- Endgame search is not exact but near: with at most 8 tiles in both racks, the best play in 540 of 546 positions, 39 points lost in all, 14 at most (exact search, recon).

## Checked and found right (recon)
Move generation against a brute-force generator, 150 games each with North American, United Kingdom and both lists: no illegal and no missing play in over 7 million. All scores right except M1. No exchange with fewer than 7 tiles in the bag. No internal check failed in over 20,000 positions. A build with address and undefined-behaviour checks reported only M3.

## Unchecked
- Whether an internal check can fail in the original outside the runs above. On a Mac without a debugger that means a system error, so a forfeit.
- "Error 12" on opening a hand-made game file with passes (seen twice by the older analysis; may be the file's fault).
- Said by the older analysis, not verified here: after Open, one blank's value is wrong in the mirrored board until it is redrawn (CODE7+0x18c); a failed load leaves the file open; errors when saving are ignored; Open gives the move back to the human.
- Windows: the search was run on a bare PC (`work/winreal`); menus, simulation and files were only read. MAVEN.HLP was not decoded.
- Rack inference in simulation; games between Maven and itself through the real screen; the engines inside the Hasbro and Infogrames games (the 1996 and 1997 ones contain the same late-search checks, so M2 is likely there).

## Errors of the reconstruction, not of Maven
The VID difference, BURR and ENDGAME-403 in the old analysis were mistakes of the reconstruction.
