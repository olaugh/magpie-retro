// 0.4.4: static play as automatic/game_runner.go; endgame and simulation as the shell's commands (see glue-runner.go.in).
package main

import (
	"context"
	"errors"
	"strings"
	"time"

	"github.com/domino14/macondo/ai/player"
	"github.com/domino14/macondo/alphabet"
	"github.com/domino14/macondo/board"
	"github.com/domino14/macondo/config"
	"github.com/domino14/macondo/endgame/alphabeta"
	"github.com/domino14/macondo/gaddag"
	"github.com/domino14/macondo/game"
	pb "github.com/domino14/macondo/gen/api/proto/macondo"
	"github.com/domino14/macondo/montecarlo"
	"github.com/domino14/macondo/move"
	"github.com/domino14/macondo/movegen"
	"github.com/domino14/macondo/strategy"
)

var (
	who                    string
	threads, seconds, left int
	rules                  game.RuleDefiner
	strat                  *strategy.ExhaustiveLeaveStrategy
	g                      *game.Game
	ai                     player.AIPlayer
	gen                    movegen.MoveGenerator
	dawg                   *gaddag.SimpleDawg
)

func must(err error) {
	if err != nil {
		panic(err)
	}
}

func setup(data, lex, w string, t, s int) {
	who, threads, seconds = w, t, s
	conf := &config.Config{LexiconPath: data + "/lexica", StrategyParamsPath: data + "/strategy", DefaultLexicon: lex, DefaultLetterDistribution: "English"}
	r, err := game.NewGameRules(conf, board.CrosswordGameBoard, lex, "English")
	must(err)
	rules = r
	dawg, err = gaddag.LoadDawg(data + "/lexica/dawg/" + lex + ".dawg")
	must(err)
	strat, err = strategy.NewExhaustiveLeaveStrategy(rules.Gaddag().LexiconName(), rules.Gaddag().GetAlphabet(), conf.StrategyParamsPath, "")
	must(err)
	must(strat.SetPreendgameStrategy(conf.StrategyParamsPath, "", rules.Gaddag().LexiconName()))
}

func load(q position) {
	var err error
	g, err = game.NewGame(rules, []*pb.PlayerInfo{{Nickname: "p1"}, {Nickname: "p2"}})
	must(err)
	g.StartGame()
	a := g.Alphabet()
	g.ThrowRacksIn()
	on := []alphabet.MachineLetter{}
	for i := 0; i < 15; i++ {
		row := strings.ReplaceAll(q.board[15*i:15*i+15], ".", " ")
		g.Board().SetRow(i, row, a)
		for _, x := range strings.ReplaceAll(row, " ", "") {
			l, err := a.Val(x)
			must(err)
			on = append(on, l)
		}
	}
	must(g.Bag().RemoveTiles(on))
	must(g.SetRacksForBoth([]*alphabet.Rack{alphabet.RackFromString(q.rack, a), alphabet.RackFromString(q.opp, a)}))
	g.SetPlayerOnTurn(0)
	g.SetPointsFor(0, q.mine)
	g.SetPointsFor(1, q.theirs)
	g.Board().GenAllCrossSets(rules.Gaddag(), rules.LetterDistribution())
	g.Board().UpdateAllAnchors()
	gen = movegen.NewGordonGenerator(rules.Gaddag(), g.Board(), rules.LetterDistribution())
	ai = player.NewRawEquityPlayer(strat)
	left = q.bag
}

func all() []*move.Move {
	k := g.PlayerOnTurn()
	gen.GenAll(g.RackFor(k), g.Bag().TilesRemaining() >= 7)
	ai.AssignEquity(gen.Plays(), g.Board(), g.Bag(), g.RackFor(1-k))
	return ai.TopPlays(gen.Plays(), 1000000)
}

func best() (*move.Move, float64, error) {
	if who == "endgame" && left == 0 {
		g.SetStateStackLength(4)
		s := new(alphabeta.Solver)
		must(s.Init(gen, g))
		v, seq, err := s.Solve(4)
		if err != nil {
			return nil, 0, err
		}
		if len(seq) == 0 {
			return nil, 0, errors.New("the solver gives no play")
		}
		return seq[0], float64(v), nil
	}
	if who == "sim" {
		s := &montecarlo.Simmer{}
		s.Init(g, ai)
		s.SetThreads(threads)
		plays := append([]*move.Move(nil), all()...)
		if len(plays) > 15 {
			plays = plays[:15]
		}
		s.PrepareSim(2, plays)
		c, stop := context.WithTimeout(context.Background(), time.Duration(seconds)*time.Second)
		defer stop()
		s.Simulate(c)
		return first(s.EquityStats(), plays)
	}
	m := player.GenBestStaticTurn(g, gen, ai, g.PlayerOnTurn())
	return m, m.Equity(), nil
}

func tiles(m *move.Move) string { return m.Tiles().UserVisible(m.Alphabet()) }

func word(w string) bool { return gaddag.FindWord(dawg, w) }

func state() (string, int, int, bool) {
	k := g.PlayerOnTurn()
	return g.RackLettersFor(k), g.PointsFor(k), g.PointsFor(1 - k), !g.Playing()
}

func lay(m *move.Move) error { return g.PlayMove(m, false, true) }
