/* The four pixel writers: one bit, two bits, four planes, bytes. On an 8088 a video byte costs 20 to 30 clocks and a shift 4 a bit, so whole bytes are
   written without being read, aligned letters are not shifted, and empty bytes of a letter are skipped. */
#include "vid.h"
#include "ink.h"
#ifdef VTAP
#define TAPF(x, y, w, h, i) tap_fill(x, y, w, h, i)
#define TAPG(x, y, r, w, h, i) tap_glyph(x, y, r, w, h, i)
#else
#define TAPF(x, y, w, h, i)
#define TAPG(x, y, r, w, h, i)
#endif
#define T_SEL 6
/* the color in this mode's terms, left or right of the panel's edge */
static u8 ink(u16 x, u16 y, u8 c) { if (x < vid.l->panx) return c; c |= 16; if (vfmt < FM_4 && selr > x && x >= selx && y >= sely && y < selb) c += 16; return c; }
/* two bits a pixel: four pixels as a byte */
static const u8 two[16] = {0, 3, 12, 15, 48, 51, 60, 63, 192, 195, 204, 207, 240, 243, 252, 255};
#define NEXTROW(o) { o += 0x2000; if (o >= vovf) o -= vback; }
static voff rowat(u16 y) { if (vovf == 0x4000) return (y & 1 ? 0x2000 : 0) + (y >> 1) * 80; return ((y & 3) << 13) + (y >> 2) * 90; }

/* Patterns repeat every 4 rows; a plain color is the same in all, and then a letter only sets or only clears bits. Both are drawn a column of bytes at a
   time: on an 8088 the short loop is worth more than the order. */
#define PLAIN(q) ((q)[0] == (q)[1] && (q)[0] == (q)[2])
#ifdef VID16
/* a column of h bytes from o, each the bits to keep and those to set */
static void edge(voff o, u16 h, u8 keep, const u8 *pat, u16 y) { register vptr p = VAT(o); u16 ovf = vovf, back = vback; u8 set = ~keep, v;
  if (PLAIN(pat)) { v = pat[0]; if (v == 0xFF) do { *p |= set; p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h); else if (!v) do { *p &= keep; p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h); else { set &= v; do { *p = (*p & keep) | set; p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h); } return; }
  do { v = pat[y & 3] & set; *p = (*p & keep) | v; y++; p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h); }
#ifdef __WATCOMC__
void rowsw_(vptr p, u16 v, u16 n);
#pragma aux rowsw_ = "shr cx, 1" "rep stosw" "adc cx, cx" "rep stosb" __parm [__es __di] [__ax] [__cx] __modify [__di __cx];
#else
#define rowsw_(p, v, n) VSET(p, (u8)(v), n)
#endif
static void middle(voff o, u16 h, u16 n, const u8 *pat, u16 y) { u16 ovf = vovf, back = vback, v = pat[0] * 257U; vptr p = VAT(o);
  if (PLAIN(pat)) do { rowsw_(p, v, n); p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h);
  else do { v = pat[y & 3] * 257U; rowsw_(p, v, n); y++; p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h); }
#ifdef __WATCOMC__
u8 _rotr8(u8 b, u8 n);
#pragma aux _rotr8 = "ror al, cl" __parm [__al] [__cl] __value [__al];
#else
#define _rotr8(b, n) ((u8)((b) >> (n) | (b) << (8 - (n))))
#endif
/* one byte column of a letter, bits ror'ed by sh: m says which of them belong here */
static void strip(voff o, const u8 VDATA *s, u8 st, u8 h, u8 sh, u8 m, const u8 *pat, u16 y) { register vptr p = VAT(o); u16 ovf = vovf, back = vback; u8 b, v = pat[0];
#define STRIP(op) if (st == 1 && !sh) do { b = *s++; if (b) { op; } p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h); else if (!sh) do { b = *s; if (b) { op; } s += st; p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h); \
    else do { b = *s; if (b) { b = _rotr8(b, sh) & m; op; } s += st; p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h);
  if (PLAIN(pat)) { if (v == 0xFF) { STRIP(*p |= b) } else if (!v) { STRIP(*p &= (u8)~b) } else { STRIP(*p = (*p & ~b) | (v & b)) } return; }
  do { b = *s; if (b) { if (sh) b = _rotr8(b, sh) & m; v = pat[y & 3]; *p = (*p & ~b) | (v & b); } y++; s += st; p += 0x2000; if ((u16)p >= ovf) p -= back; } while (--h); }
