// 0.14.0 lets the solvers' threads be set too
package main

import "github.com/domino14/macondo/ai/bot"

func more(p *bot.BotTurnPlayer, threads int) {
	p.SetEndgameThreads(threads)
	p.SetPreendgameThreads(threads)
}
