/* cal; the lists of play */
#include "sh.h"
static cc mnm[] = "January February March April May June July August September October November December ";
static u8 leap(u16 y) { return !(y & 3) && (y % 100 || !(y % 400)); }
static u8 mlen(u8 m, u16 y) { return m == 2 ? 28 + leap(y) : m == 4 || m == 6 || m == 9 || m == 11 ? 30 : 31; }
/* the day of the week of the first of the month, 0 = Monday */
static u8 first(u8 m, u16 y) { u16 a = y - (m < 3); static const u8 t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }; return (u8)(((u32)a + a / 4 - a / 100 + a / 400 + t[m - 1] + 1 + 6) % 7); }
static cc *mname(u8 m, u8 *n) { cc *p = mnm; while (--m) while (*p++ != ' ') ; for (*n = 0; p[*n] != ' '; ++*n) ; return p; }
static void sp(u8 n) { while (n--) outc(' '); }
static u8 td, tm; static u16 ty;        /* today */
static void head(u8 m, u16 y, u8 wy) {  /* 20 columns */
  u8 n, k, i; cc *p = mname(m, &n); char t[8];
  t[0] = 0; if (wy) { t[0] = ' '; ltoa10(y, t + 1); }
  k = n + strlen(t); i = (20 - k) >> 1; sp(i); for (; n; n--) outc(*p++); outs(t); sp(20 - i - k);
}
static void week(u8 m, u16 y, u8 r, u8 sun) {          /* the line r of a month */
  i16 d = (i16)r * 7 - (first(m, y) + sun) % 7 + 1; u8 i, l = mlen(m, y), on;
  for (i = 0; i < 7; i++, d++) {
    if (i) outc(' ');
    if (d < 1 || d > l) { sp(2); continue; }
    on = d == td && m == tm && y == ty && tty(1);
    if (on) outs("\033[33m"); if (d < 10) outc(' '); outn(d); if (on) outs("\033[0m");
  }
}
i16 BANKED(c_cal)(i16 n, char **v) {    /* cal [-s] [-3] [[month] year] */
  i16 i = 1; u8 sun = 0, k, r, m, c = 1, c0; u16 y; u8 t[6]; cc *p; cc *wd;
  hal_time(t); if (!t[3]) t[3] = 1; if (!t[4] || t[4] > 12) t[4] = 1;       /* (the clock was not set yet) */
  td = t[3]; tm = m = t[4]; ty = y = 1980 + t[5];
  for (; i < n && v[i][0] == '-'; i++) for (p = v[i] + 1; *p; p++) if (*p == 's') sun = 1; else if (*p == 'm') sun = 0; else if (*p == '3') c = 3; else if (*p == 'y') c = 12; else goto use;
  for (r = 0; i + r < n; r++) if (!isnum(v[i + r])) goto use;
  if (r > 2) goto use;
  if (r) { i32 a = atol_(v[i + r - 1]); if (a < 1 || a > 9999) { errs(v[0], v[i + r - 1], "the year is 1 ... 9999"); return 1; } y = (u16)a; if (r == 1) c = 12; }
  if (r == 2) { i32 a = atol_(v[i]); if (a < 1 || a > 12) { errs(v[0], v[i], "the month is 1 ... 12"); return 1; } m = (u8)a; }
  wd = sun ? "Su Mo Tu We Th Fr Sa" : "Mo Tu We Th Fr Sa Su";
  if (c == 12) { sp(30); outn(y); nl(); nl(); m = 1; }
  if (c == 3) { if (m == 1) { m = 12; y--; } else m--; }
  c0 = c == 1 ? 1 : 3;
  for (;;) {
    u8 mm[3]; u16 yy[3];
    for (k = 0; k < c0; k++) { mm[k] = m; yy[k] = y; if (++m > 12) { m = 1; y++; } }
    for (k = 0; k < c0; k++) { if (k) sp(2); head(mm[k], yy[k], c != 12); } nl();
    for (k = 0; k < c0; k++) { if (k) sp(2); outs(wd); } nl();
    for (r = 0; r < 6; r++) { chkint(); for (k = 0; k < c0; k++) { if (k) sp(2); week(mm[k], yy[k], r, sun); } nl(); }
    if (c < 12 || m == 1) return 0;
  }
use:
  errs("usage", v[0], "[-s] [-3] [[month] year]   (-s: the week begins on Sunday)");
  return 2;
}
/* the arguments of play: the files of the .m3u lists instead of their names; mix: in a random order. 1: a list could not be read */
i16 BANKED(m3u)(char **v, i16 n, Vec *o, u8 mix) {
  i16 i, st = 0; Str *s; char *l, *p, *t; u16 k, j;
  vec_init(o);
  for (i = 0; i < n; i++) {
    if (!extis(v[i], ".m3u") && !extis(v[i], ".lst")) { vec_add(o, sdup(v[i])); continue; }
    if (!(s = str_open(v[i], 0))) { errfs("play", v[i]); st = 1; continue; }
    while ((l = sgets_(s)) != 0) {
      for (p = l + strlen(l); p > l && ((u8)p[-1] <= ' ' || (u8)p[-1] == 0x1A); p--) ;
      *p = 0; for (p = l; *p; p++) if (*p == '\\') *p = '/';
      for (p = l; *p == ' '; p++) ;
      if (*p && *p != '#') {            /* the names are meant from the directory of the list */
        k = *p == '/' || p[1] == ':' ? 0 : basen(v[i]) - v[i];
        t = xm(k + strlen(p) + 1); memcpy(t, v[i], k); strcpy(t + k, p); vec_add(o, t);
      }
      xf(l);
    }
    str_close(s);
  }
  if (mix) {
    u16 x = hal_ticks() * 257u + 12345;
    { u8 t[6]; hal_time(t); x ^= t[0] * 1021u + t[1] * 61u; }
    for (k = o->n; k > 1; k--) { x = x * 25173u + 13849; j = (x >> 4) % k; t = o->v[k - 1]; o->v[k - 1] = o->v[j]; o->v[j] = t; }
  }
  return st;
}
