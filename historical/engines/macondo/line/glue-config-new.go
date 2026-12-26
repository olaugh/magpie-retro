// 0.8.8 on: the settings are read by viper; HOME should point to an empty directory, or it reads the user's own
package main

import (
	"os"

	"github.com/domino14/macondo/ai/bot"
)

func settings(data string) *bot.BotConfig {
	os.Setenv("HOME", data)                                 // not the user's own config.yaml
	os.Setenv("MACONDO_LEXICON_URL", "http://127.0.0.1:9/") // 0.14.0 looks for newer word lists on the net
	os.Setenv("MACONDO_LEXICON_AUTO_UPDATE", "off")
	b := &bot.BotConfig{}
	if err := b.Config.Load(nil); err != nil {
		panic(err)
	}
	b.Config.Set("data-path", data)
	b.Config.Set("ttable-mem-fraction", 0.02) // the release takes a quarter of the memory for the endgame's table; that is for one program on the machine
	return b
}
