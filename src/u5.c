/* text tools: split join comm fold */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#include "inp.h"
static Str *inp(char **v, char *f) {    /* a file or - ; 0: an error was printed */
  Str *s;
  if (eq(f, "-")) { if (fd[0] && fd[0] != con) fd[0]->refs++; return fd[0]; }
  s = str_open(f, 0); if (!s) errfs(v[0], f);
  return s;
}
/* ---- split -------------------------------------------------------- */
static char *spf; static u16 spn; static u8 spa, spd;
static Str *spnew(void) {               /* the next part: prefixaa, prefixab ... or with -d 00, 01 */
  char *t = xm(strlen(spf) + spa + 1), *p; u16 k = spn++; u8 b = spd ? 10 : 26, i; Str *s;
  strcpy(t, spf); p = t + strlen(t); p[spa] = 0;
  for (i = spa; i; k /= b) p[--i] = (spd ? '0' : 'a') + k % b;
  if (k) { errs("split", 0, "too many parts (-a 3)"); xf(t); return 0; }
  s = str_open(t, 1); if (!s) errfs("split", t);
  xf(t); return s;
}
B(c_split) {
  i16 i = 1; char *p; u32 max = 1000, k = 0; u8 by = 0; Str *s, *o = 0; u16 m, c; i16 r = 1;
  spn = 0; spa = 2; spd = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    p = v[i] + 1;
    if (isdg(*p)) { max = atol_(p); continue; }
    if (*p == 'd') { spd = 1; if (!p[1]) continue; p++; }
    if (*p == 'l') max = atol_(optarg_(v, n, &i, p));
    else if (*p == 'a') spa = (u8)atol_(optarg_(v, n, &i, p));
    else if (*p == 'b') { p = optarg_(v, n, &i, p); max = atol_(p); by = 1; while (isdg(*p)) p++; if (lo((u8)*p) == 'k') max <<= 10; else if (lo((u8)*p) == 'm') max <<= 20; }
    else goto use;
  }
  if (!max || !spa || spa > 8) goto use;
  s = i < n ? inp(v, v[i]) : inp(v, "-"); if (!s) return 1;
  spf = i + 1 < n ? v[i + 1] : "x";
  while ((m = sfill(s)) != 0) {
    chkint();
    if (!o && !(o = spnew())) goto out;
    if (by) c = m < max - k ? m : (u16)(max - k);
    else { char *q = memchr(s->buf + s->pos, '\n', m); c = q ? (u16)(q - (s->buf + s->pos)) + 1 : m; if (!q) k--; }
    sputn(o, s->buf + s->pos, c); s->pos += c; k += by ? c : 1;
    if (werr) goto out;
    if (k == max) { str_close(o); o = 0; k = 0; }
  }
  r = 0;
out:
  str_close(o); str_close(s);
  return r;
use:
  return usage(v, "[-l lines] [-b bytes[k|m]] [-d] [-a letters] [file [prefix]]");
}
/* ---- comm --------------------------------------------------------- */
B(c_comm) {
  i16 i = 1, r; char *p, *a, *b; u8 h = 0; Str *s, *t;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) if (*p >= '1' && *p <= '3') h |= 1 << (*p - '1'); else goto use;
  if (n - i != 2) goto use;
  s = inp(v, v[i]); if (!s) return 1;
  t = inp(v, v[i + 1]); if (!t) { str_close(s); return 1; }
  a = sgets_(s); b = sgets_(t);
  while (a || b) {
    chkint();
    r = !a ? 1 : !b ? -1 : strcmp(a, b);
    if (r < 0) { if (!(h & 1)) outln(a); }
    else if (r > 0) { if (!(h & 2)) { if (!(h & 1)) outc('\t'); outln(b); } }
    else if (!(h & 4)) { if (!(h & 1)) outc('\t'); if (!(h & 2)) outc('\t'); outln(a); }
    if (r <= 0) { xf(a); a = sgets_(s); }
    if (r >= 0) { xf(b); b = sgets_(t); }
  }
  str_close(s); str_close(t);
  return 0;
