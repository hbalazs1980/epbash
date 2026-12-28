/* saver: pictures while nobody uses the machine: a big clock, stars, snow, lines, a clock with hands, falling letters.
   46 bytes = 368 pixels wide, 240 lines, two colours, but every line has its own ones (a table line for each).
   While the video segment is seen at 4000h nothing of the core (so no function of the compiler) may be called */
#include "sh.h"
#define NS 6
static cc *const nms[NS] = { "clock", "stars", "snow", "lines", "analog", "letters" };
#ifdef HOST
static void show(u8 k) { outln(nms[k]); }
void saver(cc *v) { (void)v; }
#else
#include "hal.h"
#include "vid.h"
#define W 46
#define H 240
#define BM 0x1100                       /* the picture; the line table is before it */
#define NSTAR 44
#define NFL 60
#define TR 5                            /* the lines: how many old ones are seen */
typedef struct { i16 x, y, vx, vy; u16 oa; u8 om; } Star;
typedef struct { u16 x; u8 y, on; } Flake;
typedef struct { u16 x; u8 y; } Pt;
typedef struct { u8 y, len, sp, t; } Col;
typedef struct {
  u16 rnd; u8 nb, t[6], ph, sec; u16 fr;
  u16 row[H]; struct { u16 a; u8 m; } b[140];
  union {
    Star st[NSTAR]; Flake fl[NFL]; Col co[W];
    struct { Pt p[TR][4]; i8 vx[4], vy[4]; u8 k, full; } ln;
    struct { u16 x[3]; u8 y[3]; } an;
  } u;
} Sv;
static __at (0xBA00) Sv sv;             /* behind the code (tools/link.py keeps the room) */
__sfr __at (0xB1) P_1; __sfr __at (0xB4) P_4;
#define MAP u8 p1 = P_1; P_1 = vs[0]
#define UNMAP P_1 = p1
static u16 rnd(void) { u16 r = sv.rnd; r ^= r << 7; r ^= r >> 9; r ^= r << 8; return sv.rnd = r; }
static u8 rgb(u8 r, u8 g, u8 b) {
  return (r & 4) >> 2 | (r & 2) << 2 | (r & 1) << 6 | (g & 4) >> 1 | (g & 2) << 3 | (g & 1) << 7 | (b & 2) << 1 | (b & 1) << 5;
}
static u8 wheel(u8 h) {                 /* the colours of the rainbow, 0 ... 191 */
  u8 f = (h & 31) >> 2, g = 7 - f;
  while (h >= 192) h -= 192;
  switch (h >> 5) { case 0: return rgb(7, f, 0); case 1: return rgb(g, 7, 0); case 2: return rgb(0, 7, f >> 1); case 3: return rgb(0, g, 3); case 4: return rgb(f, 0, 3); }
  return rgb(7, 0, g >> 1);
}
static void flush_(void) {              /* the points turn over */
  u8 n = sv.nb, *q = (u8 *)sv.b, m; u8 *a;
  if (!n) return;
  { MAP; do { a = (u8 *)(*(u16 *)q | 0x4000); m = q[2]; *a ^= m; q += 3; } while (--n); UNMAP; }
  sv.nb = 0;
}
static const u8 bt[8] = { 128, 64, 32, 16, 8, 4, 2, 1 };
static void pt(u16 x, u8 y) {
  if (x >= W * 8 || y >= H) return;
  { u16 a = sv.row[y] + (x >> 3); u8 n = sv.nb; sv.b[n].a = a; sv.b[n].m = bt[(u8)x & 7]; if (++n == 140) { sv.nb = n; flush_(); } else sv.nb = n; }
}
static u8 rd(u16 a) { u8 r; MAP; r = *(u8 *)(a | 0x4000); UNMAP; return r; }
static void line(u16 x0, u8 y0, u16 x1, u8 y1) {
  i16 dx, dy, e; u16 x, m; u8 y, n, d;
  if (x0 > x1) { x = x0; x0 = x1; x1 = x; y = y0; y0 = y1; y1 = y; }
  dx = x1 - x0; d = y1 > y0; n = d ? y1 - y0 : y0 - y1; dy = n;
  if (dx >= dy) { e = dx >> 1; for (m = dx + 1; m; m--) { pt(x0++, y0); if ((e -= dy) < 0) { e += dx; if (d) y0++; else y0--; } } }
  else { e = dy >> 1; for (m = dy + 1; m; m--) { pt(x0, y0); if (d) y0++; else y0--; if ((e -= dx) < 0) { e += dy; x0++; } } }
}
static void cls(void) { u16 a; u8 *z = xm(256); memset(z, 0, 256); for (a = BM; a < 0x3C40; a += 256) far_wr(vs[0], a, z, a > 0x3B40 ? 0x3C40 - a : 256); xf(z); }
/* the table: 240 lines; the colour of the line y is col(y) */
static void one(u16 a, u8 l, u8 r, u8 bg, u8 c) {
  memset(lp, 0, 16); lp[0] = 255; lp[1] = 0x1E; lp[2] = l; lp[3] = r; *(u16 *)(lp + 4) = (u16)(vs[0] & 3) << 14 | a; lp[8] = bg; lp[9] = c; lput();
}
static u8 colr(u8 k, u8 y) {
  u8 d;
  switch (k) {
  case 1: d = y > 120 ? y - 120 : 120 - y; d >>= 4; return rgb(d + 1 > 7 ? 7 : d + 1, d + 1 > 7 ? 7 : d + 1, 3);      /* darker in the middle */
  case 2: return y > 200 ? rgb(7, 7, 3) : rgb(5 + (y >> 7), 6 + (y >> 7), 3);
  case 5: return rgb(0, 3 + (y & 7 ? 4 : 0), y & 2 ? 0 : 1);
  }
  return wheel(y * 3 / 4 + sv.ph);
}
static u16 tab;                         /* where the lines begin in the table */
static void table(u8 k) {
  u8 y; la = 0; sync(H, 0); tab = la;
  for (y = 0; y < H; y++) one(sv.row[y], 8, 54, k == 2 ? rgb(0, (u8)(y >> 1) + (y & 1 ? 16 : 0) >> 5, (y & 1 ? y + 14 : y) > 130 ? 2 : 1) : 0, colr(k, y));
  lptend(hal_exosvar(0, 28, 0) >> 3, 0);
}
static void cyc(void) {                 /* the rainbow moves on */
  u8 i, *q = (u8 *)sv.b; u8 *a;
  if (++sv.ph == 192) sv.ph = 0;
  flush_(); for (i = 0; i < 240; i++) q[i] = colr(0, i);
  { MAP; a = (u8 *)((tab + 9) | 0x4000); for (i = 240; i; i--) { *a = *q++; a += 16; } UNMAP; }
}
/* ---- big digits: 5 bytes, 64 lines */
static const u8 sg[10] = { 0x77, 0x24, 0x5D, 0x6D, 0x2E, 0x6B, 0x7B, 0x25, 0x7F, 0x6F };       /* bits: top, upper left, upper right, middle, lower left, lower right, bottom */
static void digit(u16 a, u8 d) {        /* 10: two points, 11: empty */
  u8 b[5], y, s = d < 10 ? sg[d] : 0;
  for (y = 0; y < 64; y++, a += W) {
    memset(b, 0, 5);
    if (d == 10) { if ((y > 15 && y < 24) || (y > 39 && y < 48)) b[0] = 0x7E; far_wr(vs[0], a, b, 1); continue; }
    if (y < 8 || (u8)(y - 28) < 8 || y > 55) {
      if (s & (y < 8 ? 1 : y < 40 ? 8 : 64)) { u8 e = y & 7; if (y > 27 && y < 36) e = y - 28; b[1] = b[2] = b[3] = 255; b[0] = e == 0 || e == 7 ? 0x0F : 0x1F; b[4] = e == 0 || e == 7 ? 0xF0 : 0xF8; }
      if (y > 6 && y < 57) { if (y < 32 ? s & 2 : s & 16) b[0] |= 0xF0; if (y < 32 ? s & 4 : s & 32) b[4] |= 0x0F; }
    } else {
      if (y < 32 ? s & 2 : s & 16) b[0] = 0xFC;
      if (y < 32 ? s & 4 : s & 32) b[4] = 0x3F;
    }
    far_wr(vs[0], a, b, 5);
  }
}
static u8 now_(void) {                  /* 1: a new second */
  u8 o = sv.sec, t[6];                  /* (sv is away while another bank works) */
  hal_time(t); memcpy(sv.t, t, 6); sv.sec = sv.t[0]; return o != sv.sec;
}
static void text(u16 a, cc *s) {        /* 9 lines, a byte for each character */
  u8 i, b[9]; u16 q;
  for (; *s; s++, a++) { fontc((u8)*s, b); for (i = 0, q = a; i < 9; i++, q += W) far_wr(vs[0], q, b + i, 1); }
}
static void date(u16 a) {
  Sb b; char *t, *f = sdup("%Y-%m-%d"); sb_init(&b); date_text(f, &b, 0, 0xFFFF); xf(f); t = sb_done(&b); text(a, t); xf(t);
}
static u8 wake(void) { con_brk(); if (keysw || intr || con_poll() >= 0) { while (keysw) con_poll(); intr = 0; return 1; } return 0; }
/* ---- the clock: its lines come after an empty piece of the table, the height of that moves it */
#define CH 90
static void clock(void) {
  u8 i, x = 3, y = 70, d = 1, dx = 1, c[6], n; u16 a, up_, dn_;
  static const u8 px[6] = { 0, 6, 14, 20, 28, 34 };
  memset(c, 255, 6);
  la = 0; sync(H, 0); up_ = la; lpb(y, 0x12, 63, 0); tab = la;
  for (i = 0; i < CH; i++) if (i < 64) one(BM + i * W, 8 + x, 8 + x + 39, 0, wheel(i * 2)); else if (i < 72) lpb(1, 0x12, 63, 0); else one(BM + (70 + (i - 72) / 2) * W, 8 + x, 8 + x + 39, 0, rgb(4, 5, 3));
  dn_ = la; lpb(H - CH - y, 0x12, 63, 0);
  digit(BM + 12 * 1, 10); digit(BM + 26, 10); date(BM + 70 * W + 14);
  lptend(hal_exosvar(0, 28, 0) >> 3, 0);
  for (;;) {
    if (wake()) return;
    if (now_()) {
      u8 k[6]; k[0] = sv.t[2] / 10; k[1] = sv.t[2] % 10; k[2] = sv.t[1] / 10; k[3] = sv.t[1] % 10; k[4] = sv.t[0] / 10; k[5] = sv.t[0] % 10;
      for (i = 0; i < 6; i++) if (k[i] != c[i]) { if (i == 3) date(BM + 70 * W + 14); digit(BM + px[i], c[i] = k[i]); }
      if (sv.t[0] & 1) { x += dx; if (x == 0 || x == 7) dx = -dx; }
      n = 8 + x;
      { u8 *q; MAP; q = (u8 *)((tab + 2) | 0x4000); for (i = CH; i; i--) { if (q[-1] == 0x1E) { q[0] = n; q[1] = n + 39; } q += 16; } UNMAP; }
    }
    hal_wait(); hal_wait();
    y += d; if (y < 3 || y > H - CH - 3) d = -d;
    /* the two heights belong together: changed in the middle of a picture they make one of 311 or 313 lines, and a monitor may lose it.
       Bit 4 of the port B4h changes at both ends of the block 92h of the table, before the synchron signal: that is the moment */
    { u8 o; MAP; __asm__("di"); o = P_4 & 16; while ((P_4 & 16) == o) ; *(u8 *)(up_ | 0x4000) = -y; *(u8 *)(dn_ | 0x4000) = y - (H - CH); __asm__("ei"); UNMAP; }
  }
}
/* ---- a flight between the stars */
static void newst(Star *s) {
  u8 a;
  s->vx = (i16)(rnd() & 255) - 128; s->vy = (i16)(rnd() & 127) - 64; if (!s->vx && !s->vy) s->vx = 60;
  a = 4 + ((u8)rnd() & 31); s->x = 184 * 32 + s->vx * a / 4; s->y = 120 * 32 + s->vy * a / 4;
}
static void stars(void) {
  u8 i, m; Star *s; u16 x, y, a;
  for (i = 0, s = sv.u.st; i < NSTAR; i++, s++) { newst(s); s->om = 0; }
  table(1);
  while (!wake()) {
    hal_wait();
    for (i = 0, s = sv.u.st; i < NSTAR; i++, s++) {
      s->x += s->vx >> 2; s->y += s->vy >> 2; s->vx += s->vx >> 5; s->vy += s->vy >> 5;
      if (s->x < 0 || s->y < 0) newst(s);
      x = (u16)s->x >> 5; y = (u16)s->y >> 5;
      if (x >= W * 8 || y >= H - 1) { newst(s); x = (u16)s->x >> 5; y = (u16)s->y >> 5; }
      a = sv.row[y] + (x >> 3); m = bt[(u8)x & 7];
      if (s->vx > 260 || s->vx < -260 || s->vy > 200 || s->vy < -200) m |= m >> 1;
      if (a == s->oa && m == s->om) continue;
      { u8 n = sv.nb; sv.b[n].a = s->oa; sv.b[n].m = s->om; n++; sv.b[n].a = a; sv.b[n].m = m; sv.nb = n + 1; } s->oa = a; s->om = m;
    }
    flush_();
  }
}
/* ---- snow on the time */
static void snowt(void) { u8 i; static const u8 px[5] = { 9, 15, 22, 25, 31 }; u8 k[5]; k[0] = sv.t[2] / 10; k[1] = sv.t[2] % 10; k[2] = 10; k[3] = sv.t[1] / 10; k[4] = sv.t[1] % 10; for (i = 0; i < 5; i++) digit(BM + 90 * W + px[i], k[i]); }
static u8 free_(u16 x, u8 y) { return x < W * 8 && y < H && !(rd(sv.row[y] + (x >> 3)) & bt[(u8)x & 7]); }
static void snow(void) {
  u8 i, mi; Flake *f; u16 n = 0; u16 x;
  for (i = 0, f = sv.u.fl; i < NFL; i++, f++) { f->x = rnd() % 368; f->y = (u8)rnd() % 80; f->on = 0; }
  now_(); mi = sv.t[1]; snowt(); table(2);
  while (!wake()) {
    now_();
    if (sv.t[1] != mi) {                /* the snow on the digits goes away with the old time */
      u8 *z = xm(W); memset(z, 0, W); flush_(); for (i = 60; i < 154; i++) far_wr(vs[0], sv.row[i], z, W); xf(z);
      for (i = 0, f = sv.u.fl; i < NFL; i++, f++) if (f->y > 58 && f->y < 156) f->on = 0;
      mi = sv.t[1]; snowt();
    }
    for (i = 0, f = sv.u.fl; i < NFL; i++, f++) {
      if (f->on) { pt(f->x, f->y); flush_(); }
      x = f->x; if (!((u8)rnd() & 3)) { x += (u8)sv.rnd & 64 ? 1 : -1; if (!free_(x, f->y)) x = f->x; }
      if (free_(x, f->y + 1)) f->x = x, f->y++;
      else if (f->on) {
        x = (u8)rnd() & 1 ? f->x + 1 : f->x - 1;
        if (free_(x, f->y + 1) && free_(x, f->y)) f->x = x, f->y++;
        else {                          /* it stays there */
          pt(f->x, f->y); flush_(); if (f->y < 40 || ++n == 9000) { n = 0; cls(); snowt(); }
          f->x = rnd() % 368; f->y = 0; f->on = 0; continue;
        }
      } else { f->x = rnd() % 368; f->y = 0; }
      f->on = 1; pt(f->x, f->y); flush_();
    }
  }
}
/* ---- a polygon with its shadows */
static void quad(Pt *p) { u8 i, j; for (i = 0; i < 4; i++) { j = (i + 1) & 3; line(p[i].x, p[i].y, p[j].x, p[j].y); } flush_(); }
static void lines_(void) {
  u8 i, k = 0, n = 0; Pt *p, *q; i16 v;
  p = sv.u.ln.p[0];
  for (i = 0; i < 4; i++) { p[i].x = rnd() % 368; p[i].y = (u8)rnd() % 240; sv.u.ln.vx[i] = 5 + ((u8)rnd() & 7); sv.u.ln.vy[i] = 4 + ((u8)rnd() & 3); if (i & 1) sv.u.ln.vx[i] = -sv.u.ln.vx[i]; }
  table(3); quad(p);
  while (!wake()) {
    q = sv.u.ln.p[k]; if (++k == TR) k = 0; p = sv.u.ln.p[k];
    if (n == TR - 1) quad(p); else n++;
    for (i = 0; i < 4; i++) {
      v = (i16)q[i].x + sv.u.ln.vx[i]; if (v < 0 || v > 367) { sv.u.ln.vx[i] = -sv.u.ln.vx[i]; v = q[i].x; } p[i].x = v;
      v = (i16)q[i].y + sv.u.ln.vy[i]; if (v < 0 || v > 239) { sv.u.ln.vy[i] = -sv.u.ln.vy[i]; v = q[i].y; } p[i].y = (u8)v;
    }
    quad(p); cyc();
  }
}
/* ---- a clock with hands */
static const i8 sn[16] = { 0, 13, 26, 39, 51, 63, 74, 84, 94, 102, 109, 115, 120, 124, 126, 127 };
static i8 sin_(u8 a) {                  /* 60 = a whole turn */
  while (a >= 60) a -= 60;
  if (a < 16) return sn[a]; if (a <= 30) return sn[30 - a]; if (a < 45) return -sn[a - 30]; return -sn[60 - a];
}
static void at_(u8 a, u8 r, u16 *x, u8 *y) { *x = 184 + (sin_(a) * (i16)r >> 7); *y = (u8)(112 - (sin_(a + 15) * (i16)r >> 7)); }
static void hand(u8 a, u8 r, u8 w) {    /* a long triangle: w minutes wide at its root */
  u16 x, x1; u8 y, y1, i;
  at_(a, r, &x, &y);
  if (!w) line(184, 112, x, y);
  else for (i = 0; i < 3; i++) { at_(a + (i ? i == 1 ? 15 : 45 : 30), w, &x1, &y1); line(x1, y1, x, y); }
}
static void analog(void) {
  u8 i, r, o[3], k[3], first = 1; u16 x, x1; u8 y, y1;
  for (i = 0; i < 60; i++) { at_(i, 104, &x, &y); r = i % 5 ? 101 : i % 15 ? 94 : 86; at_(i, r, &x1, &y1); line(x, y, x1, y1); if (!(i % 5)) { line(x + 1, y, x1 + 1, y1); line(x, y + 1, x1, y1 + 1); } }
  flush_(); date(BM + 228 * W + 18); table(4);
  while (!wake()) {
    if (now_()) {
      k[0] = sv.t[2] % 12 * 5 + sv.t[1] / 12; k[1] = sv.t[1]; k[2] = sv.t[0];
      for (i = 0; i < 3; i++) {
        if (!first && k[i] == o[i]) continue;
        if (!first) hand(o[i], i ? i == 1 ? 80 : 92 : 54, i == 2 ? 0 : 5 - i * 2);
        hand(o[i] = k[i], i ? i == 1 ? 80 : 92 : 54, i == 2 ? 0 : 5 - i * 2);
      }
      first = 0; flush_();
      if (!sv.t[0]) date(BM + 228 * W + 18);
    }
    hal_wait(); hal_wait(); cyc();
  }
}
/* ---- falling letters */
static void glyph(u8 x, u8 y, char c) { char t[2]; if (y > 25) return; t[0] = c; t[1] = 0; text(sv.row[y * 9 + 3] + x, t); }
static void newco(Col *c) { c->y = 0; c->len = 6 + ((u8)rnd() & 15); c->sp = 2 + ((u8)rnd() & 3); c->t = (u8)rnd() & 63; }
static void letters(void) {
  u8 i; Col *c;
  for (i = 0, c = sv.u.co; i < W; i++, c++) newco(c);
  table(5);
  while (!wake()) {
    hal_wait();
    for (i = 0, c = sv.u.co; i < W; i++, c++) {
      if (c->t) { c->t--; continue; }
      c->t = c->sp;
      glyph(i, c->y, (char)(33 + (rnd() & 63)));
      if (c->y >= c->len) glyph(i, c->y - c->len, ' ');
      if (!((u8)rnd() & 7) && c->y > 3) glyph(i, c->y - 1 - (sv.rnd >> 8 & 3), (char)(33 + (rnd() & 63)));
      if (++c->y > 26 + c->len) newco(c);
    }
  }
}
static void (*const fns[NS])(void) = { clock, stars, snow, lines_, analog, letters };
static u8 show(u8 k) {                  /* 1: no memory */
  u8 i;
  if (heap_big() < 700) return 1;
  con_flush();
  if (vget(1)) { vfree(); return 1; }
  lp = xm(16); memset(&sv, 0, sizeof(Sv)); sv.rnd = hal_ticks() * 257 + 7919; now_(); sv.rnd ^= (u16)sv.t[0] << 8 | sv.t[1]; if (!sv.rnd) sv.rnd = 1; sv.sec = 99;
  for (i = 0; i < H; i++) sv.row[i] = BM + i * W;
  cls(); if (k >= NS) k = rnd() % NS;
  fns[k]();
  normal(); xf(lp); vfree(); return 0;
}
void BANKED(saver)(cc *v) {             /* con_key: nobody typed anything for a while; v: the variable SAVER, minutes and a name */
  u8 k; char *t;
  while (*v && !isws((u8)*v)) v++;
  while (isws((u8)*v)) v++;
  t = sdup(v); for (k = 0; k < NS && !eq(t, nms[k]); k++) ;
  xf(t); show(k);
}
#endif
i16 BANKED(c_saver)(i16 n, char **v) {
  u8 k = NS;
  if (n > 1) { for (k = 0; k < NS && !eq(v[1], nms[k]); k++) ; }
  if (n > 2 || (n > 1 && k == NS)) { errs("usage", v[0], "[clock|stars|snow|lines|analog|letters]   (SAVER=minutes [name]: by itself)"); return 2; }
#ifdef HOST
  show(k == NS ? 0 : k);
#else
  if (show(k)) { errs(v[0], 0, "not enough memory"); return 1; }
#endif
  return 0;
}
