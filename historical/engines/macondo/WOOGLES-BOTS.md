# How the Woogles bots work, and how they changed

Read on 2026-12-25 from the git history of `domino14/macondo` (M) and `woogles-io/liwords` (L). Nothing was run: all of this is from reading code, except where a match result or a web page is named. A place is written `commit file:line`. "HEAD" is M 0233f982 and L 3ce16f18, both 2026-12-25. Clones: `work/woogles/` (1.3 GB, not in git).

**Changed in Macondo** is a fact from git. **Seen deployed** needs other proof, and there is little: section 6.

## 1. Short table

| Bot | Macondo's name (number) | What it does | Weakened by |
|---|---|---|---|
| BestBot | SIMMING_BOT (11) | 5-ply simulation; with 1 tile in the bag the pre-endgame solver; bag empty the endgame solver | nothing; at most 3 minutes a turn |
| HastyBot | HASTY_BOT (0) | the play of highest static value, always | no look-ahead at all |
| STEEBot | LEVEL4_PROBABILISTIC (8) | HastyBot that misses some plays | chance; all words known |
| BetterBot | LEVEL4_COMMON_WORD (4); other languages LEVEL3_PROBABILISTIC (7) | the best play made only of common words | word list; other languages: chance |
| BasicBot | LEVEL2_COMMON_WORD (2); others LEVEL2_PROBABILISTIC (6) | misses plays | word list and chance; others: chance |
| BeginnerBot | LEVEL1_COMMON_WORD (1); others LEVEL1_PROBABILISTIC (5) | misses most plays | word list and chance; others: chance |

- "Common word" is used for English (NWL, CSW) and German (RD) games. All other lexicons get the chance bots. STEEBot is a chance bot everywhere.
- Woogles' own average scores: 470, 460, 410, 370, 330, 240 from top to bottom. Fixed ratings since November 2026: 2200, 2050, 1800, 1400, 1000, 600.
- Names to numbers: L HEAD `pkg/stores/user/db.go:34-47`; averages: L HEAD `liwords-ui/src/lobby/bots.ts`; ratings: L `docs/ratings_plan.md` and the Woogles blog of 2026-11-30.
- Macondo also has levels 3 (common word), 5 (chance), and 0 of both kinds (f0dcf42a, 2026-11-29). I found no Woogles account for them. An easier "BumbleBot" is only proposed (L issue 2402, open).
- Bot names of 2020-2021: MacondoBot1 to 5 were HastyBot (L 7d342a06f). For some days in August-September 2021 the new bots had other names (L 8a6061f26, f3c9933c0); the present names are from bf46989ac, 2021-09-02.

## 2. HastyBot

1. Make every legal play with the game's full word list, and every exchange (at least 7 tiles in the bag).
2. Value = score + value of the tiles kept + small corrections: on an empty board, points off for vowels beside premium squares; with few tiles in the bag, a pre-endgame table; with the bag empty, points for going out or a penalty for tiles left.
3. Play the highest.

It does not simulate, solve endings, or guess the opponent's tiles.

