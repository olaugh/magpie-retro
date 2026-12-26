# Faults of Quackle by version
Rules: nothing is mended silently. Each fault has a number, the versions it is in, how it is known (**seen** in a run, **read** in the source, **mended in** the first release that changes it), what it does to play, and whether it can crash. Matches use the programs as released; a crash or an illegal play loses the game. Nothing in the core files was changed; `quackle_line.cpp` holds everything that differs for a version.

Versions: 0.91-0.98, 1.0, 1.0.1-1.0.4, 1.1.0; "git" is the last state of the history. Line numbers are those of the first version named, in `work/quackle-VERSION/`. "N of 4,791" are positions of 200 games between static players; "of 895" are positions of real games with the bag empty.

## Faults that change play
| # | versions | fault | known | effect | crash |
|---|---|---|---|---|---|
| Q9 | 1.0 | With TWL98 (and any English list without its own complete strategy) the program takes `default_english`, which was sent out without `superleaves`; `isInitialized()` is then false and every leave is worth 0 (`evaluator.cpp:75`, `strategyparameters.h:64`). The engine code of 1.0 and 1.0.1 is the same; the file was added | seen; mended in 1.0.1 (150e9f7) | another static play in 2,143 of 4,791 positions (45%); 40 points a game against Crab | no |
| Q10 | 1.0.2 | Counting of tiles (added in e1592df). A computer's rack is judged from a count that is wrong when the history is cut short, and the loop `while (... && tilesToMove > 0)` never lowers `tilesToMove` (`game.cpp:783-801`), so the opponent's whole rack goes to the player who should have gone out. Exchanges also lower the count of the bag | seen, also in games moved by Quackle's own `Game`; mended in 1.0.3 (b0d66b0, d8e8ccf) | in 60 of 300 of its own games a rack loses or gains tiles; endgame play not the best in 67% (5% in its neighbours), 12.6 points lost each, result changed in 43 of 804 | no |
| Q1 | 0.91 | No endgame solver: one simulated game of up to 40 plies after each of 500 plays (`endgameplayer.cpp:63-67`) | seen; replaced in 0.92 | not the best in 35%, 2.9 points each: no better than the static player. A limit rather than a fault | no |
| Q11 | 0.91, 0.92 | One-tile plays are found once, but the vertical one is thrown away by `onetilevert && hcross != Max` (`generator.cpp:1026, 1088, 1179`) even where the horizontal one was never made; the crosses of filled squares are left as they were, so what is lost also depends on the order in which the board was filled | seen; mended in 0.93 | 993 plays missing in 257 of 700 positions; the best static play itself in 1 of 4,791 (ELL for ELK, 1 point) | no |
| Q12 | 0.94-1.0.4 | `filterOutDuplicatePlays` (`generator.cpp:80-97`) knows a one-tile play by square and tile, so all letters of a blank on one square count as the same play and one is kept | seen; mended in 1.1.0 (4eabf74) | 12,361 plays missing in 102 of 700 positions, all those with a blank and a board not empty. The best static play is never the one lost (0 of 4,791); only lists for simulation and endgame are | no |
| Q13 | 0.94-0.96 | Simulation: the bonus for going out is added to the score of the play that ends the game (`sim.cpp:318`) and again with the play | seen (0.96 against 0.97, same random numbers and leaves); mended in 0.97 (`sim.cpp:370`) | near the end the mean final spread of a play is wrong by 5.6 points and its win figure by 0.035 on average (40 positions, 1 or 2 tiles in the bag) | no |
| Q14 | 1.0.4 | `Board::allWordsFormedBy`: for a vertical play the row is not advanced on a tile already on the board (`board.cpp`, bab91d0 of 2019), so crosswords below it are looked up on the wrong row | seen (A.E down through the C of CAT, making EQ, is "acceptable"); 1.0.3 and all before say "phony"; mended in 1.1.0 (c68ac87) | word checking of plays entered by hand or read; not the computer's own plays. Our front end asks for single words and is not affected | no |
| Q15 | 0.92-1.1.0, git | Endgame: after a game ended by scoreless turns, `adjustScoresToFinishGame()` is called although the game has already done it (`endgame.cpp:231, 304`; 0.97 `250, 343, 451`) | seen: the claimed value is too high by the opponent's tiles (JOHN claims 36, is worth 18); a separate trial build with a guard agrees with exact search | value or play differs in 8 of 895, play in 2; 8 points lost in the one that could be solved | no |
| Q16 | 0.94 | An opening rack with a blank: `isVowel` of a blank reads past the end of the letter table (`catchall.cpp:50`, `alphabetparameters.h:212`) | seen (checked build: container-overflow, `?AEFRTU` on an empty board); mended in 0.95 | the placing value is undefined: another play than 0.95 in 6 of 222 openings | possible, not seen |
| Q17 | 0.91 | The TWL98 graph sent out is not TWL98: 29 words are missing (ANTEFIXAE, EAVESDROPPING ...) and 134 strings of 10 to 12 letters are extra (ANTIBOYCOTTS, KAFKAESQUE ...), exactly the 134 false words of the Windows Maven `maventwl.exe` | seen by listing the graph; 0.92 on hold the right 167,964 words | could cost a challenge; not once in 1,200 games | no |
| Q6 | 0.94-1.1.0 | With TWL98 the leaves are those of TWL06: to 0.98 only the letter values are TWL98's and the table overrules them; from 1.0 there is no TWL98 strategy | read | unmeasured. A limit | no |

