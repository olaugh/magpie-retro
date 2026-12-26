// 0.2.10: static play as xwordgame/game.go (PlayBestStaticTurn).  Leaves: see glue-0211.go.
package main

import (
	"strings"

	"github.com/domino14/macondo/alphabet"
	"github.com/domino14/macondo/board"
	"github.com/domino14/macondo/gaddag"
	"github.com/domino14/macondo/move"
	"github.com/domino14/macondo/movegen"
	"github.com/domino14/macondo/strategy"
)

var (
	gd        *gaddag.SimpleGaddag
	dawg      *gaddag.SimpleDawg
	bag       *alphabet.Bag
	bd        *board.GameBoard
	rack, opp *alphabet.Rack
	gen       *movegen.GordonGenerator
	pts       [2]int
	zero      int
	over      bool
)

func must(err error) {
	if err != nil {
		panic(err)
	}
}

func setup(data, lex, w string, t, s int) {
	var err error
	gd, err = gaddag.LoadGaddag(data + "/lexica/gaddag/" + lex + ".gaddag")
	must(err)
	dawg, err = gaddag.LoadDawg(data + "/lexica/dawg/" + lex + ".dawg")
	must(err)
	strategy.DataDir = data
	bag = alphabet.EnglishLetterDistribution().MakeBag(gd.GetAlphabet())
	bd = board.MakeBoard(board.CrosswordGameBoard)
	gen = movegen.NewGordonGenerator(gd, bag, bd, strategy.NewSimpleSynergyStrategy(bag, "NWL18", gd.GetAlphabet(), "leave_values_011019_v5.csv"))
}

func load(q position) {
	pts, zero, over = [2]int{q.mine, q.theirs}, 0, false
	gen.Reset()
	a := gd.GetAlphabet()
	on := []alphabet.MachineLetter{}
	for i := 0; i < 15; i++ {
		row := strings.ReplaceAll(q.board[15*i:15*i+15], ".", " ")
		bd.SetRow(i, row, a)
		for _, x := range strings.ReplaceAll(row, " ", "") {
			l, err := a.Val(x)
			must(err)
			on = append(on, l)
		}
	}
	bag.RemoveTiles(on)
	rack, opp = alphabet.RackFromString(q.rack, a), alphabet.RackFromString(q.opp, a)
	n := int(a.NumLetters())
	bag.RemoveTiles(rack.TilesOn(n))
	bag.RemoveTiles(opp.TilesOn(n))
	// this release's SetRow does not count the tiles, and an uncounted board is taken for empty: lay the last tile once more as a play
	if k := strings.LastIndexFunc(q.board, func(r rune) bool { return r != '.' }); k >= 0 {
		l, _ := a.Val(rune(q.board[k]))
		bd.PlayMove(move.NewScoringMove(0, alphabet.MachineWord{l}, nil, false, 1, a, k/15, k%15, ""), gd, bag, false)
	}
	bd.GenAllCrossSets(gd, bag)
	bd.UpdateAllAnchors()
}

func all() []*move.Move {
	gen.SetOppRack(opp)
	gen.GenAll(rack)
	return gen.Plays()
}

func best() (*move.Move, float64, error) { m := all()[0]; return m, m.Equity(), nil }

func tiles(m *move.Move) string { return m.Tiles().UserVisible(m.Alphabet()) }

func word(w string) bool { return gaddag.FindWord(dawg, w) }

func state() (string, int, int, bool) { return rack.String(), pts[0], pts[1], over }

// lay: as xwordgame's PlayMove; rack and pts[0] are always the player on turn's
func lay(m *move.Move) error {
	drew := []alphabet.MachineLetter{}
	switch m.Action() {
	case move.MoveTypePlay:
		bd.PlayMove(m, gd, bag, false)
		if m.Score() != 0 {
			zero = 0
		}
		pts[0] += m.Score()
		drew = bag.DrawAtMost(m.TilesPlayed())
	case move.MoveTypeExchange:
		zero++
		var err error
		if drew, err = bag.Exchange([]alphabet.MachineLetter(m.Tiles())); err != nil {
			return err
		}
	default:
		zero++
		drew = nil
	}
	if m.Action() != move.MoveTypePass {
		rack.Set(append(drew, []alphabet.MachineLetter(m.Leave())...))
	}
	over = rack.NumTiles() == 0 || zero == 6
	rack, opp = opp, rack
	pts[0], pts[1] = pts[1], pts[0]
	return nil
}
