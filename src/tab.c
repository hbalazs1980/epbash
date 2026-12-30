/* TAB: the possible names for a word of the command line */
#include "sh.h"
#ifndef HOST
#define TMAX 100                        /* the list has to fit on the screen */
static u8 pre(cc *a, cc *w) { for (; *w; a++, w++) if (lo((u8)*a) != lo((u8)*w)) return 0; return 1; }
static u8 in(cc *l, cc *w) {            /* is w a word of the list l? */
  u8 n = strlen(w);
  for (; *l; ) { if (!memcmp(l, w, n) && (!l[n] || l[n] == ' ')) return n != 0; while (*l && *l != ' ') l++; while (*l == ' ') l++; }
  return 0;
}
static void add(Vec *v, cc *s, u8 d) { char *t; if (v->n >= TMAX) return; t = xm(strlen(s) + 2); strcpy(t, s); if (d) strcat(t, "/"); vec_add(v, t); }
/* what a command takes. 0 anything, 1 directories, 2 text, 3 names of commands, or a list of extensions */
static cc *kind(cc *c) {
  if (in("cd rmdir mkdir games", c)) return "1";
  if (in("epvi epvi.com edit mcedit cat less more head tail grep egrep sed awk sort uniq wc cut paste nl rev tac diff mcdiff comm join fold split source . sh bash", c)) return "2";
  if (in("man help type which", c)) return "3";
  if (eq(c, "sync")) return "1";
  if (eq(c, "check")) return "dsk img ima";
  if (in("asm epz80", c)) return "asm z80 s"; if (eq(c, "epba")) return "bas";
  if (eq(c, "pic")) return "pic scr";
  if (eq(c, "paint")) return "pic";
  if (eq(c, "compose")) return "pt3";
  if (eq(c, "play")) return "pt3 psg ym vtx stc ay wav epa m3u";
  if (eq(c, "dsk")) return "dsk img ima";
  if (eq(c, "unzip")) return "zip img dsk ima";
  if (eq(c, "tar")) return "tar tgz";
  if (in("gunzip zcat", c)) return "gz tgz";
  if (in("basic baslist basc", c)) return "bas";
  return 0;
}
/* v: the names; the result: how many letters of them are typed already */
u8 BANKED(tabs)(char *w, char *cw, u8 cmd, Vec *v) {
  char *nm = w, *dir, *t; Dir *d; Ent *e; Var *x; Func *f; char b[12]; cc *k = 0, *p; u8 n, all = 0, ok; u16 i;
  if (*w == '$') {
    nm = w + (w[1] == '{' ? 2 : 1);
    for (x = vars; x; x = x->next) if (pre(x->name, nm)) add(v, x->name, 0);
    goto end;
  }
  if (cw) {
    f = func_find(aliases, cw);         /* (epvim = epvi) */
    if (f) { char *q = sdup((char *)f->body); for (t = q; *t && *t != ' '; t++) ; *t = 0; k = kind(q); xf(q); } else k = kind(cw);
  }
  for (t = w; *t; t++) if (*t == '/' || *t == '\\') nm = t + 1;          /* (basen("dir/") is not "") */
  if ((cmd || (k && *k == '3')) && nm == w && (*w || !cmd)) {
    for (n = 0; bi_name(n, b); n++) if (pre(b, w) && isal((u8)b[0])) add(v, b, 0);
    if (cmd || cw[0] != 'm') {
      for (f = funcs; f; f = f->next) if (pre(f->name, w)) add(v, f->name, 0);
      for (f = aliases; f; f = f->next) if (pre(f->name, w)) add(v, f->name, 0);
    }
    if (!cmd) goto end;
  }
  if (nm == w && w[0] && w[1] == ':') nm = w + 2;
  dir = xm(nm - w + 2); memcpy(dir, w, nm - w); dir[nm - w] = 0;
  d = xm(sizeof(Dir)); e = xm(sizeof(Ent));
again:
  if (!fs_opendir(d, dir)) while (fs_readdir(d, e)) if (pre(e->name, nm)) {
    n = (e->attr & A_DIR) != 0;
    if (!n && !all) {
      t = strchr(e->name, '.'); p = t ? t + 1 : "";
      ok = 1;
      if (cmd) { if (nm == w) ok = in("com sh bas", p); }
      else if (k) ok = *k == '1' ? 0 : *k == '2' ? !in("com ext img zip tgz tar gz sys pic scr pt3 psg ym vtx stc ay wav epa mp3 dtf vsc trn prg", p) : in(k, p);
      if (!ok) continue;
    }
    add(v, e->name, n);
  }
  if (!v->n && k && !all && *k != '1') { all = 1; goto again; }  /* nothing fits: then everything */
  xf(d); xf(e); xf(dir);
end:
  vec_sort(v, 0);
  for (i = 1; i < v->n; ) if (eq(v->v[i], v->v[i - 1])) { u16 j; xf(v->v[i]); v->n--; for (j = i; j < v->n; j++) v->v[j] = v->v[j + 1]; } else i++;
  return strlen(nm);
}
#endif
