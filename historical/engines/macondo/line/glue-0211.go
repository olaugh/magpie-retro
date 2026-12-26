// 0.2.11: static play as automatic/game_runner.go; endgame as the shell's command, 4 plies.  The leaves are found by the name of the word list
// and exist for NWL18 only; with another list the released program stops with a nil pointer, so NWL18's are asked for by name.
package main

import (
	"strings"

	"github.com/domino14/macondo/alphabet"
	"github.com/domino14/macondo/endgame/alphabeta"
	"github.com/domino14/macondo/gaddag"
	"github.com/domino14/macondo/mechanics"
	"github.com/domino14/macondo/move"
	"github.com/domino14/macondo/movegen"
	"github.com/domino14/macondo/strategy"
)

var (
	who   string
	gd    *gaddag.SimpleGaddag
	dawg  *gaddag.SimpleDawg
	strat *strategy.ExhaustiveLeaveStrategy
	g     *mechanics.XWordGame
	gen   *movegen.GordonGenerator
	left  int
)

func must(err error) {
	if err != nil {
		panic(err)
	}
}

func setup(data, lex, w string, t, s int) {
	who = w
	var err error
	gd, err = gaddag.LoadGaddag(data + "/lexica/gaddag/" + lex + ".gaddag")
	must(err)
	dawg, err = gaddag.LoadDawg(data + "/lexica/dawg/" + lex + ".dawg")
	must(err)
	strategy.DataDir = data
	g = &mechanics.XWordGame{}
	g.Init(gd, alphabet.EnglishLetterDistribution())
	strat = strategy.NewExhaustiveLeaveStrategy(g.Bag(), "NWL18", gd.GetAlphabet(), "leave_values_112719.idx.gz")
}

func load(q position) {
	g.Board().Clear()
	g.Bag().Refill()
	a := g.Alphabet()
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
	g.Bag().RemoveTiles(on)
	for k, r := range []string{q.rack, q.opp} {
		x := alphabet.RackFromString(r, a)
		g.Bag().RemoveTiles(x.TilesOn())
		g.SetRackFor(k, x)
	}
	g.SetPointsFor(0, q.mine)
	g.SetPointsFor(1, q.theirs)
	g.SetPlayerOnTurn(0)
	g.SetPlaying(true)
	g.Board().GenAllCrossSets(gd, g.Bag())
	g.Board().UpdateAllAnchors()
	if strat == nil {
		gen = movegen.NewGordonGenerator(g, (*strategy.ExhaustiveLeaveStrategy)(nil))
	} else {
		gen = movegen.NewGordonGenerator(g, strat)
	}
	left = q.bag
}

func all() []*move.Move {
	gen.SetOppRack(g.RackFor(1 - g.PlayerOnTurn()))
	gen.GenAll(g.RackFor(g.PlayerOnTurn()))
	return gen.Plays()
}

func best() (*move.Move, float64, error) {
	if who == "endgame" && left == 0 {
		g.SetStateStackLength(4)
		s := new(alphabeta.Solver)
		s.Init(movegen.NewGordonGenerator(g, &strategy.NoLeaveStrategy{}), g)
		v, m := s.Solve(4)
		return m, float64(v), nil
	}
	m := all()[0]
	return m, m.Equity(), nil
}

func tiles(m *move.Move) string { return m.Tiles().UserVisible(m.Alphabet()) }

func word(w string) bool { return gaddag.FindWord(dawg, w) }

func state() (string, int, int, bool) {
	k := g.PlayerOnTurn()
	return g.RackLettersFor(k), g.PointsFor(k), g.PointsFor(1 - k), !g.Playing()
}

func lay(m *move.Move) error { g.PlayMove(m, false); return nil }