## Faults that can crash or upset a run
| # | versions | fault | known | effect | crash |
|---|---|---|---|---|---|
| Q18 | 0.91, 0.92 | `GamePosition` has no assignment of its own, so `m_currentPlayer` keeps pointing into the object it was copied from (`game.cpp:887`/`919`, through `Simulator::setPosition`, `sim.cpp:57`) | seen (heap-use-after-free on the second move of every game with "Speedy Player"); mended in 0.93 (`game.cpp:205`) | none seen in about 7,000 positions | possible, not seen in the plain build |
| Q19 | 1.1.0 | Data race: `StrategyParameters::superleave` uses `map[]`, which inserts a missing leave, from several simulating threads (`strategyparameters.h:149`) | seen with a thread-checked build, on a made-up position where nobody can play; mended after 1.1.0 (eacbb8d), clean there. 1.0.4 has the same line and two threads, but gave no report | needs a pass during simulation: none in 18 ordinary positions | possible; 0 of 40 runs of the plain build |
| Q20 | 0.97 | the option `inferring` is not set in `ComputerPlayer`, so the simulating player reads an undefined bool (`bogowinplayer.cpp:115`) | seen (checked build); mended in 0.98 (`computerplayer.cpp:28`) | only prints more | no |
| Q21 | to 0.97 | the count of scoreless turns is not set in one constructor | read; mended in 0.98 | none seen | no |
| Q22 | 0.93-1.0.4 | an assertion in `wordPosComparator` that two plays compared are not the same (`move.cpp:421`); taken out in 1.1.0 because it fired (9b6ecc8) | read; mended in 1.1.0 | our builds have assertions on; it never fired | only with assertions on |
| Q23 | 1.0.4 and before | "ex 4" entered twice crashes the window program (da2f207); 1.1.0 and before: strings longer than 40 letters, more than six players, damaged graph files (38dc3d7, e415c1b, ecb440c, 75e306c, b0695a7, after 1.1.0) | read, from the commits | not reached from a 15 by 15 game of two. "ex 4": mended in 1.0.2 | in the window program |

