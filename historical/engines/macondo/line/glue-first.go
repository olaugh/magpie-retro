// the play at the head of the table that "sim show" prints
package main

import (
	"errors"
	"strings"

	"github.com/domino14/macondo/move"
)

func first(table string, plays []*move.Move) (*move.Move, float64, error) {
	for _, l := range strings.Split(table, "\n") {
		for _, m := range plays {
			if d := m.ShortDescription(); strings.HasPrefix(strings.TrimSpace(l), strings.TrimSpace(d)+" ") {
				return m, m.Equity(), nil
			}
		}
	}
	return nil, 0, errors.New("the simulation gives no play")
}
