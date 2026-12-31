/* PATH, -v and epsuite --all-versions: the word is typed for EPSUITE.COM as ":e WORD". Before 1.14 the installer takes the same keys for orders (R = restart, ENTER = install), it must not get them */
#include "sh.h"
#ifndef HOST
#define BUFL 1024
extern char *sdir;
static u8 isdir(cc *p) { Ent *e = xm(sizeof(Ent)); u8 r = !fs_stat(p, e) && (e->attr & A_DIR); xf(e); return r; }
/* PATH comes from bash.rc, the shell only knows "." itself. After bash.rc, and after a program (the installer may have deleted \EPSUITE), the directories
   of the card which do not exist are left out (a floppy would start its motor). first: tells when bash.rc has no PATH but there are programs in \BIN */
void BANKED(epath)(u8 first) {
  char *o = sdup(vgets("PATH")), *p, *q, *d; u8 l, chg = 0; Sb b;
  if (first && eq(o, ".")) {
    p = sdup("?:/bin"); *p = *sdir;
    if (isdir(p)) { outs("No PATH in bash.rc, the programs in "); outs(p); outs(" are not found. Add this line to it:\nPATH=\".;"); outs(p); outln("\""); }
    xf(p); goto out;
  }
  sb_init(&b);
  for (p = o; p; p = q) {
    q = strchr(p, ';'); if (q) *q++ = 0;
    if (!*p) continue;
    l = strlen(p);
    if (l > 3 && p[1] == ':' && lo((u8)*p) >= 'e') {
      d = sdup(p); if (d[l - 1] == '/' || d[l - 1] == '\\') d[l - 1] = 0;
      l = isdir(d); xf(d); if (!l) { chg = 1; continue; }
    }
    if (b.n) sb_c(&b, ';');
    sb_s(&b, p);
  }
  p = sb_done(&b); if (chg) var_set("PATH", p); xf(p);
out:
  xf(o);
}
/* The version of a program from its own file: all of ours have "1.14  build 123  git" in the first 32 KB. In a new string, 0 = there is no such text */
static char *filever(cc *path) {
  char *b, *q, *e, *r = 0; u8 k; u16 n, keep = 0; i16 i, h = fs_open(path, 0);
  if (h < 0) return 0;
  b = xm(BUFL + 40);
  for (k = 0; k < 36 && !r; k++) {
    i = fs_read((u8)h, b + keep, BUFL); if (i <= 0) break;
    n = keep + (u16)i; b[n] = 0;
    for (q = b; (q = memchr(q, 'b', (u16)(b + n - q))) != 0; q++) {
      if (q < b + 5 || memcmp(q, "build ", 6) || !isdg((u8)q[6])) continue;
      for (e = q; e > b && e[-1] == ' '; e--) ;
      if (e == q) continue;
      *e = 0;
      for (; e > b && (isdg((u8)e[-1]) || e[-1] == '.'); e--) ;
      if (isdg((u8)*e) && strchr(e, '.')) { r = sdup(e); break; }
    }
    if (n < BUFL) break;
    keep = 32; memmove(b, b + n - 32, 32);
  }
  fs_close((u8)h); xf(b); return r;
}
/* Before a program starts with words (run_prog in ret.c), 1 = it must not start, the status is set. "-v" or "--version" alone: the number of its version
   comes from the file. EPSUITE.COM before 1.14 must not get words */
u8 BANKED(progver)(cc *path, char **v, u16 n) {
  u8 w = n == 1 && (eq(v[0], "-v") || eq(v[0], "--version")), r = 0, s = extis(path, "epsuite.com"); char *p; i16 i;
  if (!w && !s) return 0;
  p = filever(path);
  if (w && p) { outln(p); status = 0; r = 1; }
  else if (s && (n > 1 || !eq(v[0], "--all-versions"))) { errs("epsuite", "usage", "epsuite [--all-versions | --version]"); status = 2; r = 1; }
  else if (s) {
    i = p ? (i16)atol_(p) : 0;
    if (i < 1 || (i == 1 && atol_(strchr(p, '.') + 1) < 14)) { errs(path, v[0], "needs EPSUITE 1.14 or later"); status = 2; r = 1; }
  }
  if (p) xf(p);
  return r;
}
#endif
