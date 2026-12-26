/* mksav GAME.GCG OUT.SAV TURNS YOU LEX: a game from a GCG file as the program's saved game (shared/files.c) for tools/mkcard.py, big endian as on the console, after so many turns (99: all). YOU: 0 or 1, the player whom the person is. LEX: 0 NWL23, 1 CSW24.
   DATA: where the words are; every play is checked with check_play. For pictures and tests with a real game */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
#include "heat.h"
#include "data.h"
void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 n) { return 0; } u16 v_ticks(void) { return 0; } u8 v_pad(void) { return 0; } void think_tick(void) { } u8 data_stop;
typedef struct { Game g; u8 you, lex; } Saved;
static struct { int pl; char rack[16], pos[8], word[24]; } m[80]; static int nm;
static void rackof(const char *s, u8 *r) { memset(r, 0, 27); for (; *s; s++) r[*s == '?' ? 0 : *s - 64]++; }
int main(int c, char **v) { FILE *f = fopen(v[1], "r"); char l[200], name[8]; int i, k, n, want = atoi(v[3]); static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; Saved s;
  data_dir = getenv("DATA"); if (!f || !data_load(atoi(v[5]) ? "CSW24" : "NWL23", 0, 0)) return 1;
  while (fgets(l, 200, f)) { int sc; if (l[0] != '>') continue; if (sscanf(l + 1, "%7s %15s %7s %23s %d", name, m[nm].rack, m[nm].pos, m[nm].word, &sc) < 4 || m[nm].rack[0] == '(') continue; m[nm].pl = name[1] - '1'; if (m[nm].pos[0] == '-') { strcpy(m[nm].word, m[nm].pos + 1); m[nm].pos[0] = 0; } nm++; }
  game_new(1, m[0].pl); for (i = 0; i < nm && i < want; i++) { static Play p; u8 on[27]; memset(on, 0, 27); memset(G.rack, 0, sizeof G.rack); G.turn = m[i].pl; rackof(m[i].rack, G.rack[G.turn]); for (k = i + 1; k < nm; k++) if (m[k].pl != G.turn) { rackof(m[k].rack, G.rack[1 - G.turn]); break; }
    game_goto(G.n); for (k = 0; k < 240; k++) if ((k & 15) != 15 && let[0][k]) on[let[0][k] & BLANK ? 0 : let[0][k]]++; G.nbag = 0; for (k = 0; k < 27; k++) for (n = dist[k] - on[k] - G.rack[0][k] - G.rack[1][k]; n > 0; n--) G.bag[G.nbag++] = k; for (k = i + 1; k < nm && m[k].pl == G.turn; k++) ; if (k >= nm) while (G.nbag) G.rack[1 - G.turn][G.bag[--G.nbag]]++;          /* the last turn: what is left is the other's */ game_ready();
    memset(&p, 0, sizeof p); if (!m[i].pos[0]) { p.dir = EXCHANGE; for (k = 0; m[i].word[k]; k++) p.t[k] = m[i].word[k] == '?' ? 0 : m[i].word[k] - 64; p.len = p.n = k; p.eq = leave_after(&p); }
    else { u8 sq[7], ti[7], q; int across = m[i].pos[0] <= '9', row, col; n = 0; if (across) { row = atoi(m[i].pos); col = m[i].pos[strlen(m[i].pos) - 1] - 'A'; } else { col = m[i].pos[0] - 'A'; row = atoi(m[i].pos + 1); } q = (row - 1) << 4 | col; for (k = 0; m[i].word[k]; k++, q += across ? 1 : 16) if (m[i].word[k] != '.') { sq[n] = q; ti[n++] = m[i].word[k] >= 'a' ? (m[i].word[k] - 96) | BLANK : m[i].word[k] - 64; } k = check_play(sq, ti, n, &p); if (k != OK) { printf("turn %d %s %s: refused, %d\n", i + 1, m[i].pos, m[i].word, k); return 1; } }
    game_commit(&p); if (i + 1 < nm && !G.over) { memset(G.rack[0], 0, 27); memset(G.rack[1], 0, 27); rackof(m[i + 1].rack, G.rack[m[i + 1].pl]); for (k = i + 2; k < nm; k++) if (m[k].pl != m[i + 1].pl) { rackof(m[k].rack, G.rack[m[k].pl]); break; }
      G.nbag = 0; memset(on, 0, 27); for (k = 0; k < 240; k++) if ((k & 15) != 15 && let[0][k]) on[let[0][k] & BLANK ? 0 : let[0][k]]++; for (k = 0; k < 27; k++) for (n = dist[k] - on[k] - G.rack[0][k] - G.rack[1][k]; n > 0; n--) G.bag[G.nbag++] = k; } }
  memset(&s, 0, sizeof s); s.g = G; s.you = atoi(v[4]); s.lex = atoi(v[5]); { int k_;
#define SW(x) (x) = __builtin_bswap16(x)
    SW(s.g.score[0]); SW(s.g.score[1]); SW(s.g.last[0]); SW(s.g.last[1]); SW(s.g.left[0]); SW(s.g.left[1]); for (k_ = 0; k_ < MAXTURNS; k_++) { Turn *t = &s.g.t[k_]; Judge *j = &s.g.j[k_]; SW(t->p.eq); SW(t->p.score); SW(t->lost); SW(j->w); SW(j->p); SW(j->n); } }
  f = fopen(v[2], "wb"); fwrite(&s, sizeof s, 1, f); fclose(f);
  printf("%s: %d turns, %d : %d, %d in the bag, %s\n", v[2], G.n, G.score[0], G.score[1], G.nbag, G.over ? "over" : "going on"); return 0; }
