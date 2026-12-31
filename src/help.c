/* help: the built-in commands, then in a block of their own the programs in the directories of PATH */
#include "sh.h"
typedef struct { char nm[8]; char t[30]; } Kn;
static const Kn kn[] = { { "epvi", "text editor, like vim" }, { "epz80", "Z80 tutor and debugger" }, { "epba", "BASIC tutor and debugger" }, { "epdiag", "diagnostics" }, { "epsuite", "installer, versions" } };
#define NK (sizeof(kn) / sizeof(kn[0]))
static u8 cx;                           /* cells of 8 characters, 10 in a line; a long name takes two */
static void cell(cc *s) {
  u8 k = strlen(s) > 7 ? 2 : 1;
  if (cx + k > 10) { nl(); cx = 0; }
  outs(s); cx += k; if (cx < 10) outpad("", (k << 3) - (u8)strlen(s));
}
static void endl(void) { if (cx) nl(); cx = 0; }
static void head(cc *s) { outs("\033[36m"); outs(s); outln("\033[0m"); }
static void bin(void) {                 /* what is in the directories of PATH, without the current one */
  Dir *d; Ent *e; Vec v; char *o = sdup(vgets("PATH")), *p, *q, *x; u16 i; u8 k, any = 0;
  vec_init(&v); d = xm(sizeof(Dir)); e = xm(sizeof(Ent));
  for (p = o; p; p = q) {
    q = strchr(p, ';'); if (q) *q++ = 0;
    if (*p && !eq(p, ".") && !fs_opendir(d, p)) while (fs_readdir(d, e)) if (!(e->attr & (A_DIR | A_VOL)) && (x = strrchr(e->name, '.')) != 0 && (extis(x, ".com") || extis(x, ".sh"))) { *x = 0; vec_add(&v, sdup(e->name)); }
  }
  xf(d); xf(e); xf(o);
  if (v.n) {
    head("Programs in the PATH (not part of the shell):");
    for (k = 0; k < NK; k++) for (i = 0; i < v.n; i++) if (eq(v.v[i], kn[k].nm)) {
      outpad(kn[k].nm, 8); if (any ^= 1) outpad(kn[k].t, 32); else outln(kn[k].t);
      *v.v[i] = 0; break;
    }
    if (any) nl();
    for (i = 0; i < v.n; i++) if (*v.v[i]) cell(v.v[i]);
    endl();
  }
  vec_free(&v);
}
/* The directory of the file p is missing: how 0 = asks in the command line (without a keyboard: 0, the error comes later) and makes it,
   2 = only tells, 3 = makes it. 0 = it is there now, or it was, 1 = it is not */
u8 BANKED(newdir)(cc *p, u8 how) {
  char *d = sdup(p), *q, c; Ent *e = xm(sizeof(Ent)); u8 r = 0; u16 n;
  *((char *)basen(d)) = 0; n = strlen(d);
  if (n > 1 && (d[n - 1] == '/' || d[n - 1] == '\\') && d[n - 2] != ':') { d[n - 1] = 0; r = fs_stat(d, e) != 0; }
  if (r && how != 2) {
    if (!how) {
      if (!tty(0)) { r = 0; goto out; }
      outs("The directory "); outs(d); outln(" does not exist.");
      { char *t = sdup("Create it (y/n)? "); q = readline_(t, 0); xf(t); } c = q ? lo((u8)*q) : 'n'; xf(q); if (c != 'y' && c != 'i') goto out;
    }
    for (q = d + 1; ; q++) if (!*q || *q == '/' || *q == '\\') {
      c = *q; *q = 0; if (q[-1] != ':' && fs_stat(d, e)) r = fs_mkdir(d); *q = c; if (!c) break;
    }
    if (!how && r) errfs("mkdir", d);
  }
out:
  xf(e); xf(d); return r;
}
i16 BANKED(c_help)(i16 n, char **v) {
  char b[12]; u8 i;
  if (n > 1) return c_man(n, v);
  outln("if for while until case select [[ (( function { ( | && || ! < > >> << <<< 2>\n$v ${v:-w} ${v#p} ${v/a/b} ${v:o:l} ${#v} $(cmd) $((expr)) * ? [a-z] {a,b}");
  head("Commands of the shell:");
  cx = 0; for (i = 0; bi_name(i, b); i++) if (isal((u8)b[0]) && !eq(b, "epbash")) cell(b);
  endl(); bin();
  head("Keys: TAB completes, UP/DOWN history, Ctrl-R search, STOP breaks.  mc = files");
  outln("man ls = manual page (LANG=EN or HU), man = all of them, :command = EXOS/EXDOS");
  return 0;
}
