/* movetest.c - plays Crab 1.3 against itself without the screen and prints
   every rack and chosen move, so that two builds can be compared with diff.
   Links with the ORIGINAL genmove.o eval.o checks.o globals.o dict.o.
   The dealing and the bookkeeping are those of manager.c, without curses.
   usage: movetest games seed [ui]
   "ui" deals the second player first, as manager.c does for the program itself.
      K&R C: compiles on 4.3BSD and on the host */
#include <stdio.h>
#include "trie.h"
#include "globals.h"

extern char *currentmove;
char racks[2][28];
int score[2], wins[2];
#ifdef THOMAS
extern int noleave;
#endif

fillbag ()
{
    int i;
    for (i = 0, socksize = 0; i < 28; i++) {
	socksize += (sock[i] = letterquantity[i]);
	racks[0][i] = racks[1][i] = rack[i] = 0;
    }
}

deal (r) char *r;
{
    int i, j, k, c;
    for (i = 1, c = 7; i < 28; i++)
	c -= r[i];
    if (c == 7 && socksize == 0)
	anyrackempty = 1;
    if (socksize < c)
	c = socksize;
    for (i = 0; i < c; i++) {
	j = rand () % socksize;
	k = 0;
	while (j >= 0)
	    j -= sock[++k];
	r[k]++; sock[k]--; socksize--;
    }
}

putrack (r) char *r;
{
    int i, j;
    for (i = 1; i < 28; i++)
	for (j = 0; j < r[i]; j++)
	    putchar (i == 27 ? '?' : 'A' + i - 1);
}

int leftover (r) char *r;
{
    int i, t = 0;
    for (i = 1; i < 28; i++) t += r[i] * lettervalue[i];
    return t;
}

/* put bestmove on the board; print it as coordinate, word, score */
play ()
{
    char (*f)[17], (*x)[17], *w, s[20], t[8];
    int r, c, n;
    f = bestmove.fill;
    x = f == afill ? dfill : afill;
    r = bestmove.r;
    for (w = bestmove.word, c = bestmove.c - 1; *w; c--)
	if (!f[r][c]) {
	    f[r][c] = x[c][r] = *w & 077;
	    if (*w & BLANKBIT) rack[BLANK]--; else rack[chr (*w)]--;
	    w++;
	}
    while (f[r][c]) c--;
    for (n = 0; f[r][c + 1 + n]; n++)
	s[n] = chr (f[r][c + 1 + n]) + (blank (f[r][c + 1 + n]) ? 'a' : 'A') - 1;
    s[n] = 0;
    if (f == afill) sprintf (t, "%d%c", r, 'A' + c);
    else sprintf (t, "%c%d", 'A' + r - 1, c + 1);
    printf (" %s %s %d", t, s, bestmove.score);
}

main (ac, av) int ac; char *av[];
{
    int games = ac > 1 ? atoi (av[1]) : 1, seed = ac > 2 ? atoi (av[2]) : 1;
    int g, i, j, me, turn, total = 0, moves = 0;
    for (g = 0; g < games; g++) {
	srand (seed + g);
	for (i = 0; i < 17; i++)
	    for (j = 0; j < 17; j++)
		afill[i][j] = dfill[i][j] = 0;
	fillbag ();
	anyrackempty = consecutivepasses = score[0] = score[1] = 0;
	if (ac > 3) deal (racks[1]);
	deal (racks[0]);
	if (ac <= 3) deal (racks[1]);
	for (turn = me = 0; ; me = !me) {
	    for (i = 0; i < 28; i++) rack[i] = racks[me][i];
	    printf ("g%d t%d p%d ", seed + g, ++turn, me + 1);
	    putrack (rack);
	    computechecks (dfill, acheck, atrans);
	    computechecks (afill, dcheck, dtrans);
#ifdef THOMAS
	    if (ac > 4) noleave = me;	/* player 2 plays as Crab 1.3 */
	    startsearch (score[me], score[!me]);
#else
	    bestmove.value = -1000;
#endif
	    if (afill[8][8]) {
		putp (acheck, afill, atrans);
		putp (dcheck, dfill, dtrans);
	    }
	    else
		firstmove ();
	    moves++;
#ifdef THOMAS
	    if (bestmove.word[0]) {
#else
	    if (bestmove.value > -1000) {
#endif
		play ();
		score[me] += bestmove.score;
		consecutivepasses = 0;
		deal (rack);
	    }
	    else {
		printf (socksize ? " pass 0" : " pass-empty-bag 0");
		consecutivepasses++;
	    }
	    printf (" %d\n", score[me]);
	    for (i = 0; i < 28; i++) racks[me][i] = rack[i];
	    if (consecutivepasses > 2 || anyrackempty)
		break;
	}
	i = leftover (racks[0]); j = leftover (racks[1]);
	score[0] -= i; score[1] -= j;
	if (anyrackempty) { score[0] += j; score[1] += i; }
	printf ("g%d end %d-%d\n", seed + g, score[0], score[1]);
	for (i = 1; i < 16; i++) {
	    for (j = 1; j < 16; j++)
		putchar (!afill[i][j] ? '.' : chr (afill[i][j]) + (blank (afill[i][j]) ? 'a' : 'A') - 1);
	    putchar ('\n');
	}
	total += score[0] + score[1];
	if (score[0] > score[1]) wins[0]++;
	if (score[1] > score[0]) wins[1]++;
    }
    fprintf (stderr, "%d games %d turns, average final score %d, wins %d-%d\n", games, moves, total / (2 * games), wins[0], wins[1]);
    exit (0);
}
