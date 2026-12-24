/* ren: many files get new names by a pattern; todo: a list of things to do, with dates */
#include "sh.h"
#ifdef HOST
static cc sdir[] = "build";
#else
extern char *sdir;
#endif
/* ---- ren ------------------------------------------------------------ */
static u8 low(cc *a, cc *b, u8 n) { while (n--) if (lo((u8)*a++) != lo((u8)*b++)) return 0; return 1; }
/* a new part (the name or what is behind the dot) from its pattern: * the old part, ? the old letter in this place, ### the number */
static void part(Sb *b, cc *p, u8 pn, cc *o, u8 on, u16 no) {
  u8 i = 0, k, n; char t[12]; cc *e = p + pn;
  for (; p < e; p++) {
    if (*p == '*') { sb_sn(b, o, on); i = on; }
    else if (*p == '?') { if (i < on) sb_c(b, o[i]); i++; }
    else if (*p == '#') {
      for (k = 1; p + 1 < e && p[1] == '#'; p++) k++;
      ltoa10(no, t); n = strlen(t); while (k-- > n) sb_c(b, '0'); sb_s(b, t);
    } else { sb_c(b, *p); i++; }
  }
}
static u8 dotat(cc *s) { cc *p = strrchr(s, '.'); return p ? (u8)(p - s) : (u8)strlen(s); }
static char *newname(cc *pat, cc *old, u16 no) {      /* heap */
  Sb b; u8 k, d = dotat(old), n = strlen(old), pd;
  sb_init(&b);
  if ((*pat == 's' || *pat == 'S') && pat[1] == '/') {      /* s/this/that/ (g: every one of them) */
    cc *f = pat + 2, *t = strchr(f, '/'), *e; u8 fl, all, i = 0;
    if (!t) { xf(sb_done(&b)); return 0; }
    fl = t - f; t++; e = strchr(t, '/'); if (!e) e = t + strlen(t); all = *e && lo((u8)e[1]) == 'g';
    if (!fl) { xf(sb_done(&b)); return 0; }
    while (i < n) if (fl <= n - i && low(old + i, f, fl)) { sb_sn(&b, t, e - t); i += fl; if (!all) break; } else sb_c(&b, old[i++]);
    if (i < n) sb_sn(&b, old + i, n - i);
    return sb_done(&b);
  }
  pd = dotat(pat); k = strlen(pat);
  part(&b, pat, pd, old, d, no);
  if (pat[pd]) { if (pd + 1 < k) { Sb x; char *t; sb_init(&x); part(&x, pat + pd + 1, k - pd - 1, old + d + (d < n), n - d - (d < n), no); t = sb_done(&x); if (*t) { sb_c(&b, '.'); sb_s(&b, t); } xf(t); } }
  else if (d < n) sb_s(&b, old + d);    /* no dot in the pattern: the end stays */
  return sb_done(&b);
}
static u8 good(cc *s) {                 /* a name of the EXDOS: 8.3 */
  u8 d = dotat(s), n = strlen(s); cc *p;
  if (!d || d > 8 || n - d > 4) return 0;
  for (p = s; *p; p++) if ((u8)*p <= 32 || strchr("/\\:*?\"<>|,;=+[]", *p) || (*p == '.' && (u8)(p - s) != d)) return 0;
  return 1;
}
static u8 same(cc *a, cc *b) { u8 n = strlen(a); return n == strlen(b) && low(a, b, n); }
static char *beside(cc *f, cc *nm) { u8 k = basen(f) - f; char *t = xm(k + strlen(nm) + 1); memcpy(t, f, k); strcpy(t + k, nm); return t; }
i16 BANKED(c_ren)(i16 n, char **v) {    /* ren [-n] [-v] [-s number] pattern file ... */
  i16 i = 1, k, j; u16 no = 1; u8 dry = 0, vb = 0, st = 0, two = 0, r; cc *p, *pat; char *t, b[14]; Vec q; Ent *e;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'n') dry = 1; else if (*p == 'v') vb = 1;
    else if (*p == 's') { no = (u16)atol_(p[1] ? p + 1 : i + 1 < n ? v[++i] : ""); break; }
    else goto use;
  }
  if (n - i < 2) { use: outln("usage: ren [-n] [-v] [-s first] pattern file ...\n  pattern: * the old name, ? an old letter, ### a number, s/old/new/[g]   (-n: only shows it)"); return 2; }
  pat = v[i++]; v += i; n -= i;
  vec_init(&q); e = xm(sizeof(Ent));
  for (k = 0; k < n; k++) {             /* first all the new names: if one of them is wrong nothing happens */
    if (fs_stat(v[k], e)) { errfs("ren", v[k]); st = 1; t = sdup(""); }
    else {
      t = newname(pat, basen(v[k]), no + k);
      if (!t) { vec_free(&q); xf(e); goto use; }
      if (!good(t)) { errs("ren", v[k], "the new name is not good (8 letters, a dot, 3 letters):"); outs("  "); outln(t); st = 1; }
    }
    vec_add(&q, t);
    if ((k & 15) == 15) { con_brk(); chkint(); }
  }
  for (k = 0; k < n && !st; k++) {
    if (same(basen(v[k]), q.v[k])) continue;
    t = beside(v[k], q.v[k]);
    for (j = 0; j < n; j++) {
      if (j != k && same(q.v[j], q.v[k])) { char *u = beside(v[j], q.v[j]); r = same(u, t); xf(u); if (r) { errs("ren", t, "more files would get this name"); st = 1; break; } }
      if (j != k && same(v[j], t)) { two = 1; if (same(basen(v[j]), q.v[j])) { errs("ren", t, "there is such a file"); st = 1; } break; }
    }
    if (j == n && !fs_stat(t, e)) { errs("ren", t, "there is such a file"); st = 1; }
    xf(t);
  }
  xf(e);
  if (!st) {
    if (two && !dry) for (k = 0; k < n; k++) {      /* a name that is needed belongs to another file now: through other names */
      if (same(basen(v[k]), q.v[k])) continue;
      strcpy(b, "REN~"); ltoa10(k, b + 4); strcat(b, ".TMP");
      if (fs_rename(v[k], b)) { errfs("ren", v[k]); st = 1; q.v[k][0] = 0; }
    }
    for (k = 0; k < n; k++) {
      if (!q.v[k][0] || same(basen(v[k]), q.v[k])) continue;
      if (dry || vb) { outs(v[k]); outs(" -> "); outln(q.v[k]); }
      if (dry) continue;
      if (two) { strcpy(b, "REN~"); ltoa10(k, b + 4); strcat(b, ".TMP"); t = beside(v[k], b); } else t = sdup(v[k]);
      if (fs_rename(t, q.v[k])) { errfs("ren", v[k]); st = 1; }
      xf(t);
    }
  }
  vec_free(&q);
  return st;
}

