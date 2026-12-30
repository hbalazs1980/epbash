/* man: the manual in BASH.MAN (Hungarian) or BASHEN.MAN (English, LANG=EN); tools/mkman.py */
#include "sh.h"
#ifdef HOST
static cc sdir[] = "build";
#else
extern char *sdir;
#endif
#define B(x) i16 BANKED(x)(i16 n, char **v)
static Str *mopen(void) {              /* LANG=EN...: BASHEN.MAN; the other one if it is missing */
  static const char *const p[] = { "bash.man", "x:/bin/bash.man", "x:/bash.man", "bashen.man", "x:/bin/bashen.man", "x:/bashen.man" };
  char *t = sdup("LANG"); cc *l = var_get(t); Str *s = 0; u8 i, en = l && lo((u8)l[0]) == 'e' && lo((u8)l[1]) == 'n' ? 3 : 0;
  xf(t);
#ifdef HOST
  s = str_open(en ? "build/BASHEN.MAN" : "build/BASH.MAN", 0);
#endif
  for (i = 0; !s && i < 6; i++) { cc *q = p[i < 3 ? i + en : i - en]; if (*q == 'x') { t = sdup(q); *t = *sdir; } else t = joinpath(sdir, (char *)q); s = str_open(t, 0); xf(t); }
  return s;
}
static u8 fold(cc **p) {                /* the next letter: small, without its accent */
  static const char from[] = "\xA1\xA9\xAD\xB3\xB6\x91\xBA\xBC\xB1", to[] = "aeiooouuu";
  u8 c = (u8)*(*p)++, i;
  if (c < 0xC0 || !**p) return lo(c);
  i = (u8)*(*p)++; if (c == 0xC3) i |= 32; else if (!(i & 1)) i++;
  for (c = 0; c < 9; c++) if ((u8)from[c] == i) return to[c];
  return '?';
}
static u8 has(cc *s, cc *w) {           /* is w in s? */
  cc *a, *b; u8 x;
  for (; *s; s++) for (a = s, b = w; ; ) { if (!*b) return 1; x = fold(&b); if (!*a || fold(&a) != x) break; }
  return 0;
}
static u8 name(char *l, cc *w) {        /* is w one of the names? */
  char *q; u8 r;
  for (; *l; l = q) { while (*l == ' ') l++; for (q = l; *q && *q != ' '; q++) ; { char c = *q; *q = 0; r = eq(l, w); *q = c; } if (r) return 1; }
  return 0;
}
static void line(Str *o, char *l) { sputn(o, l, strlen(l)); sputc(o, '\n'); }
static void col(Str *o, char c) { sputn(o, "\033[3", 3); sputc(o, c); sputc(o, 'm'); }
B(c_man) {
  Str *s, *o; char *l, *a, *b, *t, *w = 0, *k = 0; u32 base = 0, off = 0; i32 len = 0; u16 m = 0; u8 scr = tty(1), first = 1; i16 i;
  if (n > 2 && eq(v[1], "-k")) k = v[2]; else if (n > 1) w = v[1];
  for (a = k ? k : w ? w : ""; *a; a++) *a = lo((u8)*a);
  if (!(s = mopen())) { errs(v[0], 0, "bash.man is missing (it belongs to the directory of bash.com)"); return 1; }
  o = scr ? str_mem() : fd[1];
  while ((l = sgets_(s)) != 0) {
    base += strlen(l) + 1;
    if (!*l) { xf(l); break; }
    a = strchr(l, '|'); *a++ = 0; b = strchr(a, '|'); *b++ = 0; t = strchr(b, '|'); *t++ = 0;
    if (w) { if (!m && name(l, w)) { off = atol_(a); len = atol_(b); m = 1; } }
    else if (!k || has(t, k) || has(l, k)) { m++; line(o, t); }
    xf(l);
  }
  if (!m) { str_close(s); if (scr) str_close(o); errs(v[0], w ? w : k, "no such page (man: all of them, man -k word: search)"); return 1; }
  if (w) {
    str_seek(s, base + off);
    while (len > 0 && (l = sgets_(s)) != 0) {
      len -= strlen(l) + 1; i = strlen(l);
      if (*l == '#') { sputc(o, '\n'); if (scr) col(o, '3'); line(o, l + 1); }
      else if (!memcmp(l, "  $ ", 4) || first) { if (scr) col(o, first ? '6' : '2'); line(o, l); if (first) sputc(o, '\n'); }
      else line(o, l);
      if (scr) sputn(o, "\033[0m", 4);
      first = 0; xf(l);
    }
  }
  str_close(s); (void)i;
  if (scr) {
    str_rewind(o);
    t = xm(28); strcpy(t, "man "); if (w && strlen(w) < 20) strcat(t, w);
    viewer(o, o->wp, t, 0); xf(t); str_close(o);
  }
  return 0;
}
