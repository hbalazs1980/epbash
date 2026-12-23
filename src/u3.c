/* small tools */
#include "sh.h"
#ifndef HOST
#include "hal.h"
#endif
#define B(x) i16 BANKED(x)(i16 n, char **v)
static i16 usage(char **v, cc *u) { errs("usage", v[0], u); return 2; }
B(c_basename) {
  char *t, *p; u16 l, m;
  if (n < 2) return usage(v, "path [suffix]");
  t = sdup(v[1]); l = strlen(t); while (l > 1 && t[l - 1] == '/') t[--l] = 0;
  if (v[0][0] == 'b') {
    p = (char *)basen(t); if (n > 2) { l = strlen(p); m = strlen(v[2]); if (l > m && eq(p + l - m, v[2])) p[l - m] = 0; }
    outln(p);
  } else { p = strrchr(t, '/'); if (!p) outln("."); else { if (p == t) p[1] = 0; else *p = 0; outln(t); } }
  xf(t);
  return 0;
}
static void hx(u8 b) { outc("0123456789abcdef"[b >> 4]); outc("0123456789abcdef"[b & 15]); }
B(c_xxd) {
  Str *s; i16 c, k, j; u32 off = 0; u8 r[16];
  s = n > 1 ? str_open(v[1], 0) : fd[0];
  if (!s) { errfs("xxd", v[1]); return 1; }
  do {
    for (k = 0; k < 16 && (c = sgetc(s)) >= 0; k++) r[k] = (u8)c;
    if (!k) break;
    hx((u8)(off >> 24)); hx((u8)(off >> 16)); hx((u8)(off >> 8)); hx((u8)off); outs(": ");
    for (j = 0; j < 16; j++) { if (j < k) hx(r[j]); else outs("  "); if (j & 1) outc(' '); }
    outc(' ');
    for (j = 0; j < k; j++) outc(r[j] >= 32 && r[j] < 127 ? r[j] : '.');
    nl(); off += 16;
  } while (k == 16);
  if (n > 1) str_close(s);
  return 0;
}
B(c_cmp) {
  Str *a, *b; i16 x, y; i32 p = 1, l = 1; u8 s = 0, i = 1;
  if (n > 1 && eq(v[1], "-s")) { s = 1; i = 2; }
  if (n - i < 2) return usage(v, "[-s] file1 file2");
  a = str_open(v[i], 0); if (!a) { errfs("cmp", v[i]); return 2; }
  b = str_open(v[i + 1], 0); if (!b) { errfs("cmp", v[i + 1]); str_close(a); return 2; }
  for (;; p++) { x = sgetc(a); y = sgetc(b); if (x != y || x < 0) break; if (x == '\n') l++; }
  str_close(a); str_close(b);
  if (x == y) return 0;
  if (!s) { if (x < 0 || y < 0) { outs("cmp: EOF on "); outln(x < 0 ? v[i] : v[i + 1]); } else { outs(v[i]); outc(' '); outs(v[i + 1]); outs(" differ: byte "); outn(p); outs(", line "); outn(l); nl(); } }
  return 1;
}
/* diff: line by line with resynchronisation, the usual "normal" format */
static char **dfa, **dfb; static u16 da, db;
static void drng(u16 a, u16 b) { outn(a); if (b > a) { outc(','); outn(b); } }
static u8 rdall(cc *f, Vec *o) { Str *s = str_open(f, 0); char *l; if (!s) { errfs("diff", f); return 1; } while ((l = sgets_(s)) != 0) vec_add(o, l); str_close(s); return 0; }
B(c_diff) {
  Vec a, b; u16 i = 0, j = 0, k, x, y, d; i16 st = 0; u8 found, q = 0, o = 1;
  if (n > 1 && eq(v[1], "-q")) { q = 1; o = 2; }
  if (n - o < 2) return usage(v, "[-q] file1 file2");
  vec_init(&a); vec_init(&b);
  if (rdall(v[o], &a) || rdall(v[o + 1], &b)) { vec_free(&a); vec_free(&b); return 2; }
  dfa = a.v; dfb = b.v; da = a.n; db = b.n;
  while (i < da || j < db) {
    if (i < da && j < db && eq(dfa[i], dfb[j])) { i++; j++; continue; }
    st = 1; if (q) break;
    found = 0; x = da; y = db;
    for (d = 1; !found && d <= (da - i) + (db - j); d++) {
      chkint();
      for (k = 0; k <= d; k++) if (i + k <= da && j + d - k <= db) {
        u16 p = i + k, r = j + d - k;
        if ((p == da && r == db) || (p < da && r < db && eq(dfa[p], dfb[r]) && (d > 1 || 1))) { x = p; y = r; found = 1; break; }
      }
    }
    if (x > i && y > j) { drng(i + 1, x); outc('c'); drng(j + 1, y); }
    else if (x > i) { drng(i + 1, x); outc('d'); outn(j); }
    else { outn(i); outc('a'); drng(j + 1, y); }
    nl();
    for (k = i; k < x; k++) { outs("< "); outln(dfa[k]); }
    if (x > i && y > j) outln("---");
    for (k = j; k < y; k++) { outs("> "); outln(dfb[k]); }
    i = x; j = y;
  }
  vec_free(&a); vec_free(&b);
  if (st && q) { outs("Files "); outs(v[o]); outs(" and "); outs(v[o + 1]); outln(" differ"); }
  return st;
}
B(c_date) {
  Sb b; char *s; u8 t[6]; i16 i = 1;
  if (n > 2 && eq(v[1], "-s")) {        /* date -s 2026-12-22 / 17:30[:00] */
    hal_time(t);
    for (i = 2; i < n; i++) {
      s = v[i];
      if (strchr(s, '-')) { t[5] = (u8)(atol_(s) - 1980); s = strchr(s, '-') + 1; t[4] = (u8)atol_(s); s = strchr(s, '-'); if (s) t[3] = (u8)atol_(s + 1); }
      if ((s = strchr(v[i], ':')) != 0) { while (s > v[i] && isdg((u8)s[-1])) s--; t[2] = (u8)atol_(s); s = strchr(s, ':') + 1; t[1] = (u8)atol_(s); s = strchr(s, ':'); t[0] = s ? (u8)atol_(s + 1) : 0; }
    }
    if (hal_settime(t)) { errs("date", 0, "invalid date"); return 1; }
  }
  sb_init(&b); s = sdup(n > 1 && v[1][0] == '+' ? v[1] + 1 : "%c"); date_text(s, &b, 0, 0xFFFF); xf(s);
  s = sb_done(&b); outln(s); xf(s);
  return 0;
}
B(c_df) {
  u32 t, f; char b[4], x[12]; char *cwd = xm(80); u8 d;
  fs_getcwd(cwd); d = n > 1 ? up(v[1][0]) - '@' : cwd[1] == ':' ? up(cwd[0]) - '@' : 1; xf(cwd);
  if (fs_df(d, &t, &f)) { errfs("df", 0); return 1; }
  outln("Drive      Size K    Used K    Free K  Use%");
  b[0] = 'a' + d - 1; b[1] = ':'; b[2] = 0; outpad(b, 7);
  t >>= 10; f >>= 10;
  ltoa10(t, x); outpad(x, -10); ltoa10(t - f, x); outpad(x, -10); ltoa10(f, x); outpad(x, -10); ltoa10(t ? (t - f) * 100 / t : 0, x); outpad(x, -5); outln("%");
  return 0;
}
static u32 dsum(cc *p, u8 show) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); u32 s = 0; Vec l; u16 i; char *q;
  vec_init(&l);
  if (!fs_opendir(d, p)) while (fs_readdir(d, e)) { if (e->attr & A_DIR) vec_add(&l, sdup(e->name)); else s += (e->size + 1023) >> 10; }
  xf(d); xf(e);
  for (i = 0; i < l.n; i++) { q = joinpath(p, l.v[i]); s += dsum(q, show); xf(q); }
  vec_free(&l);
  if (show) { outn(s); outc('\t'); outln(p); }
  return s;
}
B(c_du) {
  i16 i = 1; u8 sm = 0; Ent *e = xm(sizeof(Ent)); static char *dot[] = { "." };
  for (; i < n && v[i][0] == '-'; i++) if (strchr(v[i], 's')) sm = 1;
  if (i >= n) { v = dot; i = 0; n = 1; }
  for (; i < n; i++) {
    if (fs_stat(v[i], e)) { errfs("du", v[i]); continue; }
    if (e->attr & A_DIR) { u32 s = dsum(v[i], !sm); if (sm) { outn(s); outc('\t'); outln(v[i]); } }
    else { outn((e->size + 1023) >> 10); outc('\t'); outln(v[i]); }
  }
  xf(e);
  return 0;
}
B(c_free) {
  u8 b[8]; (void)n; (void)v;
  hal_meminfo(b);
  outs("RAM:   "); outn((i32)b[5] << 4); outs(" KB total, "); outn((i32)b[1] << 4); outln(" KB free (pipes use it)");
  outs("Shell: "); outn(heap_free()); outln(" bytes free (variables, functions)");
  return 0;
}
B(c_which) { i16 i, st = 0; char *p; for (i = 1; i < n; i++) { if (bi_find(v[i])) { outs(v[i]); outln(": shell built-in"); } else if ((p = find_cmd(v[i])) != 0) { outln(p); xf(p); } else st = 1; } return st; }
B(c_clear) { (void)n; (void)v; outs("\033[2J"); return 0; }
B(c_sleep) { u16 k = n > 1 ? (u16)atol_(v[1]) : 0; con_flush(); while (k--) { hal_sleep(50); chkint(); if (tr_pend) return 130; } return 0; }
B(c_uname) { (void)v; if (n > 1) { outs("EXOS "); outs(vgets("HOSTNAME")); outs(" "); outs(version); outln(" z80 Enterprise-128"); } else outln("EXOS"); return 0; }
B(c_more) {
  i16 i = 1, c; Str *s; u8 row = 0, x = 0, q = 0;
  do {
    s = i < n ? str_open(v[i], 0) : fd[0];
    if (!s) { errfs(v[0], v[i]); return 1; }
    while (!q && (c = sgetc(s)) >= 0) {
      if (c == '\r') continue;
      outc((char)c);
      if (c == '\n' || ++x >= 80) { x = 0; row++; }
      if (row >= 22 && tty(1)) {
        outs("\033[31m--more-- (SPACE page, ENTER line, q quit)\033[0m"); con_flush();
        c = con_key(); outs("\r\033[K");
        if (c == 'q' || c == 'Q' || c == 27 || c == 3) q = 1;
        row = c == 13 ? 21 : 0;
      }
    }
    if (i < n) str_close(s);
  } while (++i < n && !q);
  return 0;
}
B(c_basic) {                            /* basic [file] */
  Ent *e; u8 r;
  if (n > 1) { e = xm(sizeof(Ent)); r = fs_stat(v[1], e); xf(e); if (r) { errfs(v[1], 0); return 1; } }
#ifndef HOST
  run_prog(n > 1 ? v[1] : 0, 0, 0, 1);
#endif
  return 1;
}
B(c_exos) {                             /* exos N [value]: EXOS variables */
  if (n < 2) return usage(v, "number [value]");
  if (n > 2) hal_exosvar(1, (u8)atol_(v[1]), (u8)atol_(v[2]));
  else { outn(hal_exosvar(0, (u8)atol_(v[1]), 0)); nl(); }
  return 0;
}
B(c_file) {
  i16 i, h, k, st = 0; u8 *b = xm(128); Ent *e = xm(sizeof(Ent)); cc *t; i16 j;
  for (i = 1; i < n; i++) {
    outs(v[i]); outs(": ");
    if (fs_stat(v[i], e)) { outln("cannot open"); st = 1; continue; }
    if (e->attr & A_DIR) { outln("directory"); continue; }
    h = fs_open(v[i], 0); k = h < 0 ? 0 : fs_read((u8)h, b, 128); if (h >= 0) fs_close((u8)h);
    if (k <= 0) t = "empty";
    else if (!b[0] && k > 1) t = b[1] == 5 ? "Enterprise program" : b[1] == 4 ? "IS-BASIC program" : b[1] == 6 || b[1] == 7 ? "Enterprise system extension" : "Enterprise module";
    else { t = "text"; for (j = 0; j < k; j++) if (b[j] < 32 && !isws(b[j]) && b[j] != 26 && b[j] != 27) t = "data"; if (eq(t, "text") && b[0] == '#' && b[1] == '!') t = "shell script"; }
    outln(t);
  }
  xf(b); xf(e);
  return st;
}
B(c_help) {
  const Bi *b; u8 x = 0;
  if (n > 1) return c_man(n, v);
  outln("Shell: if for while until case select [[ (( function { ( | && || ! < > >> << <<< 2> &>");
  outln("       $v ${v:-w} ${v#p} ${v/a/b} ${v:o:l} ${#v} $(cmd) $((expr)) * ? [a-z] {a,b} {1..9}");
  outln("Built-in commands:");
  for (b = bis; b->name; b++) { if (b->name[0] == '.' || b->name[0] == ':' || b->name[0] == '[') continue; outpad(b->name, 10); if (++x == 8) { x = 0; nl(); } }
  if (x) nl();
  outln("Others: name.com or name.sh from PATH;  :command = EXOS/EXDOS (e.g. :format a:)");
  outln("Keys: TAB completes, UP/DOWN history, Ctrl-R search, STOP breaks.  mc = files\nman ls = manual page (in Hungarian),  man = all the pages");
  return 0;
}
