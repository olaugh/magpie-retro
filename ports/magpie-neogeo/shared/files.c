/* What outlives the power. AES: the memory card, 1,728 bytes for all games together, only through the system ROM's CARD call. MVS: the block bram[], which the system ROM keeps in its battery RAM.
   Neither holds the game as it is in memory (2,816 bytes), so it is packed: the settings, the bag, the racks, and each turn in 13 bytes on average. A review is worked out again, and so are its simulations.
   On the card two records in turn (saves 0 and 1 of our number; the owner's own version has 2 and 3): a card pulled out or the power gone while one is written leaves the other. The block of the MVS is one.
   On an AES the block is there too and is looked at when we start: the NeoSD's manual says its "BackRAM Save" keeps it on the SD card there as well. Untested.
   Layout: 20 letters of title, u16 sum[2] of the rest, u16 length, then bits, the highest first */
#include <string.h>
#include "app.h"
#include "../src/neo.h"
#include "../screen/vid.h"
Opt opt; u8 slow_disk, optdue, svlex; static u8 hasgame; static u16 seq;
#ifdef JOHN
#define SUB 2
#define SALT 0x4A47
#else
#define SUB 0
#define SALT 0x4E47
#endif
#define TITLE 20
#define MAXREC 1088             /* 17 blocks of 64: 60 turns with their racks at worst are 1,069 bytes */
#define B(a) (*(volatile u8 *)(a))
#define W(a) (*(volatile u16 *)(a))
#define MVS (B(0x10FD82) & 0x80)
#ifndef CARDNGH
#define CARDNGH 0x2412
#endif
u8 bram[BRAMSIZE + 4] __attribute__((section(".bss.keep"), aligned(2)));
extern u32 _bss_end[]; _Static_assert(BRAMSIZE >= MAXREC, "the block");
volatile u8 svanswer;           /* the system ROM's last word: 0 good, 0x80 no card, 0x81 not formatted, 0x84 full, 0x85 write protected */
static u8 *bp; static u8 bitn; static u16 total;
static void wb(u16 v, u8 n) { while (n--) { if (v >> n & 1) *bp |= 0x80 >> bitn; if (++bitn == 8) { bitn = 0; bp++; } } }
static u16 rb(u8 n) { u16 v = 0; while (n--) { v = v << 1 | ((*bp << bitn & 0x80) != 0); if (++bitn == 8) { bitn = 0; bp++; } } return v; }
/* behind the block, where a restart by a coin leaves them alone; start.s clears them at the first start */
#define YES 0x5A
#define dirty bram[BRAMSIZE + 2]        /* the block is newer than what the system ROM has of it */
#define alone bram[BRAMSIZE + 3]        /* AES: the person plays without saving */
u8 svfail;                      /* the answer to the last save: 0 good */
static u8 *rec = bram;          /* the record being read */
static u8 occ[30];              /* squares taken, as the turns are gone through */
static u8 taken(u8 q) { return occ[q >> 3] >> (q & 7) & 1; }
static u8 five(u8 t) { return t == 255 ? 31 : t; }
/* 0 format, 2 load, 3 save, 4 delete */
static u8 card(u8 cmd, u8 sub, void *at, u16 size) { if (B(0x380000) & 0x30) return svanswer = 0x80; if (cmd != 2) { B(0x3A0005) = 0; B(0x3A0017) = 0; } B(0x10FDC4) = cmd; B(0x10FDC6) = 0xFF; /* a system ROM without the call leaves it: an error, not a success */ *(volatile u32 *)0x10FDC8 = (u32)at; W(0x10FDCC) = size; W(0x10FDCE) = CARDNGH; W(0x10FDD0) = sub; __asm__ volatile("jsr 0xC00468" : : : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "a0", "a1", "a2", "a3", "a4", "cc", "memory"); if (cmd != 2) { B(0x3A0015) = 0; B(0x3A0007) = 0; } return svanswer = B(0x10FDC6); }
static void sums(u16 *s) { const u8 *p = rec + TITLE + 4, *e = rec + total; u16 a = SALT, b = total; while (p < e) { a += *p++; b += a; } s[0] = a; s[1] = b; }
static void pack(void) { static const char t[TITLE + 1] = "MAGPIE GAME         "; u8 i, j, q, k; u16 s[2]; rec = bram; for (total = 0; total < MAXREC; total++) bram[total] = 0; for (i = 0; i < TITLE; i++) bram[i] = t[i]; for (i = 0; i < 30; i++) occ[i] = 0;
  bp = bram + TITLE + 6; bitn = 0; wb(seq, 16); for (i = 0; i < sizeof opt; i++) wb(((u8 *)&opt)[i], 8); wb(hasgame = G.nbag || G.n, 1); wb(watching ? 2 : you, 2); wb(svlex, 1); if (hasgame) {
  wb(G.nbag, 7); for (i = 0; i < G.nbag; i++) wb(G.bag[i], 5); for (j = 0; j < 2; j++) { wb(G.score[j], 16); wb(G.last[j], 16); wb(G.left[j], 16); wb(G.frac[j], 6); k = 0; for (i = 0; i < 27; i++) for (q = G.rack[j][i]; q; q--, k++) wb(i, 5); for (; k < 7; k++) wb(31, 5); }
  wb(G.turn, 1); wb(G.zeros, 4); wb(G.over, 2); wb(G.timed, 6); wb(G.n, 6);
  for (i = 0; i < G.n; i++) { const Turn *u = &G.t[i]; const Play *p = &u->p; for (j = 0; j < 7; j++) wb(five(u->rack[j]), 5); wb(u->bag, 7); wb(p->dir, 2); wb(p->score, 11); wb(p->eq, 16); if (p->dir > DOWN) { wb(p->n, 3); for (j = 0; j < p->n; j++) wb(p->t[j], 5); continue; }
    wb(p->sq, 8); wb(p->len, 4); for (j = 0, q = p->sq; j < p->len; j++, q += p->dir ? 16 : 1) if (!taken(q)) { occ[q >> 3] |= 1 << (q & 7); wb((p->t[j] & BLANK) != 0, 1); wb(p->t[j] & 31, 5); } } }
  total = bp - bram + (bitn != 0); bram[TITLE + 4] = total >> 8; bram[TITLE + 5] = total; sums(s); for (i = 0; i < 2; i++) { bram[TITLE + 2 * i] = s[i] >> 8; bram[TITLE + 2 * i + 1] = s[i]; } }
