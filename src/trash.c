/* trash: deleted files wait in \TRASH of their drive. trash.lst there: number.ext TAB date TAB full name */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#ifdef HOST
B(c_trash) { (void)n; (void)v; return 0; }
u8 trash_put(cc *p) { return rm_tree(p) != 0; }
#else
static cc *const lst = "trash.lst";
static u8 pre(char *t, cc *p) { t[0] = p[0]; strcpy(t + 1, ":/trash"); return memcmp(p + 2, "/trash", 6) || (p[8] && p[8] != '/'); }    /* 0: p is in the trash */
static char *lname(cc *dir) { return joinpath(dir, lst); }
static u16 last(cc *dir) {              /* the highest number so far */
  char *t = lname(dir), *l; Str *s = str_open(t, 0); u16 m = 0, k;
  xf(t); if (!s) return 0;
  while ((l = sgets_(s)) != 0) { k = (u16)atol_(l); if (k > m) m = k; xf(l); }
  str_close(s); return m;
}
static u8 msg(cc *p) { errfs("trash", p); return 1; }
u8 BANKED(trash_put)(cc *p) {           /* 0: done; an error is printed */
  char dir[10], nm[14], *a = fs_abs(p), *t, *q, *f; cc *e; Ent *en = xm(sizeof(Ent)); Str *s; Sb b; u8 r = 1, k;
  if (!pre(dir, a)) { errs("trash", p, "it is in the trash already (rm deletes it)"); goto out; }
  if (!a[3] || fs_stat(a, en)) { if (a[3]) msg(p); else errs("trash", p, "refusing to remove"); goto out; }
  if (fs_stat(dir, en) && fs_mkdir(dir)) { msg(dir); goto out; }
  e = strchr(basen(a), '.');
  ltoa10(last(dir) + 1, nm); k = strlen(nm); if (e) strcpy(nm + k, e);
  t = joinpath(dir, nm); while (!fs_stat(t, en)) { xf(t); ltoa10(atol_(nm) + 1, nm); if (e) strcat(nm, e); t = joinpath(dir, nm); }
  xf(t);
  if (fs_rename(a, nm)) { msg(p); goto out; }           /* the new name first, then to the other directory */
  q = sdup(a); q[basen(a) - a] = 0; t = joinpath(q, nm); xf(q);
  if (fs_move(t, dir)) { k = fs_err; f = sdup(basen(a)); fs_rename(t, f); xf(f); fs_err = k; xf(t); msg(p); goto out; }
  xf(t);
  t = lname(dir); s = str_open(t, 2); xf(t);
  if (s) {
    sputn(s, nm, strlen(nm)); sputc(s, '\t');
    sb_init(&b); t = sdup("%Y-%m-%d %H:%M"); date_text(t, &b, 0, 0xFFFF); xf(t); t = sb_done(&b); sputn(s, t, strlen(t)); xf(t);
    sputc(s, '\t'); sputn(s, a, strlen(a)); sputc(s, '\n'); str_close(s);
  }
  r = 0;
out:
  xf(a); xf(en); return r;
}
/* a line of the list in three parts */
static u8 cut(char *l, char **d, char **p) { *d = strchr(l, '\t'); if (!*d) return 1; *(*d)++ = 0; *p = strchr(*d, '\t'); if (!*p) return 1; *(*p)++ = 0; return 0; }
static i16 list(cc *dir) {
  char *t = lname(dir), *l, *d, *p; Str *s = str_open(t, 0); u16 k = 0; Ent *e = xm(sizeof(Ent)); char x[12];
  xf(t);
  if (s) {
    while ((l = sgets_(s)) != 0) {
      chkint();
      if (!cut(l, &d, &p)) {
        t = joinpath(dir, l);
        if (!fs_stat(t, e)) { if (!k++) outln("  No.  deleted           Size      Name"); ltoa10(atol_(l), x); outpad(x, -5); outs("  "); outs(d); if (e->attr & A_DIR) strcpy(x, "<DIR>"); else ltoa10(e->size, x); outpad(x, -9); outs("  "); outln(p); }
        xf(t);
      }
      xf(l);
    }
    str_close(s);
  }
  xf(e); if (!k) { outs(dir); outln(": empty"); }
  return 0;
}
static i16 undo(cc *dir, cc *w) {       /* w: a number, or a name (the last one deleted) */
  char *t = lname(dir), *l, *d, *p, *f = 0, *o = 0, *x; Str *s = str_open(t, 0); u8 num = isnum(w), r; u16 k; i16 st = 1; Ent *e = xm(sizeof(Ent)); Sb b;
  if (s) {
    while ((l = sgets_(s)) != 0) {
      if (!cut(l, &d, &p)) {
        x = joinpath(dir, l);
        nocase = 1; r = num ? atol_(l) == atol_(w) : match(w, basen(p)) || match(w, p); nocase = 0;
        if (r && !fs_stat(x, e)) { xf(f); xf(o); f = sdup(l); o = sdup(p); }
        xf(x);
      }
      xf(l);
    }
    str_close(s);
  }
  if (!f) { errs("trash", w, "there is no such file in the trash"); goto out; }
  if (!fs_stat(o, e)) { errs("trash", o, "this file exists, rename it first"); goto out; }
  x = sdup(o); k = basen(o) - o; if (k > 3) k--; x[k] = 0;
  if (fs_stat(x, e)) { errs("trash", x, "the directory does not exist"); xf(x); goto out; }
  p = joinpath(dir, f);
  if (fs_move(p, x)) { msg(o); xf(p); xf(x); goto out; }
  xf(p); p = joinpath(x, f); xf(x); d = sdup(basen(o));
  if (fs_rename(p, d)) msg(p); else { outs("restored "); outln(o); st = 0; }
  xf(p); xf(d);
  s = str_open(t, 0); sb_init(&b);      /* its line goes out of the list */
  if (s) {
    while ((l = sgets_(s)) != 0) { k = strlen(f); if (memcmp(l, f, k) || l[k] != '\t') { sb_s(&b, l); sb_c(&b, '\n'); } xf(l); }
    str_close(s); l = sb_done(&b);
    if ((s = str_open(t, 1)) != 0) { sputn(s, l, strlen(l)); str_close(s); }
    xf(l);
  }
out:
  xf(t); xf(f); xf(o); xf(e);
  return st;
}
static u8 drv(cc *w) { return isal((u8)w[0]) && w[1] == ':' && (!w[2] || (w[2] == '/' && !w[3])); }
B(c_trash) {
  char dir[10], *c = xm(80); i16 i = 1, st = 0; char o = 0; Ent *e;
  fs_getcwd(c); pre(dir, c); xf(c);
  if (i < n && v[i][0] == '-') { o = v[i][1]; if (!o || v[i][2] || !strchr("ler", o)) goto use; i++; }
  if (o != 'r' && i < n && drv(v[i])) { dir[0] = lo(v[i][0]); if (!o) o = 'l'; i++; }
  if (n == 1) o = 'l';
  if (o == 'l') return list(dir);
  if (o == 'e') {
    e = xm(sizeof(Ent)); st = fs_stat(dir, e); xf(e);
    if (st) { outs(dir); outln(": empty"); return 0; }
    if (tty(0)) { list(dir); outs("Delete all of these for good? [y]es, [n]o: "); con_flush(); st = con_key(); intr = 0; nl(); if (st != 'y' && st != 'i') return 1; }
    c = sdup(dir); st = rm_tree(c); xf(c); return st;
  }
  if (i >= n) goto use;
  for (; i < n; i++) if (o == 'r' ? undo(dir, v[i]) : trash_put(v[i])) st = 1;
  return st;
use:
  outln("usage: trash file ...     to the trash (the directory \\TRASH of the drive)\n       trash -l [drive:]  what is in it\n       trash -r number | name ...   puts it back\n       trash -e [drive:]  empties it");
  return 2;
}
#endif
