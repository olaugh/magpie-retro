// 0.4.8, 0.4.13
package main

import (
	"github.com/domino14/macondo/alphabet"
	"github.com/domino14/macondo/move"
)

func tiles(m *move.Move) string { return m.Tiles().UserVisible(m.Alphabet()) }

func word(w string) bool {
	if g == nil {
		b := make([]byte, 225)
		for i := range b {
			b[i] = '.'
		}
		load(read(string(b), "AEINRST", "0", "0", lexicon))
	}
	x, err := alphabet.ToMachineWord(w, g.Alphabet())
	return err == nil && g.Lexicon().HasWord(x)
}