| Date | Changed in Macondo | Commit |
|---|---|---|
| 2020-07-10 | first bot program that answers over the network | 04ce53a7 |
| 2022-08-28 | new CSW21 leave values | 035fec49 |
| 2023-03-18 | new leave file format | febe347f |
| 2024-01-15 | new leave values for NWL, CSW and others | b7650f5a (0.8.10) |
| 2024-11-13 | CSW24 leave values | 433c41c7 (0.9.12) |
| 2025-06-01 | better CSW24 and NWL23 leave values | faffb807 (0.10.9) |
| 2026-07-30 | leave files leave the repository | 354029f1 (0.13.4) |
| 2026-11-29 | the Zig engine picks the play; said to be the same play, or one of equal value | 8ea32411 (0.15.0-rc.1) |
| 2026-12-05 | pre-endgame table filled and on; empty before. 50.81% +-0.08 against no table (PR 605, authors' own match) | 9b464b86, 77f710bf (1.0.0-rc.1) |

So HastyBot of 2020 and of 2026 are the same method with different tables. WordSmog since 2022-08-02 (L 0954bab88), OMGNums since 2026-12-21 (L 51722e44c); no other bot plays these.

## 3. The weakened bots

### 3a. The walk: September 2021 to December 2026

M 30135ceb `ai/runner/filters.go:24-33, 36-137`; later `ai/bot/filters.go` (v0.14.0: `:30-41, 52-170`).

1. Make all plays and exchanges as HastyBot does, best first.
2. Go down the list. For each play throw one random number from 0 to 1.
3. Common-word bots: skip the play if any word it forms is not in the common list (ECWL for English, CGL for German).
4. A tile play is taken if the number is below

   base x parallel^(words formed - 1) x (only if the main word has 7 letters or more: long x ease)

   ease = log10(ways to draw the word from a full bag, up to two blanks) / (letters - 1), at most 1.
5. An exchange is taken if the number is below base.
6. If the whole list fails, the bot **passes**, also when it had plays.

| Bot | base | long | parallel |
|---|---|---|---|
| BeginnerBot, common word (1) | 0.30 | 0.10 | 0.30 |
| BasicBot, common word (2) | 0.70 | 0.40 | 0.50 |
| (common word 3, not used) | 0.80 | 0.50 | 0.75 |
| BetterBot, common word (4) | no chance: best play of common words | | |
| BeginnerBot, other languages (5) | 0.20 | 0.07 | 0.15 |
| BasicBot, other languages (6) | 0.40 | 0.20 | 0.30 |
| BetterBot, other languages (7) | 0.55 | 0.35 | 0.45 |
| STEEBot (8) | 0.85 | 0.45 | 0.85 |
| (chance 5, not used) | 0.90 | 0.80 | 0.85 |

Example: STEEBot sees a one-word play of 5 letters 85 times in 100, a play that forms three words 61 times (0.85 x 0.85 x 0.85), and a bingo at most 38 times.

These numbers did not change from 2021-09-02 to the end of the walk. The chance is thrown per play, not per word: the same word on another square gets a new throw.

### 3b. The softmax: Macondo from 2026-11-29

M 88e517a8, restated in points by f9f67461 (2026-12-03, first in 0.15.0-rc.3). HEAD `ai/bot/filters.go:45-58`; rules in `zigcore/SIU.md:283-300`.

1. Value of a play = static value - word cost x (words formed - 1). For a main word of 7 letters or more, also - long cost - slope x (-ln ease).
2. Common-word bots drop plays with a word off the list. Exchanges cost nothing.
3. One throw a turn: chance of a play is proportional to e^(value / T).
4. The bot passes only if it has no other move.

| Bot | T | word cost | long cost | slope |
|---|---|---|---|---|
| BeginnerBot, common word | 4.2776 | 5.1501 | 39.6562 | 17.2225 |
| BasicBot, common word | 2.8247 | 1.9579 | 23.2867 | 25.4141 |
| BetterBot, common word | none: best play | | | |
| BeginnerBot, other languages | 4.9159 | 9.3261 | 46.1700 | 17.3620 |
| BasicBot, other languages | 3.8444 | 4.6286 | 33.2340 | 20.6494 |
| BetterBot, other languages | 3.3334 | 2.6617 | 27.5468 | 26.2395 |
| STEEBot | 2.2203 | 0.3608 | 22.3451 | 27.9836 |

The authors fitted T and the long cost on NWL23, so that each level wins half its games against its old self and bingos as often. The strength is meant to be the same; the single plays are not. In particular a very bad play is now rare, and passing with plays in hand is gone.

### 3c. The same for all weak bots

- **Phonies:** they never play one: plays come from the game's full word list.
- **Challenges:** the bot program checks the last play against the full list before it looks at the bot's level, and always challenges a phony (M HEAD `bot/bot.go:194-204`; since f2a33039, 2020-08-27). BeginnerBot therefore knows every phony. BeginnerBot is offered only for void games (`bots.ts:114`). BasicBot and BetterBot were too for a time from 2025-01 (L d2f887ef5), not now.
- **Endings:** no search. Static value with the end-of-game correction, then the same weakening.
- **Exchanges:** see step 5 above. BetterBot could not exchange before August 2022 (section 7).

### 3d. Timeline

| Date | Changed in Macondo | Commit |
|---|---|---|
| 2021-08-27 | first levels; the plays were not yet sorted | 90bac1fc |
| 2021-08-28 | sorted | 1118761b |
| 2021-08-31 | common-word level 4; if all fail, play the worst play | 5741e722 |
| 2021-09-02 | long words harder; if all fail, pass; exchanges thrown for; final numbers | 9201071b, 0bf2464e, 30135ceb (first in 0.4.5) |
| 2022-08-07 | BetterBot may exchange | 4beebd6c (0.4.9) |
| 2024-10-09 | "long" now means the game's exchange limit: 1 in Spanish | 4ac92ebe (0.9.9) |
| 2025-04-14 | German common list; German Beginner, Basic and Better change from chance to common word next day (L 5c681bed1) | 9038b4f1 (0.10.5) |
| 2026-07-31 | the common list is fetched if missing | c915c09c (0.13.4) |
| 2026-11-29 | Zig engine, softmax, "long" is 7 again | 8ea32411, 88e517a8, f3a68e4d (0.15.0-rc.1) |

They also got each change of leave values listed under HastyBot. The Woogles blog of 2026-11-30 says the bots play "exactly as they did at launch"; the table shows this is true of the idea and the numbers, not of every play.

### 3e. Strength, by the authors' matches

From M `api/proto/macondo/bot_experiments.md`. Not checked by us.

- NWL23, October 2025: BeginnerBot beats BasicBot 9.4%; BasicBot beats BetterBot 17.3%; BetterBot beats STEEBot 24.7%; STEEBot beats HastyBot 29.2%.
- CSW19, 2021: BeginnerBot won 1 game in 20,000 against HastyBot.
- August 2024: BestBot beats HastyBot 63.4% of 2,126 games.

## 4. BestBot

### 4a. By tiles unseen (bag + opponent's rack)

| Unseen | First version (0b64d50f, 2023-08-23) | Last Go version (0.14.0, November 2026) | Zig engine (HEAD) |
|---|---|---|---|
| 15 or more | sim, best 40 static plays, 5 plies | sim, best 100, 5 plies | same |
| 9 to 14 | sim, best 80, plies = unseen tiles | best 100, plies = unseen tiles | same |
| 8 (1 in bag) | pre-endgame solver, endings 2 plies deep if the score difference is over 60, else 5 | 2, 3, 4 or 5 plies (difference 100, 75, 50, less), each round one deeper | same, `go auto` |
| 7 or fewer | endgame solver, plies = all tiles on both racks | one less | twice the tiles, at most 25 |

First: M 0b64d50f `ai/bot/elite.go:43-69, 138-140, 191-192`. Last Go: v0.14.0 `ai/bot/elite.go:47-66, 91-145, 208-246, 270-351`. Zig: `cmd/lambda/zig.go:69-90`, `zigcore/SIU.md` ("Auto") and `zigcore/src/game/elite.zig`.

**When a simulation stops** (always asks for 99% certainty):

| From | Rule | Limit |
|---|---|---|
| 2023-08-23 | looks once a second; gives up plays whose range is below the leader's | 5,000 rounds (`montecarlo/stopping_condition.go` in 0b64d50f) |
| 2023-08-25, 75eca48b | looks every 128 rounds | 2,000 + 625 x plies: 5,125 at 5 plies |
| 2024-08-12, 6d63440b | a proper test of two means (Welch) | same |
| 2026-03-25, 2f2f63fd | upper and lower bounds in its place | same |
| 2026-11-16/17, 05806201, 35fcc4ee, a830425d | "best arm": most rollouts go to the leader and its nearest rival | 1,000 rollouts x plays; 10,000 for the leader; 120 s |

A round before November 2026 is one rollout of every play still in the race. The best-arm bot won 50.39% +-0.68 against the old rule in 28% less time (comment, v0.14.0 `elite.go:101-105`).

**Threads and time.** It runs as an AWS Lambda function, on all processors it gets: 6,000 MB (about 4 processors), 10,240 MB (6) in the template since b80c32c3, 2026-12-22. Turn time = (clock - 5 s) / turns left, never over 180 s; turns left = (half the bag + own tiles) / 4.25 (0b64d50f `cmd/lambda/main.go:37-63`; now `ai/bot/timebudget.go:18-33`). Woogles refuses games of less than 3 minutes (5 before 2024-12-07, L d4bac5d6d); L HEAD `pkg/bus/meseeks.go:459-465`.

**Opponent's tiles.** It is not shown the rack. It knows tiles seen in a phony that was taken back: until 2026-11-28 only on the next turn, from d20736b6 for longer.

### 4b. Against Macondo's ordinary simulator

Same simulator. The bot fixes what a person in the shell must choose: 5 plies (the shell's default is 2), 100 plays, stop at 99%, a time limit, and the change to the solvers near the end.

**Our own `macondo-*-sim` players are not BestBot.** `line/glue-config-old.go:17` and `glue-config-new.go:14` leave `MinSimPlies` unset, which gives **2 plies** before the late game (0.5.0 to 0.14.0). BestBot uses 5. Our 1.1.0 player uses `go auto`, thus 5 plies, but without `inferbudget 0`: it reads the opponent's play if it is given a last move, and BestBot does not.

### 4c. Has it used...

- **Guessing the opponent's tiles from his play (inference)?** No evidence. Woogles only ever asks for number 11, not 13 (SIMMING_INFER_BOT); the Lambda then says `inferbudget 0` (HEAD `cmd/lambda/zig.go:73-76`). The blog of 2025-05-04 says inference exists in Macondo and shows no measurable gain against BestBot.
- **MAGPIE?** Not as a program. The blog of 2025-05-04 names a change to MAGPIE as a hope. A Macondo with MAGPIE inside (PR 538) was closed unmerged on 2026-12-05. But ideas from MAGPIE are in it: word maps, best-arm stopping, and the design of the Zig engine (README; changelog of 0.14.0).
- **A neural network?** No evidence. Macondo has such bots (14 and 16), but no Woogles account uses them and the Lambda refuses other bot numbers (HEAD `cmd/lambda/main.go:147`).

### 4d. Timeline

| Date | What | Commit |
|---|---|---|
| 2023-02-17 | simulating player in Macondo | fc6862c1, 6d3e6f48 |
| 2023-08-23/24 | Lambda; Woogles can call it, behind a hidden switch | M 0b64d50f, L cc7f0ae16 |
| 2023-08-24 | crash when the endgame ran out of time mended (MC3) | 5fb917d6 (0.8.6) |
| 2023-11-18 | wrong choice between equal plays mended (MC8) | 1d151ae4 (0.8.7) |
| 2024-01-01 | the blog still calls it a bot in testing | web only |
| 2024-08-15 | does not delay a won ending | b8e8c05a (0.9.4) |
| 2024-12 to 2025-02-06 | opened to paying members | L d4bac5d6d, 0d888ffec |
| 2026-04-13 | word maps in simulations: faster | b2f96f70 (0.13.0) |
| 2026-07-29/30 | shallower endings; 100 plays | 3c54b19f, 0bb8ce44 (0.13.3) |
| 2026-11-08 | simulations search the endings they reach, 2 plies, with 2 or fewer in the bag | fc4fea85 (0.14.0) |
| 2026-11-17 | best-arm stopping | 35fcc4ee (0.14.0) |
| 2026-11-29 | the Zig engine plays | 422a29b8 (0.15.0-rc.1) |
| 2026-12-22 | could pass in an ending stopped by the clock: mended; deeper endings; more memory; endings searched from 7 in the bag, not 2 | 3bec8eed, b80c32c3, f9ddf50a (1.0.9) |

## 5. How a move is asked for

Woogles sends the game, the bot number and the clock over a message queue (L `pkg/gameplay/game.go:~862-890`). The bot program answers at once for all bots but BestBot (M `bot/bot.go:181-226`). For BestBot it calls the Lambda, which sends its answer itself. The lexicon chooses the data files; there is one bot program for all lexicons.

## 6. What is known to have been live

| Live date (UTC) | What | Proof | How sure |
|---|---|---|---|
| Aug-Sep 2020 | HastyBot | L 9f9953b93, 924ef60a8; plan document counts its games | good, no exact day |
| about 2021-09-02 | weak bots under their present names | L merges bc5f02250, a35f46fe8 | merge date only |
| from 2023-08-24 | BestBot for testers | L 826f64638; Macondo issues of Oct 2023 quote its logs | good |
| 2023-10 to 2026-11 | which Macondo each bot ran | put up by hand, no record | **cannot be determined** |
| 2026-11-19 14:42, 11-20 15:18 | static bots deployed: still the Go walk | public GitHub Actions runs 1 and 2 of L `deploy-bot.yml` | time sure; build is the newest of that moment (6c12240b, 9fe4fe8c) if no tag was typed in |
| **2026-12-22 01:01** | static bots deployed: Zig engine with softmax | run 3; newest build then was 1efa0524 | time sure; build very likely, same condition |
| by 2026-12-22 | BestBot on the Zig engine | PR 768 speaks of its live endings with `go auto`; issue 565 "upgrade the bot Lambda" closed 2026-12-23 as done | likely; day not known |
| after 2026-12-22 | 10 GB memory, endings from 7 in the bag | only in the template | not known |

Not knowable from outside: which leave files, pre-endgame table and word lists lie on Woogles' disk. PR 605 says the new table must be copied there by hand; I saw no proof that it was. The live HastyBot may thus differ from our 1.1.0 in some plays.

## 7. Faults not in BUGS.md

| No. (proposed) | Versions | Fault | Hits | Proof |
|---|---|---|---|---|
| W1 | 0.9.9-0.14.0 | "Long word" was tested against the exchange limit (`ai/bot/filters.go:132` in 0.14.0). In Spanish that is 1, so every tile play got the long-word cut: chance x 0.45 or less for STEEBot, x 0.35, 0.20 and 0.07 or less for BetterBot, BasicBot and BeginnerBot | chance bots in Spanish (on Woogles from November 2024, L 2f7c64271); **not English** | read; 4ac92ebe, mended f3a68e4d |
| W2 | 0.4.5-0.14.0 | The bot passes when all throws fail, although it has plays (`filters.go:167`). Most likely late, when exchanges are not allowed and plays are few: with 10 one-word plays the first chance level passes 0.8^10 = 11 times in 100 | all walk bots but BetterBot | read; may be meant so; gone with softmax |
| W3 | 0.4.5-0.13.3 | If the common-word file is missing, the first tile play stops the walk and the bot passes, every turn, with only a log line (`filters.go`, "could-not-load-cwl"). From 0.13.4 the file is fetched, but offline the fault stays to 0.14.0 | common-word bots | read; c915c09c |
| W4 | 0.8.6-0.14.0 | Tiles known from a phony taken back were forgotten after one turn | BestBot | read; d20736b6; near MC25 |
| W5 | Zig, before 1.0.9 | `go auto` passed in an ending when the clock stopped its only search | BestBot | 3bec8eed; PR 768 shows it, 26 of 787 live endings had under 20 s |

**MC24 in BUGS.md is worded wrongly.** Level 4 did not refuse every play. Its base chance was missing (0), and base is used at level 4 only for exchanges. So BetterBot never exchanged, and passed when it had no common-word play (0.4.5 to 0.4.8; mended 4beebd6c).

**Already in BUGS.md, and in BestBot's code of the time:** MC3, MC8, MC9, MC27. Which of them players met cannot be said (section 6).

**Looked at and not a fault:** blanks are turned into plain letters before the words are counted, so a blank does not upset the "ease" number.

## 8. Can we play them ourselves?

| Bot | Method and numbers | Data | The same moves as on Woogles? |
|---|---|---|---|
| HastyBot | all public | leave files in git history up to 2026-07-30 | yes, given the same files, apart from ties |
| BetterBot (English) | public | needs ECWL, **not in the repository** | yes, given the same files, apart from ties |
| STEEBot, other chance bots | public | nothing more | the same bot, not the same game: live random numbers are not kept |
| BeginnerBot, BasicBot (English) | public | needs ECWL | as above |
| BestBot | public | nothing more | no: threads, clock and random numbers |

- Walk: the random numbers come from the system without a seed, so a game cannot be repeated. For repeatable tournaments the source must be swapped for a seeded one; that is our change and must be named.
- Softmax: `go gen softmax ... seed N` gives the same move for the same N.
- ECWL and CGL are named in M `cmd/fetch_lexica/lexica.txt` and lie on Woogles' own server, not on GitHub. Not downloaded; terms not looked at. The user must decide.
- The common list belongs with NWL or CSW. In TWL98 games some common words may be newer than TWL98. That is harmless: plays come from TWL98 first.

To add them:

1. `steebot-walk`: engine 0.14.0, bot number 8. In `line/glue-bot.go.in:28` the name "steebot" goes to LEVEL4_PROBABILISTIC. No list needed.
2. `steebot-softmax`: engine 1.1.0, `go gen` with the four STEEBot numbers of 3b and a seed.
3. The numbers 5, 6 and 7 in the same way: a ladder with no word list. On Woogles English players do not meet these three.
4. `bestbot`: number 11 with `MinSimPlies: 5`, 180 s at most, 4 or more threads. For 1.1.0: `go auto inferbudget 0`, and perhaps `leafbag 7`.
5. Beginner, Basic and Better for English only when ECWL is allowed.

**Done, 25 December 2026.** ECWL is the old name of the Common English Lexicon (`dataloaders/strategy.go:28` in 0.14.0 says so). Its author keeps it on GitHub, `Fj00/CEL`, MIT licence; 68,135 words of 2 to 15 letters, last changed 2022-06-16. Woogles' own file is dated 2022-07-31 and was not compared, so a few words may differ. This replaces what is said above about asking first.
In `automation/referee/players.py`: `beginnerbot`, `basicbot`, `betterbot`, `steebot-walk`, all with engine 0.14.0 (`macondo_line-0.14.0 DATA LIST botN`, N from `BotRequest_BotCode`). The random numbers are unseeded, as on Woogles.
80 games each against HastyBot (0.14.0), TWL98, double challenge; points a game with one standard error:

| | won | points | average |
|---|---|---|---|
| BeginnerBot | 0 | -272 +- 9 | 230 |
| BasicBot | 3 | -170 +- 8 | 305 |
| BetterBot | 17 | -92 +- 8 | 355 |
| STEEBot (walk) | 24 | -49 +- 7 | 380 |

0.14.0 also has `COMMON_WORD_PLUS_TWOS_BOT` (21): best play from the common list plus every two-letter word of the game's list. Still to add: softmax STEEBot (1.1.0) and BestBot.

## 9. Web pages used

- Woogles blog, 2025-05-04, "The Mathematics and Algorithms behind BestBot": at least 5 plies; 3 minutes a move; MAGPIE and machine learning as plans. **Only from there:** Mack Meller scored about 40 to 42% against BestBot; about 56 to 57% for BestBot against settings the author takes as equal to Quackle's Championship Player, not a direct match.
- Woogles blog, 2024-01-01, "Are our bots rigged?": BestBot in testing; server put up partly by hand.
- Woogles blog, 2026-11-30, new ratings: the fixed ratings.
- GitHub, Macondo: 538, 565, 605, 768, 769, 773. Liwords: 2402, 2491.
- I found no page that announces the weak bots of 2021 or explains how they work. I read blog pages 1 and 2, not the whole blog.
