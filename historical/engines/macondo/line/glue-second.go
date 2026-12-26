// 0.4.13: the solver wants a second generator, made as shell.go does (backupgen)
package main

import (
	"github.com/domino14/macondo/gaddag"
	"github.com/domino14/macondo/movegen"
)

func second() movegen.MoveGenerator {
	gd, err := gaddag.Get(&conf, g.LexiconName())
	if err != nil {
		panic(err)
	}
	return movegen.NewGordonGenerator(gd, p.Board(), p.Bag().LetterDistribution())
}
