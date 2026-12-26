/* the letters that fit square i of a play in direction d, by the word they make across it, and that word's points */
static void cross(u8 d, u8 i) { u8 *p; u8 j, a, b, k, s;
  if (let[d][i] || (i & 15) == 15 || i >= 240) return;
  j = SWAP(i); p = let[1 - d]; a = j; while (p[(u8)(a - 1)]) a--; b = j; while (p[(u8)(b + 1)]) b++;
  if (a == b) return;
  s = 0; for (k = a; ; k++) { if (p[k] && !(p[k] & BLANK)) s += points[p[k]]; if (k == b) break; } csc[d][i] = s;
  crs[d][i] = fits(p, a, j, b); }
