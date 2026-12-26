# Faults of Macondo by version
Rules: nothing is mended silently. Each fault has a number, the versions it is in, how it is known (**seen** in a run, **read** in the source or the author's commit, **mended in** the first release that holds the change, by `git tag --contains`), what it does to play, whether it can crash, and its reach as in section 12 of `research/TOURNAMENT-PLAN.md`: *match* (can change a play or crash the engine in our harness), *history* (depends on what the process did before), *check* (word checks only), *outside* (shell, web, game files). Matches use the programs as released; a crash or an illegal play loses the game.

Versions built and run: 0.2.10, 0.2.11, 0.4.4, 0.4.8, 0.4.13, 0.5.0, 0.6.1, 0.6.4, 0.6.8, 0.8.5, 0.8.10, 0.10.1, 0.11.5, 0.12.3, 0.13.1, 0.14.0, 1.1.0 (why: `README.md`). "Read" ranges cover releases between them that were not run. Lines are those of the first version named that was built, in `work/macondo-VERSION/`. "N of 4,791" are positions of 200 games between static players; "of 299" and "of 272" are positions of real games with the bag empty.

## Reach: match
| # | versions | fault | known | effect | crash |
|---|---|---|---|---|---|
| MC1 | 0.6.0-0.6.4 | Cross sets, tiles on both sides of a square: the search of the right part starts one arc late, so the first letter is lost (`cross_set/cross_set.go:315`, came with the new word graph). A smaller part of it stayed in 0.6.4 | seen in 0.6.1; mended in 0.6.4 (ccb96500) and 0.6.5 (9142fcd8) | 5 legal plays missing in 2 of 4,791, once the highest scoring one; no illegal play. 0.6.4: none missing in 4,791 | no |
| MC2 | 0.6.0-0.6.2 | `IsVowel` is always false for the opening play, so vowels beside premium squares cost nothing (`equity/opening.go:40`) | seen in 0.6.1; mended in 0.6.3 (851e3fbc) | value differs in 68 of 222 openings, another play in about 21 | no |
| MC3 | 0.8.0-0.8.5 | Endgame out of time: the unfinished line replaces the last finished one (`endgame/negamax/solver.go:445, 527`); when it is empty the computer player takes `seq[0]` of nothing (`ai/bot/elite.go:117`) | seen in 0.8.5; mended in 0.8.6 (5fb917d6). A solve stopped before its first ply is done could still crash up to 0.13.9 (9432a159, 0.14.0): read, never seen | 10 crashes in the 65 of 299 endings that used up their 5 s; 5 of 40 games moved by the program's own game at 2 s a turn end in it, so it is not made by loading | **yes, a forfeit** |
| MC4 | 0.13.0-0.13.7 | Word map: the table of anchors is too small when a row has many separate groups of tiles (`wmp/movegen.go:419`, index 71 of 64) | seen in 0.13.1 on a made-up row (D.M.C.A.I.A.I.N with EORTZTO); 0.12.3 and 0.14.0 play it; mended in 0.13.8 (d60e39b7) | simulation only; never in our games. By section 12 a forfeit only if ordinary play gets there: not shown | yes, very rare |
| MC5 | 0.2.10, 0.2.11, 0.4.4-0.4.8 | Plays pass through a Go map, whose order is random, and an unstable sort (`movegen/movegen.go:400` in 0.2.10, `327` in 0.4.4); gone in 0.4.9 | seen: the same position asked nine times gave two answers | only which of equally valued plays is taken: 40 to 59 of about 2,330 positions (0.2.10, 0.2.11, 0.4.8); in 0.4.4 none seen. A run cannot be repeated exactly | no |
| MC6 | 0.4.4-0.4.9 | Simulation: the value of a play is added up by several threads without a lock (`montecarlo/montecarlo.go:91`) | seen in 0.4.4 (20 reports of the race detector on 3 positions, 3 threads); 0.4.13 clean; lock added in 0.4.10 | figures, and so the choice, can be off; size not measured. None with one thread | not seen |
| MC7 | 0.7.0-0.8.10 | The endgame's hash table is shared by threads with a lock that does nothing (`endgame/negamax/transposition_table.go:98`) | seen in 0.8.5 (23 reports on 3 positions); 0.10.1 clean; mended in 0.9.0 (52dfa496) | a torn entry can give a wrong value or an impossible move. None with one thread | possible, not seen |
| MC8 | 0.5.0-0.8.6 | The simulating computer player takes the first of all plays, also one that its own pruning had given up (`ai/bot/elite.go:194`) | read; mended in 0.8.7 (1d151ae4) | 0 of 120 simulations each in 0.5.0 and 0.8.5 (6 s, one thread, 30 to 35 of the plays given up) | no |
| MC9 | 0.8.7-0.10.6 | The order that should put given-up plays last contradicts itself when two of them are compared (`montecarlo/montecarlo.go`, `sortPlaysByWinRate`) | read; mended in 0.10.7 (9e23e527) | 0 of 120 simulations in 0.10.1 | no |
| MC10 | 0.8.6-0.8.10 | Pre-endgame, one tile in the bag: a pass counts as a sure win before all replies to it are examined, and then cuts off everything else (`preendgame/peg.go`; early cut-offs are on in the player from 0.8.6) | seen in 0.8.10; mended in 0.9.0 (d3b48cdf) | passes in 4 of 36 positions (20 s; also at 5 s, and 5 at 2 s) where every other version plays for 20 to 36 points | no |
| MC27 | 0.8.6-0.10.7 | Pre-endgame out of time before any play is judged: the list of winners is empty and the player takes its first (`ai/bot/elite.go:171` in 0.8.10, `176` in 0.10.1) | seen in 0.8.10 and 0.10.1; 0.8.5 and 0.11.5 on: none; mended in 0.10.8 (52866df1) | 36 close positions of real games, one thread: at 2 s 6 crashes (0.8.10) and 7 (0.10.1), at 5 s 1 and 2, at 20 s 1 and 1. More time and threads make it rarer | **yes, a forfeit** |
| MC28 | 0.8.0-0.12.4 | Pre-endgame, the rest: other cut-offs, races, order of ties (01f09a28, ff7736d8, 1f50308f, ec5825b6, mended in 0.9.0); spread too high for plays that do not empty the bag, stack of states too short, race at the end (c7e272b5, 961c6412, 36aac9e5, mended in 0.13.0) | read; not seen | not measured | possible (stack) |
| MC11 | 0.7.0-0.13.9 | Endgame with several threads: hash values of another depth used, windows closed too early, lines cut short (4ef540c8, 278700aa, 52309246, mended in 0.14.0); 0.7.0, 0.7.1 also deepen wrongly (ed71ffb1); 0.11.x keeps lines of a trial search (54f8b64c, 0.11.6) | read | with one thread 0 to 2 of 272 not the best (table below), 0.14.0 none; with more threads not measured | no |
| MC12 | 0.9.0-0.9.6 | Panics when the endgame runs out of time (f578b3a6, mended in 0.9.6) or the rule for stopping a simulation meets a short list (1419af2d, 0.9.7) | read; no version of ours has them | none in our set | yes |
| MC13 | 0.12.3 and before | Bounds used to order the search for the best play differ from the true values in rare cases, and ties have no fixed order (12b38ebf, a1fae364, mended in 0.12.4) | read | 0.11.5, 0.12.3, 0.13.1 and 0.14.0 give the same static play in all 4,791: none seen | no |
| MC14 | 0.5.0-0.13.2 | Simulation of decided positions: chances near 0 or 1 are ranked by noise (6e42195c, mended in 0.13.3; a first step, 9c93d8bb, in 0.8.7) | read | points at the end, hardly wins | no |

## Reach: history
Our front end loads each position afresh and sets the count of scoreless turns to 0, so none of these shows in a match; they show in the program's own games.
| # | versions | fault | known | effect |
|---|---|---|---|---|
| MC15 | to 0.8.6 | Scoreless turns: kept from one game to the next (614a5986, mended in 0.4.5); not set back by tiles that score 0 (1059f42a, 0.4.10); crash after six of them (dba68d38, 0.4.10); counted wrongly by the endgame after earlier passes (ce7fb067, 0.8.7) | read | a wrong end of the game near passes; a crash in the shell |
| MC16 | 0.7.0-0.8.2 | The endgame's table is allocated again and never given back (99bc0f5f, mended in 0.8.3) | read | memory grows in a long process |
| MC17 | to 0.13.7 | A simulation draws from the random stream of the game being played (3c7b212b, mended in 0.13.8) | read | tiles drawn later depend on the simulation; our harness draws them itself |

## Reach: check
| # | versions | fault | known | effect |
|---|---|---|---|---|
| MC18 | 0.6.0-0.6.5 | An index error when a word is turned into tiles, for alphabets whose tiles can hold several signs (Catalan) (1c082737, mended in 0.6.6) | read | none in English. All built versions tried (0.2.10, 0.4.4, 0.4.8, 0.5.0, 0.6.1, 0.14.0, 1.1.0) judge 197,964 strings rightly |
| MC19 | 0.6.0, 0.6.1 | An exchange with a blank is refused by the program's own check of moves (ef826a86, mended in 0.6.2) | read | the computer player's choice is not checked that way |

## Reach: outside (read only)
- MC20, to 0.4.4: a rack with an exchanged blank is written without it, and reading the game back crashes (5dfe0e04, 0.4.5); boards made without a word graph have no cross scores (87c92a64, 5a07a6f3, 0.4.5); endless search for the data directory (a58a7ff3, 0.4.5).
- MC21, 0.2.10: after six scoreless turns the racks are not taken off (`xwordgame/game.go`, about 156); `RestoreFromBackup` copies the count of tiles the wrong way round (`board/board.go:415`). In its own games only.
- MC22, 0.2.11: with a list that has no leaves of its own the program stops on a nil pointer.
- MC23, to 0.10.1: inference reads exchanges wrongly and simulations use its racks wrongly (757caf57, f7f0b0b4, 0.10.2). Inference is not entered.
- MC24, 0.4.5-0.4.8: the weaker computer player of level 4 (common words only) never exchanged, and passed when it had no common-word play: its base chance was missing, so 0 (4beebd6c, 0.4.9). Its tile plays were not affected. (Corrected 2026-12-25; it said "filtered every play".)
- MC29-MC33 concern only the Woogles bots; all read, none reproduced. Details in WOOGLES-BOTS.md section 7, there W1-W5:
  - MC29, 0.9.9-0.14.0: "long word" tested against the exchange limit; wrong in Spanish, no effect in English (f3a68e4d).
  - MC30, 0.4.5-0.14.0: a chance bot passes when every roll fails, though it has plays. May be intended.
  - MC31, 0.4.5-0.14.0: common-word bots pass every turn if their word list is missing.
  - MC32, 0.8.6-0.14.0: BestBot forgot tiles known from a phony taken back after one turn (d20736b6).
  - MC33, Zig engine before 1.0.9: `go auto` could pass in an ending when the clock stopped its only search (3bec8eed).
- MC25: replay of passes (aa456c55, 0.13.2) and of games ended by scoreless turns (183b7119, 1.1.0); racks of more than 7 tiles (222e2303, 0.12.3); a known rack of the opponent forgotten (32ff8f10, 0.12.3); shell and web (04112454 and others).
- MC26: with a pre-endgame table, exchanges and passes were given its figures too (c0c8b651, 1.0.0), also with the bag empty (0d3ac3ac, 0.15.0-rc.1). The table sent out with all Go versions is empty, so nothing happens.

## Never in a release
Overflow of a counter in the endgame (e6134a4f); early stopping of simulations (a4f1b930); three faults of word maps (dbb5e267, 80c5acc7, 3ad914ad); hash collisions (65b61032).

## Limits and tuning, not faults
- 0.2.11-0.4.13: the endgame looks 4 plies ahead and has no limit of time; one of 895 endings took 0.2.11, 0.4.4 and 0.4.8 more than 60 s each. 0.4.13 also leaves out the finer estimate at the end of the search (17e3ab52), which explains its worse endgames.
- The endgame solvers end a game after two passes in a row, not six scoreless turns.
- 1.1.0's computer player goes out at once if that wins, without looking for more points (`winout`, SIU.md): all its 9 plays below the best are of this kind.
- Pass is worth -50 in 0.8.10-0.14.0 and by the rack kept in the others.
- Leaves are never those of TWL98 (README).

## Checked and found right
- Moves and scores against an independent brute-force generator: 300 positions and 260,202 legal plays in every version, no play missed, illegal or misscored except by MC1; 0.6.1 and 0.6.4 on all 4,791 positions (4,038,746 plays).
- Our loading against the program's own game: 100 games, about 2,330 positions a version, same play, value and list of plays in 0.4.4, 0.4.13, 0.5.0, 0.6.1, 0.6.8, 0.8.5, 0.8.10, 0.10.1, 0.11.5, 0.12.3, 0.13.1, 0.14.0; in 0.2.10, 0.2.11 and 0.4.8 only ties differ (MC5). 1.1.0 has only been compared with 0.14.0, not with its own game.
- Static play in 4,791 positions: 0.4.8 = 0.4.13 = 0.5.0 but for ties; 0.6.4 = 0.6.8 = 0.8.5; 0.11.5 = 0.12.3 = 0.13.1 = 0.14.0. Other steps are new tables of leaves, MC2, or in 1.1.0 a pre-endgame table and the order of ties.
- Race detector (3 threads; 3 simulations and 3 endings each): 0.4.13, 0.10.1, 0.12.3, 0.13.1, 0.14.0 clean; 0.5.0 and 0.8.5 have one more, harmless, on the mark of a given-up play (`montecarlo.go:509`/`520`).

## Endgames against exact search
299 endings, one thread, 5 s (0.2.11-0.4.8: no limit); 272 could be searched to the end.

| version | not the best play | points lost a position | result changed | crashes in 299 |
|---|---|---|---|---|
| 0.2.11, 0.4.4, 0.4.8 | 6 (2.2%) | 0.04 | 1 | 0 |
| 0.4.13 | 18 (6.6%) | 0.35 | 1 | 0 |
| 0.6.8, 0.8.10, 0.10.1, 0.13.1 | 1 (0.4%) | 0.01 | 0 | 0 |
| 0.8.5 | 0 of 267 answered | 0.00 | 0 | **10** |
| 0.11.5, 0.12.3 | 2 (0.7%) | 0.02 | 0 | 0 |
| 0.14.0 | 0 | 0.00 | 0 | 0 |
| 1.1.0 | 9 (3.3%), by design | 0.22 | 0 | 0 |

## Matches against Crab
TWL98, double challenge, forfeits on, as released, same seed for all; +- is one standard error. The last two players had one thread and 2 seconds a turn. Points are from pairs without a forfeit; the won column counts a forfeit as lost.

| version | static, 1,000 games | | endgame, 100 games | | simulating, 10 games | |
|---|---|---|---|---|---|---|
| | won | points a game | won | points a game | won | points a game |
| 0.2.10 | 666 | +40.2 +- 2.3 | | | | |
| 0.2.11 | 669 | +37.8 +- 2.3 | 65.5 | +37.2 +- 7.9 | | |
| 0.4.4 | 678.5 | +40.3 +- 2.3 | 65.5 | +37.4 +- 7.3 | 9 | +78.0 +- 13.3 |
| 0.4.8 | 659.5 | +40.7 +- 2.3 | 61 | +43.1 +- 7.4 | 8 | +84.9 +- 35.5 |
| 0.4.13 | 657.5 | +40.8 +- 2.3 | 63 | +40.7 +- 6.0 | 7 | +33.4 +- 29.6 |
| 0.5.0 | 657.5 | +40.8 +- 2.3 | 63 | +41.8 +- 6.1 | 8 | +45.9 +- 29.7 |
| 0.6.1 | 650 | +38.5 +- 2.4 | | | | |
| 0.6.4 | 663.5 | +40.7 +- 2.3 | | | | |
| 0.6.8 | 663.5 | +40.7 +- 2.3 | 64 | +40.5 +- 5.9 | 8 | +62.1 +- 33.6 |
| 0.8.5 | 663.5 | +40.7 +- 2.3 | 62 | +40.3 +- 6.3 (**3 forfeits**) | 7 | +25.6 +- 27.3 |
| 0.8.10 | 645.5 | +37.6 +- 2.3 | 64 | +40.7 +- 6.3 (**2 forfeits**) | 6 | +41.9 +- 10.4 |
| 0.10.1 | 662 | +40.5 +- 2.3 | 66 | +44.9 +- 6.6 (**2 forfeits**) | 7 | +67.1 +- 22.7 |
| 0.11.5 | 654.5 | +38.3 +- 2.4 | 68 | +39.0 +- 8.0 | 8 | +62.9 +- 27.6 |
| 0.12.3 | 654.5 | +38.3 +- 2.4 | 68 | +38.7 +- 8.0 | 7 | +44.7 +- 17.2 |
| 0.13.1 | 654.5 | +38.3 +- 2.4 | 67 | +43.4 +- 6.8 | 8 | +67.0 +- 15.9 |
| 0.14.0 | 654.5 | +38.3 +- 2.4 | 68 | +44.7 +- 6.9 | 7 | +63.0 +- 17.8 |
| 1.1.0 | 653 | +39.1 +- 2.3 | 69 | +44.6 +- 6.4 | 8 | +53.6 +- 14.2 |

The 7 forfeits are the crashes MC3 (0.8.5) and MC27 (0.8.10, 0.10.1). No play was refused as illegal. Ten games show only that the simulating players finish, not how strong they are. During the static matches other tests ran on the machine; static play does not depend on time.

## Not checked
- MC6-MC9, MC11-MC14 and MC28: whether they ever change a play. MC6, MC7 and MC11 need several threads; every match here used one.
- The win figures of the simulations against an exact calculation. Only checked: they answer, without a crash, on 120 positions (0.5.0, 0.8.5, 0.10.1) or 9 and fewer (the others), and that the play with the best figure is the one taken.
- The plays of the pre-endgame solver against exact search: only compared between versions on 36 positions.
- MC4 from ordinary play; MC12 (no version of ours has it).
- Inference, because it is not entered; other languages, boards and lists; the shell, web and window programs: read about in the commits only.
- 1.1.0 against its own game, and the time all players would need on slower machines.
- Commits were chosen by their titles and by reading neighbouring changes; a fault mended without saying so can have been missed.
