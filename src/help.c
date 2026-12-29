/* help: the built-in commands, then in a block of their own the programs in /bin of the drive of the shell */
#include "sh.h"
typedef struct { char nm[7]; char t[30]; } Kn;
static const Kn kn[] = { { "epvi", "text editor, like vim" }, { "epz80", "Z80 tutor and debugger" }, { "epba", "BASIC tutor and debugger" }, { "epinfo", "diagnostics" } };
#define NK (sizeof(kn) / sizeof(kn[0]))
static u8 cx;                           /* cells of 8 characters, 10 in a line; a long name takes two */
static void cell(cc *s) {
  u8 k = strlen(s) > 7 ? 2 : 1;
  if (cx + k > 10) { nl(); cx = 0; }
  outs(s); cx += k; if (cx < 10) outpad("", (k << 3) - (u8)strlen(s));
}
static void endl(void) { if (cx) nl(); cx = 0; }
static void head(cc *s) { outs("\033[36m"); outs(s); outln("\033[0m"); }
static void bin(void) {
  Dir *d; Ent *e; Vec v; char *p = xm(8), *x; u16 i; u8 k, any = 0;
  p[0] = *vgets("HOME"); strcpy(p + 1, ":/bin"); if (!isal((u8)p[0])) strcpy(p, "/bin"); vec_init(&v);
  d = xm(sizeof(Dir)); e = xm(sizeof(Ent));
  if (!fs_opendir(d, p)) while (fs_readdir(d, e)) if (!(e->attr & (A_DIR | A_VOL)) && (x = strrchr(e->name, '.')) != 0 && (extis(x, ".com") || extis(x, ".sh"))) { *x = 0; vec_add(&v, sdup(e->name)); }
  xf(d); xf(e);
  if (v.n) {
    outs("\n\033[36mPrograms in "); outs(p); outln(" (not part of the shell):\033[0m");
    for (k = 0; k < NK; k++) for (i = 0; i < v.n; i++) if (eq(v.v[i], kn[k].nm)) {
      outpad(kn[k].nm, 8); if (any ^= 1) outpad(kn[k].t, 32); else outln(kn[k].t);
      *v.v[i] = 0; break;
    }
    if (any) nl();
    for (i = 0; i < v.n; i++) if (*v.v[i]) cell(v.v[i]);
    endl();
  }
  vec_free(&v); xf(p);
}
i16 BANKED(c_help)(i16 n, char **v) {
  char b[12]; u8 i;
  if (n > 1) return c_man(n, v);
  outln("if for while until case select [[ (( function { ( | && || ! < > >> << <<< 2>\n$v ${v:-w} ${v#p} ${v/a/b} ${v:o:l} ${#v} $(cmd) $((expr)) * ? [a-z] {a,b}");
  head("Commands of the shell:");
  cx = 0; for (i = 0; bi_name(i, b); i++) if (isal((u8)b[0])) cell(b);
  endl(); bin();
  head("Keys: TAB completes, UP/DOWN history, Ctrl-R search, STOP breaks.  mc = files");
  outln("man ls = manual page (in Hungarian), man = all of them, :command = EXOS/EXDOS");
  return 0;
}