## Small ones
| # | versions | fault | known | effect |
|---|---|---|---|---|
| Q2 | 0.94 | "Five Minute Player" is given 60 * 50 seconds (`resolvent.cpp:97`); 60 * 5 in 0.95 | read; mended in 0.95 | only that player's time |
| Q4 | to 0.95 | the equity given with an endgame play is the static one, not the solver's value; 0.96 plays the game out and gives the change of the spread | seen; mended in 0.96 | only the number: same choice in 894 of 895 |
| Q7 | 0.94-git | a leave worth exactly 0 in the table is taken for "not in the table" and valued by the old formula (`evaluator.cpp:74`) | read | small |
| Q8 | all | `EnglishBoard` is not the Scrabble board but one of 13 by 17 named "A Random Board I Dislike"; the right one is in the test directory from 0.94 | seen | our front end uses the right one |
| Q24 | 0.91, 0.92 | "Strong Player": the second simulation keeps the residuals of the first (`SimmedMove::clear` empties only the levels, `sim.cpp:477`; whole in 1.1.0, 590a812) | read | equity slightly wrong; unmeasured |
| Q25 | 0.91, 0.92 | the endgame player writes `endgametest.xml` into the current directory (`endgameplayer.cpp:59`/`53`) | seen | our front end sends it to `/dev/null` |
| Q26 | 0.91-0.94 | a pass has equity -50, so it could beat a legal play worth less; -999 from 0.95 (`move.cpp:341`) | read | 0 of 4,791 and 0 of 275 racks made as heavy as possible |
| Q27 | 0.91-1.0.3 | the leave formula looks for doubled letters without sorting first; sorted in 1.0.4 (e23f1b7) | read | no difference in about 7,000 positions: racks arrive sorted |
| Q28 | 0.94-git | no limit of time in the endgame; the preendgame gets six times the player's seconds and looks at the clock only between racks (`preendgame.cpp:57`) | read; seen: "Twenty Second" used 17 s in the plain build and 75 s in the checked one | a slow machine can overrun |
| Q29 | 0.93, 0.94 | the table of win chances is not cleared before loading | read; mended in 0.95 | none seen |

## Rows corrected
- Q3 (0.94, table of letter pairs cleared only in part): the loading functions clear all of it (`strategyparameters.cpp:55`). No fault.
- Q5 (to 0.95, bag not made consistent): `ensureProperBag` changes nothing, it only prints when the tiles do not add up, and it was already called in 0.91. Its warning never appeared in 0.91/0.92 (the versions built with it on), and no rack lost or gained a tile in 300 games of each version except 1.0.2. No fault.
- "Regression in the simulator" (b50b907, player numbers from 1): brought in by 0c54466 of 2015 on the later line and mended before 1.0.4 was tagged. **No release has it.** Reproduced on b50b907's parent: 2-ply simulation of `ACINPU?` puts UP and CUP (mean spread 54) above every bingo; b50b907 and all releases tried put the bingos first (75). The "Twenty Second" player of the same commit still chose the bingo.

## Checked and found right
- Moves: against an independent generator, 700 positions and 708,771 legal plays, no version makes an illegal play or a wrong score, with word graph or gaddag; plays are missed only as in Q11, Q12.
- Graph with gaddag against without: same static play in all 4,791 for 0.96, 0.97, 0.98, 1.0.1, 1.0.4, 1.1.0 (TWL98) and 0.93, 0.95 (TWL06); 0.94 differs once (Q16).
- Static play: 0.96 = 0.97 = 0.98 = 1.0.1 = 1.0.2 = 1.0.3 = 1.0.4 = 1.1.0 in all 4,791; 0.91 = 0.92. 0.92 to 0.93 differs in 414: 413 are ties taken in another order. 0.93 to 0.94 (871) and 0.95 to 0.96 (501) are new leave tables; 0.94 to 0.95 differs in 7 (Q16 and one rounding).
- Our front end against Quackle's own game: 0 differences for the static player of every version (0.94: 1, Q16), and for "Speedy Player" of 0.92, 0.97, 1.0.1, 1.0.3, 1.1.0; for 1.0.2 32 of 633, because Q10 depends on the history, which a single position does not hold.
- Address and undefined-behaviour builds: "Speedy Player" 4 to 6 games each, and the simulating player on 9 positions from the opening to 1 tile in the bag. Only Q16, Q18, Q20.
- Graph files: 4 bytes a node to 0.95, 7 from 0.96, a header from 1.0, unchanged to 1.1.0, which still reads the older ones. The gaddag changed between 0.95 and 0.96: `work/lists/twl98.gaddag` is wrong for 0.93-0.95 (the matches use none).

## Endgames against exact search
804 of the 895 positions could be searched to the end. "Speedy Player", bag empty, no more than 11 tiles on the two racks together.

