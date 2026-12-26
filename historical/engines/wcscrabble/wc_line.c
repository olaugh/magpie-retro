/* wc_line.c -- Wayne Christopher's Scrabble 1.0 (1989) one position at a time, with the lines of ../fast/crab_line.c.  wc_line WORDS
   His move.c, dict.c, board.c are compiled as they are; the words are read in the order of the file, as he does.
   Kept: blanks count in full in the crosswords of a new play, and a blank that is played through becomes an ordinary letter to him
   (boardmove).  The second needs the history, so his board is carried from one request to the next: the new squares are taken for one play
   and its line for the main word; a play of one tile that makes words both ways is taken as across.
   Not his: he leaves the game when he finds no play (domove returns false and the game is over); here that is a pass.  He never exchanges. */
#include "scrabble.h"
bool debug = false, userpick = false;
bool user_confirm(char *m) { return false; }
void user_message(char *m) { }
char *user_question(char *m) { return ""; }
/* as in his util.c, whose own declarations of malloc no longer compile */
char *util_malloc(int num) { char *s = calloc(num, 1); if (!s) exit(1); return s; }
char *strsav(char *str) { return strcpy(malloc(strlen(str) + 1), str); }
static board_t *B;
static char was[225];
static void clear() { int i; for (i = 0; i < 225; i++) B->letters[i % 15][i / 15] = ZIP, was[i] = '.'; B->virgin = true; }
static char his(char c) { return isupper(c) ? tolower(c) : toupper(c); }        /* he keeps blanks in capitals */
static void follow(char *l)
{
    int i, k = 0, n = 0, at[225], h, x, y; for (i = 0; i < 225; i++) if (was[i] != '.' && was[i] != l[i]) { clear(); break; }
    for (i = 0; i < 225; i++) if (was[i] != l[i]) at[n++] = i;
    if (!n) return;
#define ON(x, y) ((x) >= 0 && (y) >= 0 && (x) < 15 && (y) < 15 && l[(y) * 15 + (x)] != '.')
    x = at[0] % 15, y = at[0] / 15; h = n > 1 ? at[1] / 15 == y : ON(x - 1, y) || ON(x + 1, y);
    for (k = 0; k < n; k++) if ((h ? at[k] / 15 != y : at[k] % 15 != x)) h = -1;
    if (h >= 0) { while (ON(x - h, y - !h)) x -= h, y -= !h; for (; ON(x, y); x += h, y += !h) if (was[y * 15 + x] != '.') B->letters[x][y] = tolower(B->letters[x][y]); }
    for (k = 0; k < n; k++) i = at[k], B->letters[i % 15][i / 15] = his(l[i]), was[i] = l[i];
    B->virgin = false;
}
int main(int argc, char **v)
{
    char l[600]; static player_t p; move_t m; int i, n; if (argc < 2) return 1;
    readdict(v[1]); B = makeboard(); clear();
    while (fgets(l, sizeof l, stdin)) {
        if (*l == '?') { char *e = l + 1; for (; isalpha(*e); e++) *e = tolower(*e); *e = 0; printf("%d\n", e > l + 1 && e - l - 1 <= 15 && isaword(l + 1) ? 1 : 0); fflush(stdout); continue; }
        if (strlen(l) < 227) { puts("error"); fflush(stdout); continue; }
        follow(l); bzero(&p, sizeof p); p.machine = true; for (n = 0, i = 226; l[i] > ' ' && n < 7; i++) p.working[n++] = l[i] == '?' ? WILD : tolower(l[i]);
        p.numworking = n; bestmove(B, &p, &m);
        if (m.points < 0) puts("pass");
        else {
            printf("%d %d %d ", !m.horiz, m.y + 1, m.x + 1);
            for (i = 0; i < m.length; i++) { char c = l[(m.y + (m.horiz ? 0 : i)) * 15 + m.x + (m.horiz ? i : 0)]; putchar(c != '.' ? c : m.wild[i] ? m.word[i] : toupper(m.word[i])); }
            printf(" %d\n", m.points);
        }
        fflush(stdout);
    }
    return 0;
}