static s16 sx(u16 v, u8 n) { return (s16)(v << (16 - n)) >> (16 - n); }
static u8 good(void) { u16 s[2]; u8 i; total = rec[TITLE + 4] << 8 | rec[TITLE + 5]; if (total < TITLE + 6 || total > MAXREC) return 0; sums(s); for (i = 0; i < 2; i++) if (rec[TITLE + 2 * i] != s[i] >> 8 || rec[TITLE + 2 * i + 1] != (u8)s[i]) return 0; return 1; }
static u8 inyou, inlex; static Opt inopt;
static void heads(void) { u8 i; bp = rec + TITLE + 6; bitn = 0; seq = rb(16); for (i = 0; i < sizeof opt; i++) ((u8 *)&inopt)[i] = rb(8); hasgame = rb(1); inyou = rb(2); inlex = rb(1); }
static void unpack(void) { u8 i, j, q, k; u8 *z = (u8 *)&G; u16 a; for (a = 0; a < sizeof G; a++) z[a] = 0; for (i = 0; i < 30; i++) occ[i] = 0;
  G.nbag = rb(7); for (i = 0; i < G.nbag; i++) G.bag[i] = rb(5); for (j = 0; j < 2; j++) { G.score[j] = rb(16); G.last[j] = rb(16); G.left[j] = rb(16); G.frac[j] = rb(6); for (i = 0; i < 7; i++) if ((k = rb(5)) != 31) G.rack[j][k]++; }
  G.turn = rb(1); G.zeros = rb(4); G.over = rb(2); G.timed = rb(6); G.n = rb(6);
  for (i = 0; i < G.n; i++) { Turn *u = &G.t[i]; Play *p = &u->p; for (j = 0; j < 7; j++) { k = rb(5); u->rack[j] = k == 31 ? 255 : k; } u->bag = rb(7); p->dir = rb(2); p->score = sx(rb(11), 11); p->eq = rb(16); if (p->dir > DOWN) { p->n = rb(3); p->len = p->dir == EXCHANGE ? p->n : 0; for (j = 0; j < p->n; j++) p->t[j] = rb(5); continue; }
    p->sq = rb(8); p->len = rb(4); for (j = 0, q = p->sq; j < p->len; j++, q += p->dir ? 16 : 1) if (!taken(q)) { occ[q >> 3] |= 1 << (q & 7); p->t[j] = rb(1) ? BLANK : 0; p->t[j] |= rb(5); p->n++; } } }
