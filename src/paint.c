/* paint: draws and corrects pictures: the .pic files of the pic command (IVIEW, not packed), 2, 4 or 16 colours in a line, or 16 with two in 8 points.
   The picture stays in the video memory; below it a magnifier, the colours and a line of text. While a video segment is seen at 4000h
   nothing of the core (so no function of the compiler) may be called: MAP ... UNMAP. The other half is in paint2.c (another bank) */
#include "sh.h"
#ifndef HOST
#include "hal.h"
#include "mc.h"
#include "paint.h"
void hal_wait(void);
Pw *w;
/* ---- points, rows of points */
static void st_(u8 *p, u8 n, u8 f) { do *p++ = f; while (--n); }
static void hl(i16 y, i16 a, i16 b) {   /* the points a ... b of the row y get the colour */
  u8 f, i, j, k, l, m, z; u16 ad; u8 *p;
  if (a > b) { i16 x = a; a = b; b = x; }
  if (y < 0 || y >= (i16)w->ph || b < 0 || a >= (i16)w->pw) return;
  if (a < 0) a = 0; if (b >= (i16)w->pw) b = w->pw - 1;
  if ((u16)y < w->d0) w->d0 = y; if ((u16)y > w->d1) w->d1 = y;
  f = w->fb[w->col]; i = (u8)((u16)a >> w->sh); j = (u8)((u16)b >> w->sh); k = w->ms[(u8)a & w->pb]; l = w->me[(u8)b & w->pb]; ad = w->row[y] + i;
  if (i == j) { k &= l; l = k; }
  j -= i;
  if (!w->at) {
    MAP(ad); p = PT(ad); *p = *p & ~k | f & k;
    if (j) { p++; if (--j) { st_(p, j, f); p += j; } *p = *p & ~l | f & l; }
    UNMAP; return;
  }
  { u16 aa = w->ar[y] + i; u8 *q, c = w->col, v, ink, pap, p1 = P_1; p = PT(ad); q = PT(aa); z = 0; m = k;
    for (;;) {
      P_1 = SEG(aa); v = *q; ink = v & 15; pap = v >> 4; P_1 = SEG(ad); f = *p;
      if (pap == c) f &= ~m; else if (ink == c) f |= m; else if (!(~m & 0xFF & ~f)) { pap = c; f &= ~m; } else { ink = c; f |= m; }        /* (a third colour: the points of the ink change with it) */
      *p = f; P_1 = SEG(aa); *q = pap << 4 | ink;
      if (z == j) break;
      z++; p++; q++; m = z == j ? l : 255;
    }
    P_1 = p1;
  }
}
static u8 gp(i16 x, i16 y) {            /* the colour of a point */
  u16 ad = w->row[y] + ((u16)x >> w->sh); u8 b, m = w->mk[(u8)x & w->pb], c;
  { MAP(ad); b = *PT(ad); UNMAP; }
  if (w->at) { u16 aa = w->ar[y] + ((u16)x >> 3); { MAP(aa); c = *PT(aa); UNMAP; } return b & m ? c & 15 : c >> 4; }
  b &= m; for (c = 0; (w->fb[c] & m) != b; c++) ;
  return c;
}
static void xp(i16 x, i16 y) {          /* turns a point over */
  u16 ad; u8 m;
  if (x < 0 || y < 0 || x >= (i16)w->pw || y >= (i16)w->ph) return;
  ad = w->row[y] + ((u16)x >> w->sh); m = w->mk[(u8)x & w->pb];
  { MAP(ad); *PT(ad) ^= m; UNMAP; }
}
/* ---- shapes */
static void dab(i16 x, i16 y) {         /* the brush */
  u8 i, b = w->br, c = w->sh == 1 ? (b + 1) >> 1 : b, k;
  if (b == 1) { hl(y, x, x); return; }
  x -= c >> 1; y -= b >> 1;
  for (i = 0; i < b; i++) { k = b > 3 && (!i || i == b - 1) && c > 2; hl(y + i, x + k, x + c - 1 - k); }
}
static void line(i16 x, i16 y, i16 x1, i16 y1, u8 xo) { /* xo: only turned over */
  i16 dx = x1 - x, dy = y1 - y, e; i8 sx = 1, sy = 1; i16 n;
  if (dx < 0) { dx = -dx; sx = -1; } if (dy < 0) { dy = -dy; sy = -1; }
  if (!xo && !dy) { u8 i, b = w->br; if (b < 4) { for (i = 0; i < b; i++) hl(y - (b >> 1) + i, x, x1); } }
  n = dx > dy ? dx : dy; e = n >> 1;
  for (;;) {
    if (xo) xp(x, y); else dab(x, y);
    if (!n--) break;
    if (dx > dy) { x += sx; if ((e -= dy) < 0) { e += dx; y += sy; } } else { y += sy; if ((e -= dx) < 0) { e += dy; x += sx; } }
  }
}
static void box(i16 x, i16 y, i16 x1, i16 y1, u8 xo) { line(x, y, x1, y, xo); if (y1 != y) line(x, y1, x1, y1, xo); if (y1 > y + 1 || y1 < y - 1 || !xo) { i8 d = !xo ? 0 : y1 > y ? 1 : -1; line(x, y + d, x, y1 - d, xo); if (x1 != x) line(x1, y + d, x1, y1 - d, xo); } }
static void ell(i16 x, i16 y, i16 x1, i16 y1, u8 full) {        /* in this box */
  i16 a, b, k, c, o, mx, my, ex, ey; u32 aa, bb, r, t;
  if (x > x1) { k = x; x = x1; x1 = k; } if (y > y1) { k = y; y = y1; y1 = k; }
  a = x1 - x; b = y1 - y; if (!a || !b) { line(x, y, x1, y1, 0); return; }
  ex = a & 1; ey = b & 1; a >>= 1; b >>= 1; mx = x + a; my = y + b;     /* two middles when the size is even */
  aa = (u32)(2 * a + 1) * (2 * a + 1); bb = (u32)(2 * b + 1) * (2 * b + 1); 
  while (aa > 65535 || bb > 65535) { aa >>= 1; bb >>= 1; }
  r = aa * bb; c = a; o = a;
  for (k = 0; k <= b; k++) {
    t = r - (u32)(4 * k) * k * aa; while (c && (u32)c * c * 4 > t / bb) c--;       /* (4 c^2 bb + 4 k^2 aa <= aa bb) */
    if (full) { hl(my + ey + k, mx - c, mx + ex + c); hl(my - k, mx - c, mx + ex + c); }
    else { i16 j = o > c ? o - 1 : c; if (k == b) j = o > c ? o : c; if (j < c) j = c;
      for (; ; j--) { dab(mx + ex + j, my + ey + k); dab(mx - j, my + ey + k); dab(mx + ex + j, my - k); dab(mx - j, my - k); if (j <= c && !(k == b && j)) break; } }
    o = c; con_brk(); if (intr) return;
  }
}
/* ---- fill: rows of points of one colour */
static u8 of_, on_;                     /* the byte full of the old colour; of the new one */
static u8 skr(u8 *p, u8 n, u8 v) { u8 k = n; while (k && *p == v) { p++; k--; } return n - k; }         /* how many bytes are the same from here on, to the right and to the left */
static u8 skl(u8 *p, u8 n, u8 v) { u8 k = n; while (k && *p == v) { p--; k--; } return n - k; }
static u8 solid(u16 y, u8 i) {          /* 8 points with one colour: this colour, else 255 (at) */
  u16 ad = w->row[y] + i, aa = w->ar[y] + i; u8 b, v;
  { MAP(ad); b = *PT(ad); P_1 = SEG(aa); v = *PT(aa); UNMAP; }
  return !b || v >> 4 == (v & 15) ? v >> 4 : b == 255 ? v & 15 : 255;
}
static u16 rt(u16 y, u16 x, u8 eq_) {   /* from x to the right: the first point which has (eq_ 0) or has not the old colour; w->pw: none */
  u16 ad, n = w->pw; u8 b, k, sv = eq_ ? of_ : on_, i = (u8)x & w->pb, pb = w->pb, sh = w->sh, *p; u8 *mk = w->mk;
  if (w->at) {
    while (x < n) {
      if (!((u8)x & 7) && (k = solid(y, (u8)(x >> 3))) != 255 && (k == of_) == eq_) { x += 8; continue; }
      if ((gp(x, y) == of_) != eq_) break;
      x++;
    }
    return x < n ? x : n;
  }
  ad = w->row[y] + (x >> sh);
  { MAP(ad); p = PT(ad);
    while (x < n) {
      if (!i) { k = skr(p, (u8)((u16)(n - x) >> sh), sv); p += k; x += (u16)k << sh; if (x >= n) break; }
      b = *p++ ^ of_;
      do { if (((b & mk[i]) == 0) != eq_) goto out; x++; } while (++i <= pb);
      i = 0;
    }
out:
    UNMAP;
  }
  return x < n ? x : n;
}
static u16 lf(u16 y, u16 x) {           /* to the left, as long as it is the old colour */
  u16 ad; u8 b, k, i = (u8)x & w->pb, pb = w->pb, sh = w->sh, *p; u8 *mk = w->mk;
  if (w->at) {
    while (x) { if (!((u8)x & 7) && solid(y, (u8)((x >> 3) - 1)) == of_) { x -= 8; continue; } if (gp(x - 1, y) != of_) break; x--; }
    return x;
  }
  ad = w->row[y] + (x >> sh);
  { MAP(ad); p = PT(ad); b = *p ^ of_;
    while (x) {
      if (!i) { k = skl(p - 1, (u8)(x >> sh), of_); p -= k; x -= (u16)k << sh; if (!x) break; b = *--p ^ of_; i = pb + 1; }
      i--; if (b & mk[i]) break; x--;
    }
    UNMAP;
  }
  return x;
}
static u8 fill(void) {                  /* 1: not everywhere */
  typedef struct { u16 x; u8 y; } Sd; Sd *sd; u16 n = 0, a, b, e, x, y, k; u8 c = gp(w->cx, w->cy), r = 0; i8 d;
  if (c == w->col) return 0;
  of_ = w->at ? c : w->fb[c]; on_ = w->fb[w->col]; sd = xm(NS * sizeof(Sd)); sd[n].x = w->cx; sd[n++].y = (u8)w->cy;
  while (n) {
    x = sd[--n].x; y = sd[n].y; con_brk(); if (intr) { r = 1; break; }
    if (gp(x, y) != c) continue;
    a = lf(y, x); b = rt(y, x, 1); hl(y, a, b - 1);
    for (d = -1; d < 2; d += 2) {
      e = y + d; if (e >= w->ph) continue;
      for (k = a; k < b; ) {
        k = rt(e, k, 0); if (k >= b) break;
        if (n < NS) { sd[n].x = k; sd[n++].y = (u8)e; } else r = 1;
        k = rt(e, k, 1);
      }
    }
  }
  xf(sd); return r;
}
/* ---- undo: the picture before the last change is in ordinary memory */
static void urow(u16 y, u8 k) {         /* 0: the picture there, 1: changes places */
  u8 r = w->rb, h = w->at ? r << 1 : r, per = w->hh; u8 sg = w->us[y >= per]; u16 o = (y >= per ? y - per : y) * h; u8 *t = w->t;
  far_rd(SEG(w->row[y]), w->row[y] & 0x3FFF, t, r); if (w->at) far_rd(SEG(w->ar[y]), w->ar[y] & 0x3FFF, t + r, r);
  if (k) {
    u8 *u = w->q; far_rd(sg, o, u, h);
    far_wr(SEG(w->row[y]), w->row[y] & 0x3FFF, u, r); if (w->at) far_wr(SEG(w->ar[y]), w->ar[y] & 0x3FFF, u + r, r);
  }
  far_wr(sg, o, t, h);
}
static void begin(void) {               /* a change begins: what the last one did is kept from now on */
  u16 y;
  if (w->un && w->d0 <= w->d1) for (y = w->d0; y <= w->d1; y++) urow(y, 0);
  w->d0 = 0xFFFF; w->d1 = 0; w->chg = 1;
}
static void undo(void) { u16 y; if (w->un && w->d0 <= w->d1) for (y = w->d0; y <= w->d1; y++) urow(y, 1); w->mn = 0; }
/* ---- the bars below */
static void lcol(u16 y, u8 *t) { u16 a = w->tab + (y << 4); far_rd(w->v0, a, t, 16); }  /* a line of the table */
static void mag(void) {                 /* one row of the magnifier: w->mn */
  u8 k = w->mn, r = w->rb, i, *d, *s, mk, pb = w->pb, z = 2 * BW, b; i16 y, x, n; u8 *f;
  if (k >= w->mr) return;
  w->mn++; y = (i16)w->cy - (w->mr >> 1) + k; n = w->sh == 1 ? BW : 2 * BW; x = (i16)w->cx - (n >> 1); d = w->q; memset(d, 0, 2 * BW + 2);
  if (y >= 0 && y < (i16)w->ph) {
    u8 *t = w->t; u8 g[16];
    lcol(y, g); far_wr(w->v0, w->mtab + ((u16)k << 4) + 8, g + 8, 8);
    far_rd(SEG(w->row[y]), w->row[y] & 0x3FFF, t, r); t[r] = 0;
    if (w->at) {
      u8 *at_ = t + r; far_rd(SEG(w->ar[y]), w->ar[y] & 0x3FFF, at_, r); s = t;
      for (i = 0; i < z; i++, x++) {
        b = 0; if (x >= 0 && x < (i16)w->pw) { mk = (u8)((u16)x >> 3); b = at_[mk]; b = t[mk] & w->mk[(u8)x & 7] ? b & 15 : b >> 4; }
        if (i & 1) d[i >> 1] |= b << 4; else d[i >> 1] = b;
      }
      if (k == w->mr >> 1 && w->bl & 8) d[BW >> 1] ^= 7;
      far_wr(w->v0, w->mbuf + (u16)k * BW, d, BW); return;
    }
    f = w->fb; s = t; 
    for (i = 0; i < (u8)n; i++, x++) if (x >= 0 && x < (i16)w->pw) {
      s = t + ((u16)x >> w->sh); mk = w->mk[(u8)x & pb]; b = *s & mk;
      if (w->sh == 1) { if (mk != 0xAA) b <<= 1; b |= b >> 1; *d++ = b; *d++ = b; }
      else if (w->sh == 2) { u8 q = (u8)x & 3; b <<= q; b |= b >> 1; *d++ = b | b >> 2; }
      else *d++ = b ? 255 : 0;
    } else { d++; if (w->sh == 1) d++; }
    d = w->q; if (k == w->mr >> 1 && w->bl & 8) { d[BW] ^= 255; if (w->sh == 1) d[BW + 1] ^= 255; }
    (void)f;
  } else if (w->at) { far_wr(w->v0, w->mbuf + (u16)k * BW, d, BW); return; }
  far_wr(w->v0, w->mbuf + (u16)k * (2 * BW), d, 2 * BW);
}
static void text(u16 a, cc *s) {        /* 46 characters, 9 lines */
  u8 i, n, l, *t = w->t, *f = w->fn; cc *q;
  for (l = 0; l < BW && s[l]; l++) ;
  memset(t + l, 0, BW - l);
  for (i = 0; i < 9; i++, f += 96, a += BW) { for (q = s, n = 0; n < l; n++) t[n] = f[(u8)(*q++ - 32)] & 0x7E; far_wr(w->v0, a, t, BW); }
}
static void swat(void) {                /* the colours of the line where the cursor is, and which one is used */
  u8 g[16], *t = w->t, i, n = w->at || w->np == 0 ? 16 : w->comp; 
  lcol(w->cy, g); far_wr(w->v0, w->stab + 8, g + 8, 8);
  memset(t, 0, 2 * BW); for (i = 0; i < n; i++) if (w->at) { t[i * 2] = t[i * 2 + 1] = i << 4 | i; if (i * 2 + 2 < BW) t[i * 2 + 1] &= 0xFF; } else memset(t + (i << 2), w->fb[i], 4);
  far_wr(w->v0, w->sbuf, t, w->at ? BW : 2 * BW);
  memset(t, 0, BW); t[w->col * 2] = 0x7F; t[w->col * 2 + 1] = 0xFE; far_wr(w->v0, w->kbuf, t, BW);
}
static char *num(char *p, u16 v) { ltoa10(v, p); return p + strlen(p); }
static cc *const tn[] = { "Draw", "Line", "Rectangle", "Full rectangle", "Circle", "Full circle", "Cut out", "Put down", "Spray" };
static void stat(cc *m) {               /* the line of text: a message, or what is going on */
  char *p = w->s;
  if (!m) {
    strcpy(p, tn[w->tool]); p += strlen(p); if (w->anch) { *p++ = '*'; }
    while (p < w->s + 16) *p++ = ' ';
    p = num(p, w->cx); *p++ = ','; p = num(p, w->cy); while (p < w->s + 25) *p++ = ' ';
    strcpy(p, "brush "); p = num(p + 6, w->br); strcpy(p, "  colour "); p = num(p + 9, w->col); if (w->chg) strcpy(p, " +"); m = w->s;
  }
  text(w->txt, m);
}
/* ---- the cursor, what is not drawn yet */
static void cur(void) {
  u8 i, a = w->sh == 1 ? 2 : 3, b = w->sh == 1 ? 4 : 7; i16 x = w->cx, y = w->cy;
  for (i = a; i < b; i++) { xp(x - i, y); xp(x + i, y); } for (i = 3; i < 7; i++) { xp(x, y - i); xp(x, y + i); }
}
static void prev_(void) {
  if (w->tool == T_PUT) { if (w->bn) box(w->cx, w->cy, w->cx + w->bw - 1, w->cy + w->bh - 1, 1); }
  else if (w->anch) { if (w->tool == T_LINE) line(w->ax, w->ay, w->cx, w->cy, 1); else if (w->ax != w->cx || w->ay != w->cy) box(w->ax, w->ay, w->cx, w->cy, 1); }
}
static void hide(void) { if (w->pre) { prev_(); cur(); w->pre = 0; } }
static void show(void) { if (!w->pre) { cur(); prev_(); w->pre = 1; } }
static i16 wkey(void) { i16 c; do { hal_wait(); con_brk(); if (intr) { intr = 0; return 27; } c = con_poll(); } while (c < 0); return c; }
/* ---- a line of text is asked for. 1: ESC */
static u8 ask(cc *q, char *b, u8 max) {
  u8 n = strlen(b), l = strlen(q); i16 c;
  for (;;) {
    strcpy(w->s, q); { u8 k = n > BW - 2 - l ? n - (BW - 2 - l) : 0; b[n] = 0; strcpy(w->s + l, b + k); strcat(w->s, "_"); } stat(w->s);
    c = wkey();
    if (c == 13) return 0; if (c == 27) return 1;
    if (c == 0xA4 || c == 8) { if (n) n--; } else if (c >= 32 && c < 127 && n < max) b[n++] = (char)c;
  }
}
static u8 keyrow(u8 r) { u8 b5, v; far_rd(0xFF, 0x3FFF, &b5, 1); v = kb_row((b5 & 0xF0) | r); kb_row(b5); return ~v; }
static u8 yes(cc *q) { i16 c; stat(q); do c = lo((u8)wkey()); while (c != 'y' && c != 'i' && c != 'n' && c != 27); return c == 27 ? 2 : c != 'n'; }
extern volatile u8 icnt; void isr(void);
static void clk(u16 a) { __asm__("di"); far_wr(0xFF, 0x3FED, &a, 2); __asm__("ei"); }       /* icnt counts the 50ths of a second, or not (while there is work with files) */
static cc *save(void) { cc *m; clk(0); m = p_save(); clk((u16)isr); return m; }
/* for paint2.c */
void BANKED(p_hls)(u8 n) { i16 *p = (i16 *)w->q; u8 o = w->col; for (; n; n--, p += 3) { w->col = (u8)p[0] & 15; hl(p[0] >> 4, p[1], p[2]); } w->col = o; }
void BANKED(p_stat)(cc *m) { stat(m); }
void BANKED(p_swat)(void) { swat(); }
void BANKED(p_text)(u16 a, cc *s) { text(a, s); }
u8 BANKED(p_ask)(cc *q, char *b, u8 max) { return ask(q, b, max); }
void BANKED(p_keep)(void) { u16 y; for (y = 0; y < w->ph; y++) urow(y, 0); }
/* The first step of an arrow and SPACE come from the queue of the keyboard (nothing is lost while something slow is drawn, and the order is right),
   the rest, while they are held down, from the matrix: then the repeated codes are thrown away */
