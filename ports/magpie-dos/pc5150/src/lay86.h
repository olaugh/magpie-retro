/* With -DLAY: 12 plays a person might lay, right and wrong ones, on every position: what check_play says of each goes to f. play86.c writes it, host/judge.c compares */
typedef struct { u8 r, dir, sq, len; s16 score, eq; u8 bad[16]; } Laid;
static u32 lseed; static u8 lrnd(u8 n) { lseed = lseed * 1103515245UL + 12345; return (u8)((u16)(lseed >> 16) % n); }
static u16 lays[8];             /* how many of each answer */
static void lay_all(FILE *f) { static Play b, p; static u8 sq[7], ti[7], hand[7], at[7]; static Laid o; u8 n, i, j, k, q, d; b = top[0]; lseed = (u32)G.n * 7919 + onboard * 31 + rk[5] + 1;
  k = 0; for (i = 0; i < 27; i++) for (j = rk[i]; j; j--) hand[k++] = i;
  for (q = 0; q < 12; q++) { n = 0; if (q < 9 && b.dir <= DOWN) { for (i = 0; i < b.len; i++) if (b.t[i]) { sq[n] = b.dir ? b.sq + i * 16 : b.sq + i; ti[n++] = b.t[i]; } }
    else { d = lrnd(2); i = (u8)(lrnd(15) << 4 | lrnd(15)); j = lrnd(k) + 1; while (n < j && (i & 15) < 15 && i < 240) { if (!let[0][i]) { sq[n] = i; ti[n] = hand[n]; if (!ti[n]) ti[n] = BLANK | (lrnd(26) + 1); n++; } i += d ? 16 : 1; } if (!n) continue; }
    if (q == 1 || q == 2) { i = lrnd(n); ti[i] = BLANK | (lrnd(26) + 1); if (!rk[0]) ti[i] = hand[lrnd(k)]; }
    else if (q == 3 || q == 4) { i = lrnd(n); j = lrnd(n); d = ti[i]; ti[i] = ti[j]; ti[j] = d; }
    else if (q == 5) { if (n > 1) n--; } else if (q == 6) { if (n > 2) { sq[1] = sq[n - 1]; ti[1] = ti[n - 1]; n--; } }
    else if (q == 7 || q == 8) { d = q == 7 ? 1 : 16; for (i = 0; i < n; i++) if (let[0][(u8)(sq[i] + d)] || ((sq[i] + d) & 15) == 15 || sq[i] + d >= 240) break; if (i < n) continue; for (i = 0; i < n; i++) sq[i] += d; }
    { static u8 c[27]; for (i = 0; i < 27; i++) c[i] = rk[i]; for (i = 0; i < n; i++) { d = ti[i] & BLANK ? 0 : ti[i]; if (!c[d]) break; c[d]--; } if (i < n) continue; }
    for (i = 0; i < 16; i++) badword[i] = 0; o.r = check_play(sq, ti, n, &p); if (o.r < 8) lays[o.r]++; o.dir = o.sq = o.len = 0; o.score = o.eq = 0; for (i = 0; i < 16; i++) o.bad[i] = badword[i];
    if (o.r == OK || o.r == E_WORD) { o.dir = p.dir; o.sq = p.sq; o.len = p.len; o.score = p.score; o.eq = p.eq; } fwrite(&o, sizeof o, 1, f); } (void)at; }