/* a card's record into the room of the word search, which is not in use when something is loaded */
static u8 oncard(u8 i) { rec = (u8 *)_bss_end; if (card(2, SUB + i, rec, 64)) return 0; total = rec[TITLE + 4] << 8 | rec[TITLE + 5]; return total >= TITLE + 6 && total <= MAXREC && !card(2, SUB + i, rec, (total + 63) & ~63) && good(); }
static u8 cardslot;         /* the card's record that was written or read last */
/* the newest record there is; its head has been read then, and bp stands at the game. 0: none */
static u8 newest(void) { u8 i, b = 255; u16 s = 0; if (!MVS) for (i = 0; i < 2; i++) if (oncard(i)) { heads(); if (b == 255 || (s16)(seq - s) > 0) { b = i; s = seq; } } rec = bram; if (good()) { heads(); if (b == 255 || (s16)(seq - s) > 0) return 1; } if (b == 255 || !oncard(b)) return 0; heads(); cardslot = b; return 1; }
/* full: room is made by giving up the other of the two */
static void put(u8 i) { u16 n = (total + 63) & ~63; if (card(3, SUB + i, bram, n) == 0x84) { card(4, SUB + i, bram, 0); if (card(3, SUB + i, bram, n) == 0x84) { card(4, SUB + (i ^ 1), bram, 0); card(3, SUB + i, bram, n); } } svfail = svanswer; }
static u8 store(void) { optdue = 0; seq++; pack(); dirty = YES; if (!MVS) { put(cardslot ^ 1); if (!svfail) cardslot ^= 1; } return !svfail; }
/* ---- what shared/ui.c calls ---- */
u8 game_save(void) { return store(); }
void opt_save(void) { opt.plies = plies; optdue = 1; } void opt_store(void) { if (alone != YES) store(); optdue = 0; }
u8 opt_load(void) { u8 ok = newest(); if (ok) opt = inopt; else { memset(&opt, 0, sizeof opt); opt.plies = 2; opt.mark = 2;               /* a blank: a letter in another color, with a zero */
#ifdef JOHN                     /* the owner's own image: vowels first, blanks upper case with a red outline (that is so here anyway), plays styled */
    opt.vowels = opt.styled = 1;
#endif
  }
  /* a file may be damaged or from another version: nothing out of its range */
#define MAX1(f, m) if (opt.f > (m)) opt.f = 0;
  MAX1(nolabels, 1) MAX1(light, 1) MAX1(nopoints, 1) MAX1(vowels, 1) MAX1(clk, 3) MAX1(level, 4) MAX1(first, 2) MAX1(lower, 1) MAX1(upper, 1)
  if (opt.sharp & 0x7E) opt.sharp = 0;
  MAX1(mode, NMODES - 1) MAX1(flat, 1) MAX1(steady, 1)
  MAX1(raised, 1) MAX1(mark, 4) MAX1(line, 4) MAX1(plain, 1) MAX1(styled, 1) MAX1(watch, 7) MAX1(level2, 4)
  MAX1(noheat, 1) MAX1(heatply, MAXPLIES - 1) MAX1(heatseven, 1)
  if (opt.plies < 1 || opt.plies > MAXPLIES) opt.plies = 2; if (opt.lex >= nlex) opt.lex = 0; MAX1(simtime, 4)
  plies = opt.plies; return ok; }
u8 game_load(void) { u8 i, k; u16 n; if (!newest() || !hasgame || inyou > 2) return 0; unpack(); if (G.n > MAXTURNS || G.nbag > 100) { G.n = G.nbag = 0; return 0; }
  n = G.nbag; for (k = 0; k < 2; k++) for (i = 0; i < 27; i++) n += G.rack[k][i]; for (i = 0; i < G.n; i++) if (G.t[i].p.dir <= DOWN) n += G.t[i].p.n; if (n != 100) { G.n = G.nbag = 0; return 0; }
  watching = inyou == 2; you = watching ? G.turn : inyou; opt.lex = svlex = inlex; return 1; }
u8 sims_save(void) { return 0; } u8 sims_load(void) { return 0; }
/* Back to the system ROM, which copies the block when it gets control, and only then as far as is written down: so after each game, on the way to the title. It starts us again at once. An AES has no use for it, unless the cartridge keeps the block: tried when the card does not */
void save_home(void) { if (dirty != YES || (!MVS && !svfail)) return; dirty = 0; B(0x3A001D) = 0; /* nullbios locks its battery RAM and forgets it as it saves */ __asm__ volatile("move.w #0x2700, %sr"); B(0x10FDAF) = 1; B(0x10FDB6) = 3; __asm__ volatile("lea 0x10F2FC, %sp\n\tjmp 0xC00444"); }
/* a new game begins: if it cannot be saved the person hears it now. 0: back to the title */
extern u8 menu(const char *title, u8 n, u8 start);
u8 card_ok(void) { u8 k, a; if (MVS || alone == YES) return 1; for (;;) { store(); a = svfail; if (!a) return 1; mitem[0] = "PLAY, NOT SAVED"; mitem[1] = "TRY AGAIN"; mitem[2] = "FORMAT CARD";
    k = menu(a == 0x80 ? "NO MEMORY CARD" : a == 0x81 ? "NEW MEMORY CARD" : a == 0x84 ? "CARD IS FULL" : a == 0x85 ? "CARD IS LOCKED" : "CARD ERROR", a == 0x81 || a == 0x83 ? 3 : 2, 0); if (k == 255) return 0; if (!k) { alone = YES; return 1; } if (k == 2) { mitem[0] = "NO"; mitem[1] = "YES"; if (menu("ERASE THE CARD?", 2, 0) == 1) card(0, 0, bram, 0); } } }
u8 sv_lost(void) { return !MVS && svfail && alone != YES; }     /* the last save did not go well */
