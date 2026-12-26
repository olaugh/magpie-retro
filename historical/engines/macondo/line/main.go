// macondo_line -- a released Macondo, 0.2.10 to 0.14.0, behind the line protocol of engines/fast/crab_line.c.
// This file is the same for all versions; glue-*.go calls the packages of one group of versions.
//
//	macondo_line DATA LEXICON PLAYER [THREADS [SECONDS]]      PLAYER: static, endgame (static, with the endgame solver) or sim
//
// In: 225 squares (. empty, a-z a blank), the rack, own points, the other's points.  Out: "pass", "exchange TILES" or "down row column WORD points".
// "?WORD" 1 or 0.  For tests: "*" before a position lists every play with its equity, "=" adds the equity (or the solver's value) to the answer.
// The opponent holds all unseen tiles if there are 7 or fewer; else seven of them picked by a hash of the position, only so that the bag has
// its right size: no player here is told or looks at them before the bag is empty.
package main

import (
	"bufio"
	"fmt"
	"hash/crc32"
	"hash/fnv"
	"math/rand"
	"os"
	"runtime"
	"sort"
	"strconv"
	"strings"

	"github.com/rs/zerolog"

	"github.com/domino14/macondo/move"
)

const count = "AAAAAAAAABBCCDDDDEEEEEEEEEEEEFFGGGHHIIIIIIIIIJKLLLLMMNNNNNNOOOOOOOOPPQRRRRRRSSSSTTTTTTUUUUVVWWXYYZ??"

type position struct {
	board, rack, opp, cgp string // opp: the tiles given to the other player
	mine, theirs, bag     int    // bag: tiles in the bag
}

func read(b, rack, mine, theirs, lex string) position {
	left := map[byte]int{}
	for i := 0; i < len(count); i++ {
		left[count[i]]++
	}
	rows := []string{}
	for r := 0; r < 15; r++ {
		s, n := "", 0
		for _, x := range []byte(b[15*r : 15*r+15]) {
			if x == '.' {
				n++
				continue
			}
			if n > 0 {
				s += strconv.Itoa(n)
				n = 0
			}
			s += string(x)
			if x >= 'a' {
				x = '?'
			}
			left[x]--
		}
		if n > 0 {
			s += strconv.Itoa(n)
		}
		rows = append(rows, s)
	}
	for i := 0; i < len(rack); i++ {
		left[rack[i]]--
	}
	un := []byte{}
	for x, n := range left {
		for ; n > 0; n-- {
			un = append(un, x)
		}
	}
	sort.Slice(un, func(i, j int) bool { return un[i] < un[j] })
	bag := len(un) - 7
	if bag > 0 {
		h := fnv.New64a()
		h.Write([]byte(b + rack))
		rand.New(rand.NewSource(int64(h.Sum64()))).Shuffle(len(un), func(i, j int) { un[i], un[j] = un[j], un[i] })
		un = un[:7]
	}
	m, _ := strconv.Atoi(mine)
	t, _ := strconv.Atoi(theirs)
	c := fmt.Sprintf("%s %s/%s %s/%s 0 lex %s; ld english;", strings.Join(rows, "/"), rack, un, mine, theirs, lex)
	if bag < 0 {
		bag = 0
	}
	return position{b, rack, string(un), c, m, t, bag}
}

func show(m *move.Move, b string) string {
	switch m.Action() {
	case move.MoveTypePlay:
	case move.MoveTypeExchange:
		return "exchange " + tiles(m)
	default:
		return "pass"
	}
	r, c, v := m.CoordsAndVertical()
	w := []byte(tiles(m))
	d := 0
	for i := range w {
		if w[i] == '.' {
			if v {
				w[i] = b[15*(r+i)+c]
			} else {
				w[i] = b[15*r+c+i]
			}
		}
	}
	if v {
		d = 1
	}
	return fmt.Sprintf("%d %d %d %s %d", d, r+1, c+1, w, m.Score())
}