| version | not the best play | points lost a position | result changed |
|---|---|---|---|
| 0.91 | 34.7% | 2.90 | 5 |
| 0.92, 0.93 | 5.3% | 0.23 | 1 |
| 0.94, 0.95 | 5.1% | 0.21 | 1 |
| 0.96-1.0.1, 1.0.3-1.1.0 | 5.0% | 0.20 | 1 |
| 1.0.2 | 67.2% | 12.56 | 43 |
| any static player | 29.2% | 2.89 | 13 |

From 0.96 the claimed value is wrong in 19 of 804.

## Matches against Crab
TWL98, double challenge, forfeits on, as released, each version with its own word graph and no gaddag (1.1.0 came without TWL98 and gets the graph of 1.0.4). Same seed for all; +- is one standard error.

| version | static, 1,000 games | | speedy, 200 games | | simulating, 10 games | |
|---|---|---|---|---|---|---|
| | won | points a game | won | points a game | won | points a game |
| 0.91 | 650.5 | +38.2 +- 2.3 | 130 | +40.8 +- 5.2 | 6 | +10.0 +- 14.4 |
| 0.92 | 650.5 | +38.2 +- 2.3 | 129 | +41.8 +- 5.2 | 6 | +10.0 +- 14.4 |
| 0.93 | 661 | +40.2 +- 2.3 | 137 | +46.5 +- 4.9 | 8 | +46.5 +- 26.1 |
| 0.94 | 647 | +38.3 +- 2.4 | 138.5 | +46.8 +- 5.0 | 8 | +62.5 +- 31.5 |
| 0.95 | 645 | +38.3 +- 2.4 | 139.5 | +47.4 +- 5.1 | 7 | +67.6 +- 31.3 |
| 0.96 | 669 | +40.0 +- 2.4 | 140 | +45.0 +- 5.0 | 7 | +95.3 +- 27.5 |
| 0.97 | 669 | +40.0 +- 2.4 | 140 | +45.0 +- 5.0 | 7 | +68.0 +- 20.4 |
| 0.98 | 669 | +40.0 +- 2.4 | 140 | +45.0 +- 5.0 | 7 | +68.0 +- 20.4 |
| 1.0 | 484 | -1.0 +- 2.2 | 110 | +5.8 +- 4.7 | 6.5 | +43.7 +- 24.9 |
| 1.0.1 | 669 | +40.0 +- 2.4 | 140 | +45.0 +- 5.0 | 7 | +68.0 +- 20.4 |
| 1.0.2 | 669 | +40.0 +- 2.4 | 127.5 | +33.2 +- 5.0 | 5 | +17.6 +- 10.3 |
| 1.0.3 | 669 | +40.0 +- 2.4 | 140 | +45.0 +- 5.0 | 8 | +59.5 +- 25.8 |
| 1.0.4 | 669 | +40.0 +- 2.4 | 140 | +45.0 +- 5.0 | 8.5 | +54.6 +- 22.6 |
| 1.1.0 | 669 | +40.0 +- 2.4 | 140 | +45.0 +- 5.0 | 7 | +33.4 +- 21.3 |

Forfeits: 0 in all these matches. Versions that play the same positions the same way have the same line. The simulating players are "Strong Player" (0.91, 0.92), "Bogowin" (0.93), "Twenty Second Player" (0.94) and "Twenty Second Championship Player"; ten games show only that they finish, not how strong they are.
In these matches each position is asked by itself, which hides part of Q10: in Quackle's own games 1.0.2 answers differently (32 of 633 positions).

## Not checked
- How strong the simulating and preendgame players are, and whether their win figures are right: only that they answer, in time, without a report, on 15 positions a version or fewer. Q24 and Q28 are not measured.
- Graphical program, reading and writing of games, other languages and lists, games of more than two players, boards of other sizes: only read about in the commits.
- Player "Championship" (66 s) and "Five Minute" of any version: not run.
- Q21, Q22, Q23, Q26, Q27, Q29 are from reading only. Sanitizer reports may depend on today's compiler; the faults behind Q16, Q18, Q19 and Q20 are in Quackle's own source.
