/* text tools: tr tee seq rev tac nl paste xargs */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#include "inp.h"
static u16 trset(cc *s, char *o) {      /* a-z and \n, classes -> list; o: 256 */
  u16 n = 0; u8 a, b; char *t = esc_text(s, 1), *p = t; u16 c; char cl[2];
  (void)cl;
  while (*p && n < 255) {
    if (*p == '[' && p[1] == ':' && strstr(p, ":]")) {
      cc *e; char *z = strstr(p, ":]"); Sb q; char *w; cc *y;
      sb_init(&q); for (y = p; y < z + 2; y++) sb_c(&q, *y); sb_c(&q, ']'); w = sb_done(&q);
      for (c = 1; c < 128 && n < 255; c++) if (setmatch(w, (u8)c, &e)) o[n++] = (char)c;
      xf(w); p = z + 2; continue;
    }
    a = *p++;
    if (*p == '-' && p[1]) { b = p[1]; p += 2; for (c = a; c <= b && n < 255; c++) o[n++] = (char)c; }
    else o[n++] = a;
  }
  o[n] = 0; xf(t);
  return n;
}
B(c_tr) {
  i16 i = 1, c, last = -1; u8 del = 0, sq = 0, cm = 0; char *p, *a, *b; u16 na, nb = 0, k; i16 r;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) if (*p == 'd') del = 1; else if (*p == 's') sq = 1; else if (*p == 'c' || *p == 'C') cm = 1;
  if (i >= n || (i + 1 >= n && !del && !sq)) return usage(v, "[-cds] set1 [set2]");
  a = xm(257); b = xm(257); na = trset(v[i], a); if (i + 1 < n) nb = trset(v[i + 1], b);
  if (!fd[0]) return 1;
  while ((c = sgetc(fd[0])) >= 0) {
    p = c ? memchr(a, c, na) : 0; r = c;
    if ((p != 0) != cm) {
      if (del) continue;
      if (nb) { k = cm ? nb - 1 : (u16)(p - a); r = (u8)b[k < nb ? k : nb - 1]; }
      if (sq && r == last) continue;
    }
    if (sq && del) { if (r == last) continue; last = memchr(b, r, nb) ? r : -1; }
    else if (sq) { last = nb ? (memchr(b, r, nb) ? r : -1) : (((memchr(a, r, na) != 0) != cm) ? r : -1); }
    outc((char)r);
  }
  xf(a); xf(b);
  return 0;
}
B(c_rev) {                              /* rev tac nl */
  i16 i = 1; u8 once = 0, all = 0, m = v[0][0]; char *l, t[8]; Str *s; u16 k, ln = 0; Vec x;
  fst = 0; vec_init(&x);
  if (m == 'n' && i < n && eq(v[i], "-ba")) { i++; all = 1; }
  while ((s = nextin(n, v, &i, &once)) != 0) {
    while ((l = sgets_(s)) != 0) {
      if (m == 't') { vec_add(&x, l); continue; }
      if (m == 'r') { for (k = strlen(l); k; ) outc(l[--k]); nl(); }
      else if (*l || all) { ltoa10(++ln, t); outpad(t, -6); outc('\t'); outln(l); }
      else outln("       ");
      xf(l);
    }
    str_close(s);
    for (k = x.n; k; ) outln(x.v[--k]);
    vec_free(&x);
  }
  return fst;
}
B(c_paste) {
  Str *s[8]; u8 k = 0, j, any, ser = 0; char *l, *d = "\t"; i16 i = 1; Vec o; u16 q; i16 r = 0;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    char *p = v[i] + 1;
    if (*p == 's') { ser = 1; p++; }
    if (*p == 'd') d = optarg_(v, n, &i, p); else if (*p) return usage(v, "[-s] [-d char] file ...");
  }
  if (i >= n) { n = 1; i = 0; }         /* the input */
  for (; i < n && k < 8; i++) { if (!i || eq(v[i], "-")) { s[k++] = fd[0]; if (!fd[0]) return 1; if (fd[0] != con) fd[0]->refs++; } else { s[k] = str_open(v[i], 0); if (!s[k]) { errfs("paste", v[i]); r = 1; goto out; } k++; } }
  if (ser) for (j = 0; j < k; j++) { for (any = 0; (l = sgets_(s[j])) != 0; any = 1) { if (any && *d) outc(*d); outs(l); xf(l); } nl(); }
  else for (;;) {
    vec_init(&o); any = 0;
    for (j = 0; j < k; j++) { l = sgets_(s[j]); if (l) any = 1; vec_add(&o, l ? l : sdup("")); }
    if (any) { for (q = 0; q < o.n; q++) { if (q && *d) outc(*d); outs(o.v[q]); } nl(); }
    vec_free(&o);
    if (!any) break;
  }
out:
  for (j = 0; j < k; j++) str_close(s[j]);
  return r;
}
