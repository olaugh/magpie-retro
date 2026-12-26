// quackle_line.cpp -- Quackle one position at a time, with the lines of ../fast/crab_line.c.  One file for 0.91-1.1.0; QV is the version without dots, 91-98, 100-104, 110.
// quackle_line DATADIR STRATEGY GRAPH PLAYER [SEED]     GRAPH: GRAPH.dawg and, if there is one, GRAPH.gaddag; PLAYER: a name of that version, or
//   "Static Player", "Speedy Player" (static, with an endgame search), "Strong Player" (0.91-0.93)
// In: board, rack, my points, his points.  "=" before the board: also equity and win.  "*" before the board: every play of the generator.
// "&": QPLAY="down row col TILES" (a tile on the board as ".") asks Quackle's own word check of a play.
// "$": QSIM="PLIES ITERATIONS PLAYS" simulates the best static plays without any limit of time: play, equity, win, mean spread at the end.
// "!7": a whole game of the player against himself, moved by Quackle's own Game with seed 7: position, tab, move; to test this file against the real thing.
// Quackle's files are compiled as they are; what it prints itself goes to the error output.
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#if QV == 91 || QV >= 102
#include <bitset>
#include <list>
#include <vector>
#include <map>
#include <set>
#include <sstream>
#include <fstream>
#if QV >= 104
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <random>
#include <thread>
#include <unordered_map>
#endif
#define private public                  // 0.91 keeps Generator::allCrosses to itself, 1.0.2 on two counts of tiles in GamePosition
#define protected public
#include "generator.h"
#include "game.h"
#undef private
#undef protected
#endif
#include "alphabetparameters.h"
#include "bag.h"
#include "board.h"
#include "boardparameters.h"
#include "computerplayer.h"
#include "datamanager.h"
#include "endgameplayer.h"
#include "game.h"
#include "gameparameters.h"
#include "generator.h"
#include "lexiconparameters.h"
#include "move.h"
#include "player.h"
#include "sim.h"
#include "strategyparameters.h"
#if QV >= 93
#include "computerplayercollection.h"
#endif
#if QV <= 93
#include "strongplayer.h"
#endif
#include "test/trademarkedboards.h"     // Quackle's EnglishBoard is another game's board of 13 by 17
using namespace std;
using namespace Quackle;
static LetterString enc(const char *s) { return QUACKLE_ALPHABET_PARAMETERS->encode(UVString(s)); }
static Player person(const char *n, int id)
{
#if QV <= 92
	return Player(n, Player::ComputerPlayer, 0, id);
#else
	return Player(n, Player::ComputerPlayerType, id);
#endif
}
static ComputerPlayer *choose(DataManager &dm, const string &n)
{
	if (n == "Static Player") return new StaticPlayer;
	if (n == "Speedy Player") return new EndgamePlayer;
#if QV <= 93
	if (n == "Strong Player") return new StrongPlayer;
#endif
#if QV >= 93
	bool found; ComputerPlayerCollection c = ComputerPlayerCollection::fullCollection(); dm.setComputerPlayers(c);
	const Player &p = dm.computerPlayers().playerForName(n, found); if (found) return p.computerPlayer();
#endif
	return 0;
}
static void show(FILE *out, const Move &m, const char *l, bool more)
{
	if (m.action == Move::Exchange) { UVString t = QUACKLE_ALPHABET_PARAMETERS->userVisible(m.tiles()); fprintf(out, "exchange %s", t.c_str()); }
	else if (m.action != Move::Place) fprintf(out, "pass");
	else {
		UVString t = QUACKLE_ALPHABET_PARAMETERS->userVisible(m.tiles()); int k = m.startrow * 15 + m.startcol;
		for (size_t i = 0; i < t.size(); i++, k += m.horizontal ? 1 : 15) if (k < 225 && l[k] != '.') t[i] = l[k];
		fprintf(out, "%d %d %d %s %d", !m.horizontal, m.startrow + 1, m.startcol + 1, t.c_str(), m.score);
	}
#if QV >= 93
	if (more) fprintf(out, " %.4f %.6f", m.equity, m.win);
#else
	if (more) fprintf(out, " %.4f -1", m.equity);
#endif
}
#if QV <= 92
// 0.91 and 0.92 never renew the crosses of a square that a tile has filled, yet look at them when they judge plays of one tile.  So what they
// play depends on the order of the plays.  Here the board of the last question goes on with the tiles that are new, my answer first.
static Board *gone; static string was(225, '.'); static Move said = Move::createNonmove();
static void lay(Board &b, string &w, const Move &m)
{
	GamePosition p; p.setBoard(b); QUACKLE_GENERATOR->setPosition(p); QUACKLE_GENERATOR->makeMove(m, true); b = QUACKLE_GENERATOR->position().board();
	for (int i = 0; i < 225; i++) { Letter t = b.letter(i / 15, i % 15); w[i] = t == QUACKLE_NULL_MARK ? '.' : QUACKLE_ALPHABET_PARAMETERS->userVisible(t)[0]; }
}
static bool follow(Board &b, string &w, const string &now)              // is it one play from w to now?
{
	int a = -1, z = -1, n = 0; for (int i = 0; i < 225; i++) if (w[i] != now[i]) { if (w[i] != '.') return false; if (a < 0) a = i; z = i; n++; }
	if (!n) return true; if (n > 7 || (a / 15 != z / 15 && a % 15 != z % 15)) return false;
	bool across = a / 15 == z / 15 && (n > 1 || (a % 15 && now[a - 1] != '.') || (a % 15 < 14 && now[a + 1] != '.')); int d = across ? 1 : 15;
	#define ON(i) (across ? (i) % 15 : (i) / 15)
	while (ON(a) && now[a - d] != '.') a -= d; while (ON(z) < 14 && now[z + d] != '.') z += d;
	string t; for (int i = a; i <= z; i += d) { if (now[i] == '.') return false; t += w[i] != '.' ? '.' : now[i]; }
	lay(b, w, Move::createPlaceMove(a / 15, a % 15, across, enc(t.c_str()))); return w == now;
}
static bool history(const string &now)
{
	for (int with = 1; with >= 0; with--) {
		Board b = *gone; string w = was; if (with && said.action != Move::Place) continue; if (with) lay(b, w, said);
		if (follow(b, w, now)) { *gone = b; was = w; return true; }
	}
	return false;
}
#endif
int main(int argc, char **v)
{
	if (argc < 5) return 1;
	FILE *out = fdopen(dup(1), "w"); dup2(2, 1);
	DataManager dm;
#if QV <= 98
	dm.setDataDirectory(v[1]);
#else
	dm.setAppDataDirectory(v[1]); dm.setUserDataDirectory(v[1]);
#endif
	 dm.setBoardParameters(new ScrabbleBoard);
	dm.lexiconParameters()->loadDawg(string(v[3]) + ".dawg"); if (!access((string(v[3]) + ".gaddag").c_str(), R_OK)) dm.lexiconParameters()->loadGaddag(string(v[3]) + ".gaddag");
#if QV <= 93
	dm.strategyParameters()->initialize(string("strategy/") + v[2]);
#else
	dm.setBackupLexicon(QV <= 98 ? "twl06" : "default_english"); dm.strategyParameters()->initialize(v[2]);
#endif
	dm.seedRandomNumbers(argc > 5 ? atoi(v[5]) : 1);
	ComputerPlayer *c = choose(dm, v[4]);
#if QV < 100                            // 1.0 lacks a file for TWL98 and then plays without any leave values: its own fault, left as it is
	if (!dm.strategyParameters()->isInitialized()) { fprintf(out, "error: no strategy files\n"); return 1; }
#endif
	if (!c || !dm.lexiconParameters()->hasSomething()) { fprintf(out, "error: no such player or word graph\n"); return 1; }
#if QV <= 92                            // the endgame player writes a file of this name where it stands
	string d = string(getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp") + "/quackle_line"; mkdir(d.c_str(), 0700); if (!chdir(d.c_str())) symlink("/dev/null", "endgametest.xml");
#endif
#if QV >= 110                           // it takes most of the machine's cores; QTHREADS sets another number
	if (getenv("QTHREADS")) c->setThreadCount(atoi(getenv("QTHREADS")), ThreadQoS::Balanced);
#endif
	char line[600];
	while (fgets(line, sizeof line, stdin)) {
		line[strcspn(line, "\r\n")] = 0; const char *l = line; char mode = 0; if (*l == '=' || *l == '*' || *l == '$' || *l == '&') mode = *l++;
		Game g; PlayerList pl; pl.push_back(person("a", 0)); pl.push_back(person("b", 1)); g.setPlayers(pl); g.addPosition(); GamePosition &p = g.currentPosition();
		if (*l == '!') {
			dm.seedRandomNumbers(atoi(l + 1)); Game s; s.setPlayers(pl); s.addPosition();
			for (int n = 0; n < 60 && !s.currentPosition().gameOver(); n++) {
				GamePosition &q = s.currentPosition(); string at;
				for (int i = 0; i < 225; i++) { Letter t = q.board().letter(i / 15, i % 15); at += t == QUACKLE_NULL_MARK ? "." : QUACKLE_ALPHABET_PARAMETERS->userVisible(t).c_str(); }
				int my = q.currentPlayer().id(), sc[2]; for (PlayerList::const_iterator i = q.players().begin(); i != q.players().end(); ++i) sc[i->id()] = i->score();
				fprintf(out, "%s %s %d %d\t", at.c_str(), q.currentPlayer().rack().toString().c_str(), sc[my], sc[1 - my]);
				c->setPosition(q); Move m = c->move(); show(out, m, at.c_str(), true); fputc('\n', out); s.commitMove(m);
			}
			fputs("end\n", out); fflush(out); continue;
		}
		if (*l == '?') { fprintf(out, "%d\n", strlen(l) > 2 && p.isAcceptableWord(enc(l + 1)) ? 1 : 0); fflush(out); continue; }
		char rack[16] = ""; int mine = 0, his = 0; if (strlen(l) < 227 || sscanf(l + 226, "%15s %d %d", rack, &mine, &his) < 1) { fprintf(out, "error\n"); fflush(out); continue; }
		std::sort(rack, rack + strlen(rack));                                          // Quackle keeps racks in order, the blank first, and its evaluation counts on it
		Board b; b.prepareEmptyBoard(); Bag bag; bag.prepareFullBag();                 // tile by tile
		for (int i = 0; i < 225; i++) if (l[i] != '.') {
			char s[2] = {l[i], 0}; LetterString t = enc(s); Move m = Move::createPlaceMove(i / 15, i % 15, true, t); b.makeMove(m); bag.removeLetters(m.usedTiles());
		}
		Rack r(enc(rack)), o; bag.removeLetters(r.tiles());
		bag.refill(o);                                                                 // his tiles: any unseen ones; the simulation shuffles them, and with an empty bag they are the right ones
		int me = p.currentPlayer().id(); p.setPlayerRack(me, r, false); p.setPlayerRack(1 - me, o, false); p.setBag(bag); p.setBoard(b);
#if QV <= 93                            // what prepares the board there leaves the result in the generator
		QUACKLE_GENERATOR->setPosition(p); QUACKLE_GENERATOR->allCrosses(); Board k = QUACKLE_GENERATOR->position().board();
#if QV <= 92
		string now(l, 225); if (now.find_first_not_of('.') == string::npos || was == string(225, '.')) { if (!gone) gone = new Board; gone->prepareEmptyBoard(); was = string(225, '.'); said = Move::createNonmove(); }
		if (!history(now)) { for (int i = 0; i < 225; i++) if (l[i] != '.') k.setHCross(i / 15, i % 15, Utility::Max); *gone = k; was = now; }    // a new game, or a position out of the blue
		k = *gone; said = Move::createNonmove();
#endif
		p.setBoard(k);
#else
		p.ensureBoardIsPreparedForAnalysis();
#endif
		for (PlayerList::const_iterator i = p.players().begin(); i != p.players().end(); ++i) const_cast<Player &>(*i).setScore(i->id() == me ? mine : his);
#if QV >= 102                           // as they stand after a game from the start: tiles in the bag, tiles of the one who moved last, and not the first turn
		p.m_tilesInBag = bag.size(); p.m_tilesOnRack = o.tiles().length(); if (!b.isEmpty()) p.m_turnNumber = 9;
#endif
		if (mode == '*') {
			p.kibitz(1000000); const MoveList &m = p.moves();
			for (MoveList::const_iterator i = m.begin(); i != m.end(); ++i) { show(out, *i, l, true); fputc(';', out); }
		} else if (mode == '&') {
			int d, a, b; char w[20]; sscanf(getenv("QPLAY"), "%d %d %d %19s", &d, &a, &b, w);
			fputs(p.formsAcceptableWords(Move::createPlaceMove(a - 1, b - 1, !d, QUACKLE_ALPHABET_PARAMETERS->encode(w))) ? "acceptable" : "phony", out);
		} else if (mode == '$') {
			int plies = 2, n = 300, k = 20; if (getenv("QSIM")) sscanf(getenv("QSIM"), "%d %d %d", &plies, &n, &k);
			p.kibitz(k); Simulator sim; sim.setPosition(p); sim.setIncludedMoves(p.moves()); sim.setIgnoreOppos(false); sim.simulate(plies, n); MoveList m = sim.moves(true);
			for (MoveList::const_iterator i = m.begin(); i != m.end(); ++i) { show(out, *i, l, true); fprintf(out, " %.4f;", sim.simmedMoveForMove(*i).gameSpread.averagedValue()); }
		} else {
			c->setPosition(p); Move m = c->move(); show(out, m, l, mode == '=');
#if QV <= 92
			said = m;
#endif

		}
		fputc('\n', out); fflush(out);
	}
}
