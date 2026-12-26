//go:build ignore

// siu_line -- Macondo 1.x (the Zig engine, spoken to in SIU) behind the line protocol.
//
//	siu_line ENGINE DATA LEXICON PLAYER [THREADS [SECONDS]]   PLAYER: static (go gen), endgame (static, go auto once seven tiles or fewer are unseen), sim (go auto: the elite bot's turn)
package main

import (
	"bufio"
	"encoding/binary"
	"fmt"
	"os"
	"os/exec"
	"strconv"
	"strings"
)

func main() {
	a := os.Args
	who, threads, seconds := a[4], "1", "10"
	if len(a) > 5 {
		threads = a[5]
	}
	if len(a) > 6 {
		seconds = a[6]
	}
	e := exec.Command(a[1])
	e.Stderr = os.Stderr
	w, _ := e.StdinPipe()
	r, _ := e.StdoutPipe()
	if err := e.Start(); err != nil {
		panic(err)
	}
	rd := bufio.NewReaderSize(r, 1<<20)
	// ask sends a command and gives the lines up to the one that starts with one of the ends
	ask := func(cmd string, ends ...string) []string {
		fmt.Fprintln(w, cmd)
		l := []string{}
		for {
			s, err := rd.ReadString('\n')
			if err != nil {
				fmt.Fprintln(os.Stderr, "engine ended:", e.Wait())
				os.Exit(3)
			}
			s = strings.TrimSpace(s)
			l = append(l, s)
			if strings.HasPrefix(s, "info string error") {
				fmt.Fprintln(os.Stderr, s)
				os.Exit(3)
			}
			for _, x := range ends {
				if strings.HasPrefix(s, x) {
					return l
				}
			}
		}
	}
	for _, o := range []string{"Threads " + threads, "DataPath " + a[2], "Lexicon " + a[3], "RackTables false"} {
		f := strings.SplitN(o, " ", 2)
		fmt.Fprintf(w, "setoption name %s value %s\n", f[0], f[1])
	}
	graph, err := os.ReadFile(a[2] + "/lexica/gaddag/" + a[3] + ".kwg")
	if err != nil {
		panic(err)
	}
	out := bufio.NewWriter(os.Stdout)
	in := bufio.NewScanner(os.Stdin)
	for in.Scan() {
		s := in.Text()
		if s[0] == '?' {
			fmt.Fprintln(out, map[bool]int{true: 1}[inGraph(graph, s[1:])])
			out.Flush()
			continue
		}
		mode := byte(0)
		if s[0] == '*' || s[0] == '=' {
			mode, s = s[0], s[1:]
		}
		f := strings.Fields(s)
		b, n, rows := f[0], 93-len(f[1]), []string{}
		for i := 0; i < 15; i++ {
			row, e := "", 0
			for _, c := range b[15*i : 15*i+15] {
				if c == '.' {
					e++
					continue
				}
				n--
				if e > 0 {
					row += strconv.Itoa(e)
				}
				e = 0
				row += string(c)
			}
			if e > 0 {
				row += strconv.Itoa(e)
			}
			rows = append(rows, row)
		}
		fmt.Fprintf(w, "position cgp %s %s/ %s/%s 0 lex %s; ld english;\n", strings.Join(rows, "/"), f[1], f[2], f[3], a[3])
		switch {
		case mode == '*':
			l := []string{}
			for _, x := range ask("go gen top 100000", "bestmove") {
				if y := strings.Fields(x); len(y) > 7 && y[1] == "gen" {
					l = append(l, show(y[3], y[5], b)+" "+y[7])
				}
			}
			fmt.Fprintln(out, strings.Join(l, "|"))
		case who == "sim" || who == "endgame" && n <= 0: // n: the tiles in the bag, less than none when the other rack is short
			l := ask("go auto movetime "+seconds+"000 threads "+threads, "bestmove")
			m := strings.Fields(l[len(l)-1])[1]
			points := "0"
			for _, x := range ask("go gen top 100000", "bestmove") { // bestmove comes without its score
				if y := strings.Fields(x); len(y) > 7 && y[3] == m {
					points = y[5]
				}
			}
			fmt.Fprint(out, show(m, points, b))
			if mode == '=' {
				for _, x := range l {
					if strings.HasPrefix(x, "info endgame") || strings.HasPrefix(x, "info peg") {
						fmt.Fprint(out, " | ", x)
					}
				}
			}
			fmt.Fprintln(out)
		default:
			for _, x := range ask("go gen top 1", "bestmove") {
				if y := strings.Fields(x); len(y) > 7 && y[1] == "gen" {
					fmt.Fprint(out, show(y[3], y[5], b))
					if mode == '=' {
						fmt.Fprint(out, " ", y[7])
					}
					fmt.Fprintln(out)
				}
			}
		}
		out.Flush()
	}
	fmt.Fprintln(w, "quit")
	e.Wait()
}

// show turns 8G.S(CAT)TER into down row column WORD points
func show(m, points, b string) string {
	if m == "pass" {
		return m
	}
	at, word, _ := strings.Cut(m, ".")
	if at == "ex" {
		return "exchange " + word
	}
	down := 0
	i := strings.IndexFunc(at, func(c rune) bool { return c >= 'A' })
	col, row := at[i:], at[:i]
	if i == 0 {
		down, col, row = 1, at[:1], at[1:]
	}
	return fmt.Sprintf("%d %s %d %s %s", down, row, col[0]-'A'+1, strings.NewReplacer("(", "", ")", "").Replace(word), points)
}

// inGraph looks a word up in the engine's own word graph: SIU has no command for it
func inGraph(g []byte, w string) bool {
	node := func(i uint32) uint32 { return binary.LittleEndian.Uint32(g[4*i:]) }
	at, good := node(0)&0x3fffff, false
	for _, c := range w {
		if at == 0 {
			return false
		}
		for node(at)>>24 != uint32(c-'A'+1) {
			if node(at)>>22&1 == 1 {
				return false
			}
			at++
		}
		at, good = node(at)&0x3fffff, node(at)>>23&1 == 1
	}
	return good
}
