/* epsuite ver: which programs of the EPSUITE are on the card, their versions and places. epsuite: starts the installer.
   Every partition is looked through, so the result does not depend on the current directory */
#include "sh.h"
#ifdef HOST
i16 BANKED(c_epsuite)(i16 n, char **v) { (void)n; errs(v[0], 0, "only on the Enterprise 128"); return 1; }
#else
extern u8 dk[27]; extern char (*dn)[12]; void drives(void); extern char *sdir, *selfp, selfn[];
#define BUFL 2048
/* "1.9.1  build 123  git" is in the first 32 KB of every program. b: BUFL + 32 bytes; the version comes into it at 0, the build at 16. 1: there is none */
static u8 ver(u8 h, char *b) {
  u8 k, keep = 0, m; u16 i, n; char *q, *e;
  for (k = 0; k < 17; k++) {
    con_brk(); chkint();
    i = (u16)fs_read(h, b + keep, BUFL); if ((i16)i <= 0) break;
    n = keep + i; b[n] = 0;
    for (q = b; ; q++) {
      q = memchr(q, 'b', (u16)(b + n - q)); if (!q) break;
      if (q < b + 5 || memcmp(q, "build ", 6) || !isdg((u8)q[6])) continue;
      for (i = 6; i < 12 && isdg((u8)q[i]); i++) ;
      if (q[i] != ' ') continue;        /* (a number at the end of the block: it comes again with the next one) */
      for (e = q; e > b && e[-1] == ' '; e--) ;
      for (m = 0; m < 9 && e > b && (isdg((u8)e[-1]) || e[-1] == '.'); m++) e--;
      if (m < 3 || e == b) continue;
      q[i] = 0; memmove(b + 32, q + 6, 8); memmove(b, e, m); b[m] = 0; memmove(b + 16, b + 32, 8); return 0;
    }
    if (n < BUFL) break;
    keep = 32; memmove(b, b + n - 32, 32);
  }
  return 1;
}
static u8 rank(cc *dir) {               /* the place of this directory in PATH; the current one is left out */
  char *n = sdup("PATH"); cc *p = var_get(n); u8 r = 0, l = strlen(dir), i; xf(n);
  if (l == 3) l = 2;                    /* (f: and f:/ are the same) */
  for (; p && *p; r++) {
    for (i = 0; i < l && p[i] && (lo((u8)p[i]) == dir[i] || (p[i] == '\\' && dir[i] == '/')); i++) ;
    if (i == l) { if (p[i] == '/' || p[i] == '\\') i++; if (!p[i] || p[i] == ';') return r; }
    for (; *p && *p != ';'; p++) ;
    if (*p) p++;
  }
  return 255;
}
static const char nm[][8] = { "epbash", "epvi", "epz80", "epba", "epdiag" }, fl[][8] = { "bash", "epvi", "epz80", "epba", "epdiag", "epinfo" };
i16 BANKED(c_epsuite)(i16 n, char **v) {
  u8 c, d, w, k, any = 0, best, r, me, two = 0; i16 h; u16 i; char *b, *p, *t; char dir[10]; Vec l; Sb s;
  if (n > 2 || (n == 2 && !eq(v[1], "ver"))) { errs("usage", v[0], "[ver]"); return 2; }
  drives();
  dk[(u8)*sdir & 31] = 3;               /* the drive of the shell, even if it is a floppy */
  if (n == 1) {                         /* the installer */
    p = sdup("?:/epsuite/epsuite.com"); xf(dn);
    for (d = 1; d < 27; d++) if (dk[d] > 1) { *p = 'a' - 1 + d; h = fs_open(p, 0); if (h >= 0) { fs_close((u8)h); status = 0; run_string(p); xf(p); return status; } }
    xf(p); outln("epsuite: the installer (/epsuite/epsuite.com) is not on this card\nepsuite ver = the installed programs"); return 1;
  }
  b = xm(BUFL + 48);
  me = (u8)(selfp - selfn);             /* the running shell: F:\BIN\BASH.COM, \BIN\.. (2), F:\BASH.COM (4), \BASH.COM (6), BASH.COM (7: in sdir) */
  me = me < 4 ? 0 : me < 7 ? 1 : eq(sdir + 1, ":/bin") ? 0 : sdir[3] ? 2 : 1;
  outln("\033[36mProgram  Version  Build  Partition       File\033[0m");
  for (c = 0; c < 5; c++) {
    vec_init(&l); best = 255; w = 0;
    for (d = 1; d < 27; d++) if (dk[d] > 1) for (k = 0; k < 3; k++) {
      dir[0] = 'a' - 1 + d; strcpy(dir + 1, k ? ":/" : ":/bin"); t = dir;
      if (k == 2) { if (c || (u8)*sdir != (u8)dir[0] || !sdir[3] || eq(sdir + 1, ":/bin")) continue; t = sdir; }        /* BASH.COM was started in another directory */
      for (r = c; r < 6; r += r == 4 ? 1 : 6) {
        sb_init(&s); sb_s(&s, t); if (t[3]) sb_c(&s, '/'); sb_s(&s, fl[r]); sb_s(&s, ".com"); p = sb_done(&s);
        h = fs_open(p, 0); if (h < 0) { xf(p); continue; }
        fs_close((u8)h);
        if (!c) { if (*sdir == *dir && k == me) { best = 0; w = (u8)l.n; } }
        else if (rank(t) < best) { best = rank(t); w = (u8)l.n; }
        vec_add(&l, p);
      }
    }
    for (t = b, i = 0; nm[c][i]; i++) *t++ = up((u8)nm[c][i]);
    *t = 0; outpad(b, 9);
    if (!l.n) outln("not installed");
    for (i = 0; i < l.n; i++) {
      p = l.v[i]; con_flush(); if (i) outpad("", 9);
      h = fs_open(p, 0); k = h < 0 || ver((u8)h, b); if (h >= 0) fs_close((u8)h);
      if (k) outpad("old", 16); else { outpad(b, 9); outpad(b + 16, 7); }
      outc(up((u8)*p)); outs(": "); outpad(dn[*p & 31], 13); outs(p);
      if (best != 255 && i == w) { outs(" *"); any = 1; }
      nl();
    }
    if (l.n > 1) two = 1;
    vec_free(&l);
  }
  if (any) outln(two ? "* the copy that starts when you type its name; EPBASH: the one running now" : "* starts when you type its name");
  xf(b); xf(dn); return 0;
}
#endif