#endif
static void packed_fill(u16 xb, u16 y, u16 wb, u16 h, const u8 *pat) { voff o = rowat(y) + (xb >> 3); u8 l = 0xFF >> (xb & 7), r; u16 e = (xb & 7) + wb, n = e >> 3; r = (u8)~(0xFF >> (e & 7));
  if (!n) { l &= r; r = 0; }
#ifdef VID16
  if (!n) { edge(o, h, ~l, pat, y); return; } if (l != 0xFF) { edge(o, h, ~l, pat, y); o++; n--; } if (n) { if (n == 1) edge(o, h, 0, pat, y); else middle(o, h, n, pat, y); } if (r) edge(o + n, h, ~r, pat, y); }
#else
  { vptr p; u8 v; if (n) { if (l == 0xFF) l = 0; else n--; }
  do { v = pat[y & 3]; p = VAT(o); if (l) { VW(p, (VR(p) & ~l) | (v & l)); p++; } if (n) { VSET(p, v, n); p += n; } if (r) VW(p, (VR(p) & ~r) | (v & r)); y++; NEXTROW(o) } while (--h); } }
#endif
#define PUT(p, m) { u8 m_ = (m); if (m_) { if (v == 0xFF) VW(p, VR(p) | m_); else if (!v) VW(p, VR(p) & ~m_); else VW(p, (VR(p) & ~m_) | (v & m_)); } }
static void packed_glyph(u16 xb, u16 y, const u8 VDATA *s, u8 st, u8 h, const u8 *pat, u8 dbl) { voff o = rowat(y) + (xb >> 3); u8 sh = xb & 7, v, k, b; u16 t; vptr p;
#ifdef VID16
  if (!dbl) { u8 m = 0xFF >> sh; for (k = 0; k < st; k++, s++, o++) { strip(o, s, st, h, sh, m, pat, y); if (sh) strip(o + 1, s, st, h, sh, ~m, pat, y); } return; }
#endif
  do { v = pat[y & 3]; p = VAT(o); k = st;
    if (dbl) { do { b = *s++; if (b) { t = (u16)two[b >> 4] << 8 | two[b & 15]; if (sh) { u8 lo = (u8)((u8)t << (8 - sh)); t >>= sh; PUT(p, (u8)(t >> 8)) PUT(p + 1, (u8)t) PUT(p + 2, lo) } else { PUT(p, (u8)(t >> 8)) PUT(p + 1, (u8)t) } } p += 2; } while (--k); }
    else do { b = *s++; if (b) { t = ((u16)b << 8) >> sh; PUT(p, (u8)(t >> 8)) PUT(p + 1, (u8)t) } p++; } while (--k);
    y++; NEXTROW(o) } while (--h); }

