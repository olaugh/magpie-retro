// 0.5.0 to 0.8.7: the settings are fields
package main

import (
	"reflect"

	"github.com/domino14/macondo/ai/bot"
	"github.com/domino14/macondo/config"
)

func settings(data string) *bot.BotConfig {
	c := config.DefaultConfig()
	if f := reflect.ValueOf(&c).Elem().FieldByName("DataPath"); f.IsValid() {
		f.SetString(data)
	}
	c.LexiconPath, c.StrategyParamsPath, c.LetterDistributionPath = data+"/lexica", data+"/strategy", data+"/letterdistributions"
	return &bot.BotConfig{Config: c}
}