/* ---- todo ----------------------------------------------------------- */
/* a line of todo.txt: [x ]date text. The date: 2026-12-24, 12-24 (every year), mon (every week) or nothing */
static const char wd[] = "montuewedthufrisatsun";
static u8 days(u8 m, u16 y) { return m == 2 ? 28 + (!(y & 3) && (y % 100 || !(y % 400))) : m == 4 || m == 6 || m == 9 || m == 11 ? 30 : 31; }
static u16 daynum(u16 y, u8 m, u8 d) { u16 r = d; u16 k; for (k = 1980; k < y; k++) r += k & 3 ? 365 : 366; while (--m) r += days(m, y); return r; }    /* from 1980; 1980-01-01 = 1, a Tuesday */
static u16 ty; static u8 tm, td; static u16 tn;      /* today */
static void today(void) { u8 t[6]; hal_time(t); ty = 1980 + t[5]; tm = t[4]; td = t[3]; if (!tm || tm > 12) tm = 1; if (!td) td = 1; tn = daynum(ty, tm, td); }
static u8 num2(cc *p) { return isdg(p[0]) && isdg(p[1]) ? (p[0] - '0') * 10 + p[1] - '0' : 0; }
/* the date in front of s: 0 none, 1 a day, 2 every year, 3 every week; dn: when (the number of the day, this year), len: its length */
static u8 date_(cc *s, u16 *dn, u8 *len) {
  u8 i, m, d; u16 y;
  if (isdg(s[0]) && isdg(s[1]) && isdg(s[2]) && isdg(s[3]) && s[4] == '-') {
    y = (u16)num2(s) * 100 + num2(s + 2); m = num2(s + 5); d = num2(s + 8);
    if (s[7] != '-' || !m || m > 12 || !d || d > days(m, y) || y < 1980 || y > 2100 || (s[10] && s[10] != ' ')) return 0;
    *dn = daynum(y, m, d); *len = 10; return 1;
  }
  if (isdg(s[0]) && isdg(s[1]) && s[2] == '-') {
    m = num2(s); d = num2(s + 3);
    if (!m || m > 12 || !d || d > days(m, 2000) || (s[5] && s[5] != ' ')) return 0;
    *dn = daynum(ty, m, d); *len = 5; return 2;
  }
  if (s[0] && s[1] && s[2] && (!s[3] || s[3] == ' ')) for (i = 0; i < 7; i++) if (low(s, wd + i * 3, 3)) {
    *dn = tn + (i + 7 - (tn + 0) % 7) % 7; *len = 3; return 3;         /* (the day 1 was a Tuesday = 1) */
  }
  return 0;
}
static void two_(Sb *b, u8 n) { sb_c(b, '0' + n / 10); sb_c(b, '0' + n % 10); }
static void putday(Sb *b, u16 dn) {     /* 2026-12-24 */
  u16 y = 1980, k; u8 m = 1;
  while (dn > (k = y & 3 ? 365 : 366)) { dn -= k; y++; }
  while (dn > (k = days(m, y))) { dn -= k; m++; }
  sb_n(b, y); sb_c(b, '-'); two_(b, m); sb_c(b, '-'); two_(b, (u8)dn);
}
static char *tfile(void) {
  cc *f = var_get("TODO"); char *p;
  if (f && *f) return sdup(f);
  p = xm(strlen(sdir) + 10); strcpy(p, sdir); if (*p && p[strlen(p) - 1] != '/') strcat(p, "/"); strcat(p, "todo.txt"); return p;
}
static u8 save(cc *f, Vec *l) {
  Str *s = str_open(f, 1); u16 i;
  if (!s) { errfs("todo", f); return 1; }
  werr = 0;
  for (i = 0; i < l->n; i++) if (l->v[i][0]) { sputn(s, l->v[i], strlen(l->v[i])); sputc(s, '\n'); }
  str_close(s);
  if (werr) { errs("todo", f, "the disk is full"); return 1; }
  return 0;
}
static void line(cc *s, u16 no, u8 tod) {      /* tod: only what is for today or late; no: its number */
  u16 dn = 0; u8 k, len = 0, x = lo((u8)s[0]) == 'x' && s[1] == ' '; cc *t = s + (x ? 2 : 0), *c = 0, *w = "";
  k = date_(t, &dn, &len);
  if (k && !x) {
    if (dn == tn) { c = "\033[33m"; w = "today"; }
    else if (k == 1 && dn < tn) { c = "\033[31m"; w = "late"; }
    else if (dn == tn + 1) w = "tomorrow";
  }
  if (tod && (x || !c)) return;
  if (no < 10) outc(' '); outn(no); outs(x ? " x " : "   ");
  if (c && tty(1)) outs(c);
  { char b[14]; u8 i; for (i = 0; i < len; i++) b[i] = t[i]; for (; i < 11; i++) b[i] = ' '; b[i] = 0; outs(b); }
  t += len; while (*t == ' ') t++;
  outs(t); if (*w) { outs("   ("); outs(w); outc(')'); }
  if (c && tty(1)) outs("\033[0m");
  nl();
}
i16 BANKED(c_todo)(i16 n, char **v) {   /* todo [-t|-a] | add [date] text | done n | rm n | clean */
  char *f, *s; Vec l; Str *h; u16 i, dn, k, open = 0; u8 len, st = 0, what = 0, tod = 0, all = 0; cc *c = n > 1 ? v[1] : ""; Sb b;
  if (eq(c, "-t")) tod = 1; else if (eq(c, "-a")) all = 1; else if (eq(c, "add") && n > 2) what = 1; else if (eq(c, "done") && n > 2) what = 2;
  else if (eq(c, "rm") && n > 2) what = 3; else if (eq(c, "clean")) what = 4;
  else if (*c) { outln("usage: todo [-t] [-a]   -t for today, -a the finished ones too\n       todo add [date] text   todo done number ...   todo rm number ...   todo clean\n       date: 2026-12-24, 12-24 (every year), mon ... sun (every week), today, tomorrow, +days"); return 2; }
  today(); f = tfile(); vec_init(&l);
  h = str_open(f, 0);
  if (h) { while ((s = sgets_(h)) != 0) { k = strlen(s); while (k && isws((u8)s[k - 1])) s[--k] = 0; if (k) vec_add(&l, s); else xf(s); } str_close(h); }
  else if (what > 1) { errfs("todo", f); st = 1; goto end; }
  if (!what) {
    for (i = 0; i < l.n; i++) { u8 x = lo((u8)l.v[i][0]) == 'x' && l.v[i][1] == ' '; if (!x) open++; if (!x || all) line(l.v[i], i + 1, tod); }
    if (!open && !tod) outln("nothing to do");
  } else if (what == 1) {
    i = 2; sb_init(&b); s = v[2];
    if (eq(s, "today")) { putday(&b, tn); i = 3; }
    else if (eq(s, "tomorrow")) { putday(&b, tn + 1); i = 3; }
    else if (s[0] == '+' && isnum(s + 1)) { putday(&b, tn + (u16)atol_(s + 1)); i = 3; }
    else if (isdg(s[0]) && strchr(s, '-') && !date_(s, &dn, &len) && strlen(s) < 11 && isdg(s[strlen(s) - 1])) { errs("todo", s, "no such day"); xf(sb_done(&b)); st = 1; goto end; }
    for (; i < n; i++) { if (b.n) sb_c(&b, ' '); sb_s(&b, v[i]); }
    vec_add(&l, sb_done(&b)); st = save(f, &l);
    if (!st) line(l.v[l.n - 1], l.n, 0);
  } else {
    if (what == 4) { for (i = 0; i < l.n; i++) if (lo((u8)l.v[i][0]) == 'x' && l.v[i][1] == ' ') l.v[i][0] = 0; }
    else for (i = 2; i < n; i++) {
      k = (u16)atol_(v[i]);
      if (!isnum(v[i]) || !k || k > l.n) { errs("todo", v[i], "no such number"); st = 1; continue; }
      s = l.v[--k];
      if (what == 3) { s[0] = 0; continue; }
      if (lo((u8)s[0]) == 'x' && s[1] == ' ') continue;
      if (date_(s, &dn, &len) > 1) { errs("todo", v[i], "it comes again and again (todo rm takes it off)"); st = 1; continue; }
      sb_init(&b); sb_s(&b, "x "); sb_s(&b, s); xf(s); l.v[k] = sb_done(&b);
    }
    if (save(f, &l)) st = 1;
  }
end:
  vec_free(&l); xf(f);
  return st;
}
