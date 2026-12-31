/* PATH, -v and epsuite --all-versions */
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
/* epsuite --all-versions: a line for every copy of our programs, in \\ and \\BIN of every partition: name, version, place. The EPSUITE.COM of PATH must be there
   (his wish: only while the folder is), but nothing is started */
extern u8 dk[27]; extern char (*dn)[12]; void drives(void);
static void line(cc *name, cc *path) {
  char b[8], *v; u8 i;
  for (i = 0; name[i] && name[i] != '.'; i++) b[i] = up((u8)name[i]);
  b[i] = 0; outpad(b, 9); if (!path) { outln("not installed"); return; }
  con_flush(); v = filever(path); outpad(v ? v : "?", 9); if (v) xf(v); outln(path);
}
static const char fl[][11] = { "bash.com", "epvi.com", "epz80.com", "epba.com", "epdiag.com", "epinfo.com" };
static void allver(cc *me) {
  u8 c, d, k, m, *f = xm(54); char *p = xm(24), *q;
  drives(); xf(dn); memset(f, 0, 54); dk[(u8)*sdir & 31] = 3;      /* (the drive of the shell, even if it is a floppy) */
  for (d = 1; d < 27; d++) if (dk[d] > 1) for (k = 0; k < 2; k++) {
    con_brk(); chkint();
    strcpy(p, "?:/bin"); *p = 'a' - 1 + d; if (k && !isdir(p)) continue;
    q = p + (k ? 6 : 2); *q++ = '/';
    for (c = 0, m = 1; c < 6; c++, m <<= 1) { Ent *e = xm(sizeof(Ent)); strcpy(q, fl[c]); if (!fs_stat(p, e)) f[d * 2 + k - 2] |= m; xf(e); }
  }
  for (c = 0, m = 1; c < 6; c++, m <<= 1) {
    for (d = k = 0; d < 52; d++) if (f[d] & m) { strcpy(p, "?:/bin/"); *p = 'a' + (d >> 1); strcpy(p + (d & 1 ? 7 : 3), fl[c]); line(c ? fl[c] : "epbash", p); k = 1; }
    if (!k && c < 5) line(c ? fl[c] : "epbash", 0);
  }
  q = fs_abs(me); line("epsuite", q); xf(q); xf(p); xf(f);
}
/* Before a program starts with words (run_prog in ret.c), 1 = it must not start, the status is set. "-v" or "--version" alone: the number of its version
   comes from the file. EPSUITE.COM gets no words: its installer would take them for orders (before 1.14) */
u8 BANKED(progver)(cc *path, char **v, u16 n) {
  char *p;
  status = 0;
  if (n == 1 && (eq(v[0], "-v") || eq(v[0], "--version")) && (p = filever(path)) != 0) { outln(p); xf(p); return 1; }
  if (!extis(path, "epsuite.com")) return 0;
  if (n == 1 && eq(v[0], "--all-versions")) allver(path);
  else { errs("epsuite", "usage", "epsuite [--all-versions | --version]"); status = 2; }
  return 1;
}
#endif