#if defined(VID16) && defined(__WATCOMC__)
/* a kept square: 32 bits, or 28 of them from the start or from the middle of a byte */
void cell8_(vptr p, const u8 VDATA *b, u16 h, u16 ovf, u16 back);
#pragma aux cell8_ = "push ds" "mov ds, si" "mov si, ax" "L1:" "movsw" "movsw" "add di, 1FFCh" "cmp di, dx" "jb L2" "sub di, bx" "L2: loop L1" "pop ds" __parm [__es __di] [__ax __si] [__cx] [__dx] [__bx] __modify [__ax __cx __di __si];
void cell0_(vptr p, const u8 VDATA *b, u16 h, u16 ovf, u16 back);
#pragma aux cell0_ = "push ds" "mov ds, si" "mov si, ax" "L1:" "movsw" "movsb" "mov al, es:[di]" "and al, 0Fh" "or al, [si]" "inc si" "stosb" "add di, 1FFCh" "cmp di, dx" "jb L2" "sub di, bx" "L2: loop L1" "pop ds" __parm [__es __di] [__ax __si] [__cx] [__dx] [__bx] __modify [__ax __cx __di __si];
void cell4_(vptr p, const u8 VDATA *b, u16 h, u16 ovf, u16 back);
#pragma aux cell4_ = "push ds" "mov ds, si" "mov si, ax" "L1:" "mov al, es:[di]" "and al, 0F0h" "or al, [si]" "inc si" "stosb" "movsw" "movsb" "add di, 1FFCh" "cmp di, dx" "jb L2" "sub di, bx" "L2: loop L1" "pop ds" __parm [__es __di] [__ax __si] [__cx] [__dx] [__bx] __modify [__ax __cx __di __si];
/* (a far pointer in two plain registers comes low half first) */
/* a letter of one byte column that needs no shift, in a plain color: the panel's text on a CGA or Hercules */
void orcol_(vptr p, const u8 VDATA *s, u16 h, u16 ovf, u16 back);
#pragma aux orcol_ = "push ds" "mov ds, si" "mov si, ax" "L1: lodsb" "or es:[di], al" "add di, 2000h" "cmp di, dx" "jb L2" "sub di, bx" "L2: loop L1" "pop ds" __parm [__es __di] [__ax __si] [__cx] [__dx] [__bx] __modify [__ax __cx __di __si];
void andcol_(vptr p, const u8 VDATA *s, u16 h, u16 ovf, u16 back);
#pragma aux andcol_ = "push ds" "mov ds, si" "mov si, ax" "L1: lodsb" "not al" "and es:[di], al" "add di, 2000h" "cmp di, dx" "jb L2" "sub di, bx" "L2: loop L1" "pop ds" __parm [__es __di] [__ax __si] [__cx] [__dx] [__bx] __modify [__ax __cx __di __si];
#define TEXT86
#endif
/* four planes: the color waits in set/reset, the mask register says which of a byte's pixels take it; a read first (VXW) fills the latches with the others */
static void column(voff o, u16 h, u8 m) { vptr p = VAT(o); OUTB(0x3CF, m); do { VXW(p, 0); p += 80; } while (--h); }
static void plane_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { voff o = y * 80U + (x >> 3); u8 l = 0xFF >> (x & 7), r; u16 e = (x & 7) + w, n = e >> 3; r = (u8)~(0xFF >> (e & 7)); OUTW(0x3CE, (u16)c << 8); OUTB(0x3CE, 8);
  if (!n) { column(o, h, l & r); return; } if (l != 0xFF) { column(o, h, l); o++; n--; } if (n) { voff q = o; u16 i = h; OUTB(0x3CF, 0xFF); do { VSET(VAT(q), 0, n); q += 80; } while (--i); } if (r) column(o + n, h, r); }
static void plane_glyph(u16 x, u16 y, const u8 VDATA *s, u8 st, u8 h, u8 c) { voff o = y * 80U + (x >> 3); u8 sh = x & 7, k, b; u16 t; vptr p; OUTW(0x3CE, (u16)c << 8);
  if (vid.hasvga) { OUTW(0x3CE, 0xFF08); OUTW(0x3CE, 0x0305);           /* write mode 3, only on a VGA: the byte written is the mask, so no port is needed for each */
#define PUTM(p, m) { u8 m_ = (m); if (m_) { VXW(p, m_); } }
    do { p = VAT(o); k = st; do { b = *s++; if (b) { t = ((u16)b << 8) >> sh; PUTM(p, (u8)(t >> 8)) PUTM(p + 1, (u8)t) } p++; } while (--k); o += 80; } while (--h); OUTW(0x3CE, 0x0005); return; }
  OUTB(0x3CE, 8);
#define PUTB(p, m) { u8 m_ = (m); if (m_) { OUTB(0x3CF, m_); VXW(p, 0); } }
  do { p = VAT(o); k = st; do { b = *s++; if (b) { t = ((u16)b << 8) >> sh; PUTB(p, (u8)(t >> 8)) PUTB(p + 1, (u8)t) } p++; } while (--k); o += 80; } while (--h); }

#ifdef BACKBUF
#include <string.h>
static void byte_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { u8 *p = vid_ram + (u32)y * vid.l->w + x; g_mark(x, y, w, h); do { memset(p, c, w); p += vid.l->w; } while (--h); }
static void byte_glyph(u16 x, u16 y, const u8 *s, u8 st, u8 h, u8 c) { u8 *o = vid_ram + (u32)y * vid.l->w + x, *q, *p; u8 k, b; g_mark(x, y, st * 8, h); do { q = o; k = st; do { b = *s++; for (p = q; b; b <<= 1, p++) if (b & 0x80) *p = c; q += 8; } while (--k); o += vid.l->w; } while (--h); }
#elif defined BIGMODES
static void byte_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { u32 o = (u32)y * vpitch + x, fit, p; do { u32 q = o, n = w; while (n) { u32 k = n; p = vseek(q, &fit); if (k > fit) k = fit; VSET(p, c, k); q += k; n -= k; } o += vpitch; } while (--h); }
static void byte_glyph(u16 x, u16 y, const u8 *s, u8 st, u8 h, u8 c) { u32 o = (u32)y * vpitch + x, fit, p, q; u8 k, b, m; do { q = o; k = st; do { b = *s++; if (b) { p = vseek(q, &fit); if (fit >= 8) { do { if (b & 0x80) VW(p, c); p++; b <<= 1; } while (b); } else for (m = 0; m < 8; m++) if (b << m & 0x80) { p = vseek(q + m, &fit); VW(p, c); } } q += 8; } while (--k); o += vpitch; } while (--h); }
#endif