static void loop(void) {
  u8 el, tm = icnt, hc = 0, hs = 0, ig = 0, sp, ps, r7, r, st = 1, sw = 1, hold = 0, dr = 0, step, i; i16 c, dx, dy, x, y; cc *m; u16 rnd = 1;
  show();
  for (;;) {
    hal_wait(); el = icnt - tm; tm += el; if (el > 6) el = 6; if (!el) el = 1; w->bl++;
    r7 = keyrow(7); r = keyrow(8); sp = (r & 0x40) != 0 || (r7 & 0x40) != 0; step = (r & 0x20) || (keyrow(0) & 0x80) ? 8 : 1;
    dx = (r7 & 4 ? 1 : 0) - (r7 & 0x20 ? 1 : 0); dy = (r7 & 2 ? 1 : 0) - (r7 & 8 ? 1 : 0);
    if (ig) ig--;
    if (dx || dy) { hc += el; if (hc > 200) hc = 200; } else { if (hc > 11) ig = 3; hc = 0; }
    if (sp) { hs += el; if (hs > 200) hs = 200; } else { if (hs > 11) ig = 3; hs = 0; }
    con_brk(); ps = 0;
    if (intr) { intr = 0; c = 27; }
    else for (;;) {
      c = con_poll();
      if (c == ' ') { if (hs > 11 || ig) continue; ps = 1; c = -1; }
      else if (c >= 0xB0 && c < 0xC0 && (hc > 11 || ig)) continue;
      break;
    }
    if (c >= 0xB0 && c < 0xC0) { step = (u8)c & 3 ? 8 : 1; dx = dy = 0; i = (u8)c >> 2 & 3; if (i == 0) dy = -1; else if (i == 1) dy = 1; else dx = i == 2 ? -1 : 1; c = -1; goto go; }
    if (hc > 11 && (step == 1 || el > 2 || !(w->bl & 1))) {
      if (step == 1) { if (hc > 90) step = 3; else if (hc > 45) step = 2; step *= el; }
go:   hide(); x = w->cx + dx * step; y = w->cy + dy * step; if (x < 0) x = 0; if (y < 0) y = 0; if (x >= (i16)w->pw) x = w->pw - 1; if (y >= (i16)w->ph) y = w->ph - 1;
      if (dr && w->tool == T_DRAW) line(w->cx, w->cy, x, y, 0);
      if (y != (i16)w->cy) sw = 1; w->cx = x; w->cy = y; show(); w->mn = 0; st = 1;
    }
    if (ps) {                           /* SPACE goes down */
      hide(); hold = 0; st = 1; m = 0;
      if (w->tool == T_DRAW) { begin(); dab(w->cx, w->cy); dr = 1; }
      else if (w->tool == T_SPRAY) { begin(); dr = 1; }
      else if (w->tool == T_PUT) { if (w->bn) { begin(); p_putb(); } }
      else if (!w->anch) { w->ax = w->cx; w->ay = w->cy; w->anch = 1; }
      else {
        w->anch = 0;
        if (w->tool == T_CUT) { m = p_cut(); if (!m) w->tool = T_PUT; }
        else {
          begin();
          if (w->tool == T_LINE) line(w->ax, w->ay, w->cx, w->cy, 0);
          else if (w->tool == T_BOX) box(w->ax, w->ay, w->cx, w->cy, 0);
          else if (w->tool == T_FBOX) { i16 a = w->ay, b = w->cy; if (a > b) { a = b; b = w->ay; } for (; a <= b; a++) hl(a, w->ax, w->cx); }
          else ell(w->ax, w->ay, w->cx, w->cy, w->tool == T_FELL);
          if (w->tool == T_LINE) { w->ax = w->cx; w->ay = w->cy; w->anch = 1; }          /* (the next one goes on from here) */
        }
      }
      show(); w->mn = 0; if (m) { stat(m); hold = 120; }
    } else if (!sp) dr = 0;
    if (dr && w->tool == T_SPRAY) {
      hide(); r = w->br + 3; for (i = 0; i < 3; i++) { rnd ^= rnd << 7; rnd ^= rnd >> 9; rnd ^= rnd << 8; x = (i16)((u8)rnd % (2 * r + 1)) - r; y = (i16)((u8)(rnd >> 8) % (2 * r + 1)) - r; if (x * x + y * y <= (i16)r * r) { if (w->sh == 1) x >>= 1; hl(w->cy + y, w->cx + x, w->cx + x); } }
      show(); w->mn = 0;
    }
    if (c >= 0) {
      hold = 0; st = 1; m = 0; i = 255;
      if (c == 27) {
        if (w->anch) { hide(); w->anch = 0; show(); continue; }
        if (!w->chg) return;
        r = yes("Save the picture? (Y/N, ESC: goes on)"); if (!r) return; if (r == 1) { hide(); m = save(); if (!w->chg) return; show(); }
      }
      else switch (c) {
      case 'd': i = T_DRAW; break; case 'l': i = T_LINE; break; case 'r': i = T_BOX; break; case 'R': i = T_FBOX; break; case 'c': i = T_ELL; break; case 'C': i = T_FELL; break;
      case 'g': case 'G': i = T_CUT; break; case 'v': case 'V': if (w->bn) i = T_PUT; else m = "Nothing was cut out yet (G)"; break; case 's': case 'S': i = T_SPRAY; break;
      case ',': case '<': w->col = w->col ? w->col - 1 : w->comp - 1; sw = 1; break;
      case '.': case '>': if (++w->col >= w->comp) w->col = 0; sw = 1; break;
      case 'i': case 'I': hide(); w->col = gp(w->cx, w->cy); show(); sw = 1; break;
      case 'k': case 'K': p_mix(c == 'K'); sw = 1; w->mn = 0; break;
      case 'f': case 'F': hide(); begin(); stat("Filling... (STOP ends it)"); if (fill()) m = "It is not full everywhere: F again"; intr = 0; show(); w->mn = 0; break;
      case 'u': case 'U': if (!w->un) m = "Not enough memory for undo"; else { hide(); undo(); show(); sw = 1; } break;
      case 'n': case 'N': if (yes("Clear the whole picture? (Y/N)") == 1) { hide(); begin(); for (y = 0; y < (i16)w->ph; y++) hl(y, 0, w->pw - 1); show(); w->mn = 0; } break;
      case 't': case 'T': w->ed[0] = 0; { char *b = xm(42); b[0] = 0; if (!ask("Text: ", b, 40) && *b) { hide(); begin(); p_letters(b); show(); w->mn = 0; } xf(b); } break;
      case 'x': case 'X': case 'y': case 'Y': if (w->bn) { p_flip((c | 32) == 'y'); m = "Turned over"; } break;
      case 'o': case 'O': w->hole = !w->hole; m = w->hole ? "The colour 0 of what is cut out is a hole" : "Everything that is cut out is put down"; break;
      case 0xF1: p_help(); break;
      case 0xF3: w->file[0] = 0;
      case 0xF2: hide(); m = save(); show(); break;
      default: if (c >= '1' && c <= '8') w->br = (u8)c - '0';
      }
      if (i != 255) { hide(); w->anch = 0; w->tool = i; show(); }
      if (m) { stat(m); hold = 120; }
    }
    if (hold) { hold--; if (!hold) st = 1; }
    else if (st && !(w->bl & 3)) { stat(0); st = 0; }
    if (sw && !(w->bl & 1)) { swat(); sw = 0; }
    if (w->mn < w->mr) { mag(); if (!dx && !dy) mag(); }
    else if (w->mr && !(w->bl & 7)) { w->mn = w->mr >> 1; mag(); w->mn = w->mr; }
  }
}
void BANKED(p_loop)(void) { clk((u16)isr); loop(); clk(0); }
#endif