func main() {
	zerolog.SetGlobalLevel(zerolog.Disabled)
	if os.Getenv("LINE_LOG") != "" {
		zerolog.SetGlobalLevel(zerolog.DebugLevel)
	}
	threads, seconds := 1, 10
	if len(os.Args) > 4 {
		threads, _ = strconv.Atoi(os.Args[4])
	}
	if len(os.Args) > 5 {
		seconds, _ = strconv.Atoi(os.Args[5])
	}
	runtime.GOMAXPROCS(threads) // the solvers start one thread a core whatever they are told
	lex := os.Args[2]
	setup(os.Args[1], lex, os.Args[3], threads, seconds)
	out := bufio.NewWriter(os.Stdout)
	os.Stdout = os.Stderr // some versions print their lines of play
	in := bufio.NewScanner(os.Stdin)
	in.Buffer(make([]byte, 1<<16), 1<<16)
	for in.Scan() {
		s := in.Text()
		if s[0] == '?' {
			fmt.Fprintln(out, map[bool]int{true: 1}[word(s[1:])])
			out.Flush()
			continue
		}
		if s[0] == '!' {
			n, _ := strconv.Atoi(s[1:])
			native(int64(n), lex, out)
			continue
		}
		mode := byte(0)
		if s[0] == '*' || s[0] == '=' || s[0] == '#' {
			mode, s = s[0], s[1:]
		}
		f := strings.Fields(s)
		load(read(f[0], f[1], f[2], f[3], lex))
		if mode == '*' {
			l := []string{}
			for _, m := range all() {
				l = append(l, fmt.Sprintf("%s %.4f", show(m, f[0]), m.Equity()))
			}
			fmt.Fprintln(out, strings.Join(l, "|"))
			out.Flush()
			continue
		}
		m, v, err := best()
		if err != nil {
			fmt.Fprintln(os.Stderr, "no play:", err)
			os.Exit(3) // the released program has none either
		}
		a := show(m, f[0])
		if mode == '#' {
			a += digest(v, f[0])
		}
		if mode == '=' {
			a += fmt.Sprintf(" %.4f", v)
		}
		fmt.Fprintln(out, a)
		out.Flush()
	}
}

// digest: the value, and a sum over all plays with their scores and equities, whatever their order
func digest(v float64, b string) string {
	l := all()
	n := uint32(0)
	for _, m := range l {
		n += crc32.ChecksumIEEE([]byte(fmt.Sprintf("%s %.3f", show(m, b), m.Equity())))
	}
	return fmt.Sprintf(" %.4f %d %08x", v, len(l), n)
}

// native: a game of the program with itself, moved by its own game from the first play on; the line protocol has to give the same ("#")
func native(seed int64, lex string, out *bufio.Writer) {
	t := []byte("AAAAAAAAABBCCDDDDEEEEEEEEEEEEFFGGGHHIIIIIIIIIJKLLLLMMNNNNNNOOOOOOOOPPQRRRRRRSSSSTTTTTTUUUUVVWWXYYZ??")
	rand.New(rand.NewSource(seed)).Shuffle(len(t), func(i, j int) { t[i], t[j] = t[j], t[i] })
	b := []byte(strings.Repeat(".", 225))
	q := read(string(b), string(t[:7]), "0", "0", lex)
	load(q)
	for {
		rack, mine, theirs, over := state()
		if over {
			fmt.Fprintf(out, "end %d %d\n", mine, theirs)
			break
		}
		m, v, err := best()
		if err != nil {
			panic(err)
		}
		a := show(m, string(b))
		fmt.Fprintf(out, "%s %s %d %d\t%s%s\n", b, rack, mine, theirs, a, digest(v, string(b)))
		out.Flush()
		if err := lay(m); err != nil {
			panic(err)
		}
		var d, r, c, p int
		var w string
		if n, _ := fmt.Sscan(a, &d, &r, &c, &w, &p); n == 5 {
			for i := range w {
				b[15*(r-1+d*i)+c-1+(1-d)*i] = w[i]
			}
		}
	}
	out.Flush()
}