/* A square of the board kept as bytes, to be put back whole: x and w in bits; the first and last byte may be shared with the neighbors. Up to 4 bytes a row */
#ifdef VTAP
u8 vid_mute;
#define MUTE if (vid_mute) return;
#else
#define MUTE
#endif
void (*vid_touch)(void);
#define TOUCH if (vid_touch) (*vid_touch)();
void g_cell(u16 x, u16 y, u8 w, u8 h, u8 VDATA *b, u8 put) { u16 xb = x << (vfmt == FM_2), wb = w << (vfmt == FM_2); voff o = rowat(y) + (xb >> 3); u8 l = 0xFF >> (xb & 7), e, r, n, k; TOUCH wb += xb & 7; n = wb >> 3; e = wb & 7; r = e ? (u8)~(0xFF >> e) : 0; if (l != 0xFF) n--; VBEGIN();
#if defined(VID16) && defined(__WATCOMC__)
  if (put) { if (w == 32 && l == 0xFF) cell8_(VAT(o), b, h, vovf, vback); else if (l == 0xFF) cell0_(VAT(o), b, h, vovf, vback); else cell4_(VAT(o), b, h, vovf, vback); return; }        /* the layouts have these three only */
#endif
  do { vptr p = VAT(o); if (l != 0xFF) { if (put) VW(p, (VR(p) & ~l) | *b); else *b = VR(p) & l; b++; p++; } for (k = 0; k < n; k++, p++, b++) if (put) VW(p, *b); else *b = VR(p); if (r) { if (put) VW(p, (VR(p) & ~r) | *b); else *b = VR(p) & r; b++; } NEXTROW(o) } while (--h); }

void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { if (!w || !h) return; TOUCH
  if (vfmt < FM_4 && x >= vid.l->panx) { if (c == T_SEL) { selx = x; sely = y; selr = x + w; selb = y + h; c = 16 + T_SEL; } else { u8 i = ink(x, y, c); if (w > 8 && y < selb && y + h > sely && x < selr) { selr = 0; i = 16 + c; } c = i; } } else c = ink(x, y, c);
  TAPF(x, y, w, h, c); MUTE VBEGIN();
  switch (vfmt) { case FM_1: packed_fill(x, y, w, h, ipat[c]); break; case FM_2: packed_fill(x << 1, y, w << 1, h, ipat[c]); break; case FM_4: plane_fill(x, y, w, h, iidx[c]); break;
#ifdef BIGMODES
    case FM_8: byte_fill(x, y, w, h, iidx[c]);
#endif
  } }
void g_glyph(u16 x, u16 y, const u8 VDATA *rows, u8 w, u8 h, u8 c) { u8 st = (u8)((w + 7) >> 3); TOUCH c = ink(x, y, c); TAPG(x, y, rows, w, h, c); MUTE VBEGIN();
  switch (vfmt) { case FM_1: packed_glyph(x, y, rows, st, h, ipat[c], 0); break; case FM_2: packed_glyph(x << 1, y, rows, st, h, ipat[c], 1); break; case FM_4: plane_glyph(x, y, rows, st, h, iidx[c]); break;
#ifdef BIGMODES
    case FM_8: byte_glyph(x, y, rows, st, h, iidx[c]);
#endif
  } }