use:
  usage(v, "[-123] file1 file2   (sorted files)"); return 1;
}
/* ---- fold --------------------------------------------------------- */
B(c_fold) {
  i16 i = 1; u16 w = 80, x, k, a, sp, l; u8 s = 0, once = 0; char *p, c; Str *f;
  fst = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    p = v[i] + 1;
    if (*p == 's') { s = 1; if (!p[1]) continue; p++; }
    if (isdg(*p)) w = (u16)atol_(p); else if (*p == 'w') w = (u16)atol_(optarg_(v, n, &i, p)); else goto use;
  }
  if (!w) goto use;
  while ((f = nextin(n, v, &i, &once)) != 0) {
    while ((p = sgets_(f)) != 0) {
      l = strlen(p);
      for (a = k = x = sp = 0; k < l; ) {               /* a: where the piece begins, sp: behind its last space */
        c = p[k]; x = c == '\t' ? (x | 7) + 1 : x + 1;
        if (x > w && k > a) {
          if (s && sp > a) k = sp;
          c = p[k]; p[k] = 0; outln(p + a); p[k] = c; a = k; x = 0; sp = 0;
          continue;
        }
        k++; if (c == ' ' || c == '\t') sp = k;
      }
      outs(p + a); if (lastnl) nl();
      xf(p);
    }
    str_close(f);
  }
  return fst;
use:
  return usage(v, "[-s] [-w columns] [file ...]");
}
/* ---- join --------------------------------------------------------- */
static char jt; static u8 jic;
static char *field(char *l, u8 f, u8 *n) {      /* the field f (1 ...) of l: where it begins, its length */
  char *e;
  if (!jt) while (isws((u8)*l)) l++;
  for (;;) {
    for (e = l; *e && (jt ? *e != jt : !isws((u8)*e)); e++) ;
    if (!--f || !*e) break;
    l = e + 1; if (!jt) while (isws((u8)*l)) l++;
  }
  if (f) l = e;
  *n = (u8)(e - l);
  return l;
}
static i16 jcmp(char *a, u8 fa, char *b, u8 fb) {
  u8 n, m, x, y; a = field(a, fa, &n); b = field(b, fb, &m);
  for (; n && m; a++, b++, n--, m--) { x = *a; y = *b; if (jic) { x = lo(x); y = lo(y); } if (x != y) return x < y ? -1 : 1; }
  return n ? 1 : m ? -1 : 0;
}
static void jrest(char *l, u8 f) {      /* the fields of l without f */
  u8 k; char *e;
  for (k = 1; ; k++) {
    if (!jt) { while (isws((u8)*l)) l++; if (!*l) return; }
    for (e = l; *e && (jt ? *e != jt : !isws((u8)*e)); e++) ;
    if (k != f) { outc(jt ? jt : ' '); while (l < e) outc(*l++); }
    if (!*e) return;
    l = e + 1;
  }
}
static void jout(char *a, u8 fa, char *b, u8 fb) {
  u8 n; char *q = a ? field(a, fa, &n) : field(b, fb, &n);
  while (n--) outc(*q++);
  if (a) jrest(a, fa);
  if (b) jrest(b, fb);
  nl();
}
B(c_join) {
  i16 i = 1, r; char *p, *a, *b, *c; u8 f1 = 1, f2 = 1, un = 0, both = 1; Str *s, *t; Vec g; u16 k;
  jt = 0; jic = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    p = v[i] + 1;
    if (*p == 'i') { jic = 1; continue; }
    if (!strchr("t12jav", *p)) goto use;
    c = p; p = optarg_(v, n, &i, p); k = (u16)atol_(p);
    if (*c == 't') { jt = *p; if (*p == '\\' && p[1] == 't') jt = '\t'; if (!jt) goto use; }
    else if (!k || k > 200) goto use;
    else if (*c == '1') f1 = (u8)k; else if (*c == '2') f2 = (u8)k; else if (*c == 'j') f1 = f2 = (u8)k;
    else { if (k > 2) goto use; un |= (u8)k; if (*c == 'v') both = 0; }
  }
  if (n - i != 2) goto use;
  s = inp(v, v[i]); if (!s) return 1;
  t = inp(v, v[i + 1]); if (!t) { str_close(s); return 1; }
  a = sgets_(s); b = sgets_(t);
  while (a || b) {
    chkint();
    r = !a ? 1 : !b ? -1 : jcmp(a, f1, b, f2);
    if (r < 0) { if (un & 1) jout(a, f1, 0, 0); xf(a); a = sgets_(s); }
    else if (r > 0) { if (un & 2) jout(0, 0, b, f2); xf(b); b = sgets_(t); }
    else {                              /* every line of the first file with every one of the group of the second */
      vec_init(&g);
      do { vec_add(&g, b); b = sgets_(t); } while (b && !jcmp(a, f1, b, f2));
      do { if (both) for (k = 0; k < g.n; k++) jout(a, f1, g.v[k], f2); xf(a); a = sgets_(s); } while (a && !jcmp(a, f1, g.v[0], f2));
      vec_free(&g);
    }
  }
  str_close(s); str_close(t);
  return 0;
use:
  return usage(v, "[-t char] [-1 field] [-2 field] [-a 1|2] [-v 1|2] [-i] file1 file2   (sorted files)");
}