void g_bits(u16 x, u16 y, const u8 VDATA *rows, u8 h, u8 c) { g_glyph(x, y, rows, 8, h, c); }
void g_char(u16 x, u16 y, const Font VDATA *f, char ch, u8 c) { u8 i = (u8)(ch - f->first); if (i < f->n) g_glyph(x, y, f->bits + (u16)i * f->size, f->w, f->h, c); }
#ifdef TEXT86
/* is the whole line on one side of the panel's edge, and all on the selected line or all off it? */
static u8 one_ink(u16 x, u16 y, const char *s) { u16 e = x; for (; *s; s++) e += IS_PAIR(*s) ? vid.l->pair->w : 8; if (x < vid.l->panx) return e <= vid.l->panx; return !selr || y < sely || y >= selb || (x >= selx && e <= selr) || x >= selr; }
#endif
u16 g_text(u16 x, u16 y, const char *s, u8 c) { const Font VDATA *f = vid.l->text; u8 a = vid.l->adv; TOUCH
#if defined(TEXT86)
  if (vfmt == FM_1 && !(x & 7) && a == 8 && f->stride == 1 && one_ink(x, y, s)) { u8 k = ink(x, y, c), i, h = f->h, n = f->n, i0 = f->first, sz = f->size; const u8 VDATA *b = f->bits; if (PLAIN(ipat[k]) && (ipat[k][0] == 0 || ipat[k][0] == 0xFF)) { voff o = rowat(y) + (x >> 3); u16 ovf = vovf, back = vback; u8 on = ipat[k][0];
    for (; *s && !IS_PAIR(*s); s++, o++, x += 8) { i = (u8)(*s - i0); if (*s == ' ' || i >= n) continue; TAPG(x, y, b + i * sz, 8, h, k); if (on) orcol_(VAT(o), b + i * sz, h, ovf, back); else andcol_(VAT(o), b + i * sz, h, ovf, back); } } }
#endif
  for (; *s; s++) if (IS_PAIR(*s)) { g_char(x, y, vid.l->pair, *s, c); x += vid.l->pair->w; } else { if (*s != ' ') g_char(x, y, f, *s, c); x += a; } return x; }
u16 g_blocksize(u16 w, u16 h) { return vfmt == FM_4 ? (w >> 3) * h * 4 : (vfmt == FM_2 ? w >> 2 : w >> 3) * h; }
void g_block(u16 x, u16 y, u16 w, u16 h, u8 VDATA *b, u8 put) { u8 k; u16 i, n = vfmt == FM_2 ? w >> 2 : w >> 3; voff o; VBEGIN();
  if (vfmt == FM_4) { if (put) OUTW(0x3CE, 0x0001); OUTW(0x3CE, 0xFF08); for (k = 0; k < 4; k++) { vptr p; u16 r; if (put) OUTW(0x3C4, (u16)0x100 << k | 2); else OUTW(0x3CE, (u16)k << 8 | 4); o = y * 80U + (x >> 3); for (r = 0; r < h; r++, o += 80) for (p = VAT(o), i = 0; i < n; i++, p++, b++) if (put) VW(p, *b); else *b = VR(p); }
    if (put) { OUTW(0x3C4, 0x0F02); OUTW(0x3CE, 0x0F01); } return; }
  if (vfmt > FM_2) return; o = rowat(y) + (vfmt == FM_2 ? x >> 2 : x >> 3); do { vptr p = VAT(o); for (i = 0; i < n; i++, p++, b++) if (put) VW(p, *b); else *b = VR(p); NEXTROW(o) } while (--h); }
u8 g_get(u16 x, u16 y) { VBEGIN(); switch (vfmt) { case FM_1: return VR(VAT(rowat(y) + (x >> 3))) >> (7 - (x & 7)) & 1; case FM_2: return VR(VAT(rowat(y) + (x >> 2))) >> (6 - 2 * (x & 3)) & 3;
    case FM_4: { u8 k, v = 0; vptr p = VAT(y * 80U + (x >> 3)); for (k = 4; k--; ) { OUTW(0x3CE, (u16)k << 8 | 4); v = v << 1 | (VR(p) >> (7 - (x & 7)) & 1); } return v; }
#ifdef BIGMODES
#ifdef BACKBUF
    case FM_8: return vid_ram[(u32)y * vid.l->w + x];
#else
    case FM_8: { u32 fit; u32 p = vseek((u32)y * vpitch + x, &fit); return VR(p); }
#endif
#endif
  } return 0; }
#ifdef VTAP
u8 ink_pixel(u8 i, u16 x, u16 y) { if (vfmt == FM_1) return ipat[i][y & 3] >> (7 - (x & 7)) & 1; if (vfmt == FM_2) return ipat[i][y & 3] >> (6 - 2 * (x & 3)) & 3; return iidx[i]; }
#endif
