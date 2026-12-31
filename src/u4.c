/* text tools: tr tee seq rev tac nl paste xargs */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#include "inp.h"
static u8 trch(cc **p) {                /* a character or \n, \055, \x2D; any other character after a \ is itself (\-) */
  cc *q = *p; char e[5], *t; u8 k = 1, c = (u8)*q++, m;
  if (c == '\\' && *q) {
    e[0] = '\\'; e[1] = c = *q++; m = c == 'x' ? 4 : isdg(c) ? 4 : 2;
    for (k = 2; k < m && (isdg((u8)*q) || c == 'x' && (*q | 32) >= 'a' && (*q | 32) <= 'f'); ) e[k++] = *q++;
    e[k] = 0; t = esc_text(e, 1); c = t[0] == '\\' && t[1] ? t[1] : t[0]; xf(t);
  }
  *p = q; return c;
}
static u16 trset(cc *p, char *o) {      /* a-z and \n, classes -> list; o: 256 */
  u16 n = 0, c; u8 a, b;
  while (*p && n < 255) {
    if (*p == '[' && p[1] == ':' && strstr(p, ":]")) {
      cc *e; char *z = strstr(p, ":]"); Sb q; char *w; cc *y;
      sb_init(&q); for (y = p; y < z + 2; y++) sb_c(&q, *y); sb_c(&q, ']'); w = sb_done(&q);
      for (c = 1; c < 128 && n < 255; c++) if (setmatch(w, (u8)c, &e)) o[n++] = (char)c;
      xf(w); p = z + 2; continue;
    }
    a = trch(&p);
    if (*p == '-' && p[1]) { p++; b = trch(&p); for (c = a; c <= b && n < 255; c++) o[n++] = (char)c; }
    else o[n++] = a;
  }
  o[n] = 0;
  return n;
}
/* n characters at p become t[p] */
#ifdef HOST
static void xlat(char *p, u16 n, u8 *t) { while (n--) { *p = (char)t[(u8)*p]; p++; } }
#else
static void xlat(char *p, u16 n, u8 *t) __naked {
  (void)p; (void)n; (void)t;
  __asm
	pop	af
	pop	bc
	push	af
1$:	ld	a, (hl)
	push	hl
	ld	l, a
	ld	h, #0
	add	hl, bc
	ld	a, (hl)
	pop	hl
	ld	(hl), a
	inc	hl
	dec	de
	ld	a, d
	or	e
	jr	nz, 1$
	ret
  __endasm;
}
#endif
B(c_tr) {
  i16 i = 1, c, last = -1; u8 del = 0, sq = 0, cm = 0; char *p, *a, *b; u8 *m, *f, *o, r, g, w; u16 na, nb = 0, k; cc *q;
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) if (*p == 'd') del = 1; else if (*p == 's') sq = 1; else if (*p == 'c' || *p == 'C') cm = 1;
  if (i >= n || (i + 1 >= n && !del && !sq)) return usage(v, "[-cds] set1 [set2]");
  a = xm(257); b = xm(257); na = trset(v[i], a); if (i + 1 < n) nb = trset(v[i + 1], b);
  if (!fd[0]) return 1;
  m = xm(256);
  if (!cm && !del && !sq) {             /* the usual case */
    for (c = 0; c < 256; c++) m[c] = (u8)c;
    for (k = na; k--; ) if (a[k]) m[(u8)a[k]] = (u8)b[k < nb ? k : nb - 1];
    while ((k = sfill(fd[0])) != 0 && fd[1]) { p = fd[0]->buf + fd[0]->pos; fd[0]->pos += k; xlat(p, k, m); sputn(fd[1], p, k); }
    xf(a); xf(b); xf(m); return 0;
  }
  f = xm(256); o = xm(128);        /* for every character: what it becomes; 1 deleted, 2 is in the set, 4 only once in a row */
  for (c = 0; c < 256; c++) { m[c] = (u8)c; f[c] = cm ? 2 : 0; }
  for (k = na; k--; ) {                 /* (backwards: the first one of the same counts) */
    r = (u8)a[k]; if (!r) continue;
    f[r] = cm ? 0 : 2; if (nb && !del && !cm) m[r] = (u8)b[k < nb ? k : nb - 1];
  }
  for (c = 0; c < 256; c++) {
    if (f[c] && del) f[c] = 3;
    if (f[c] && cm && nb && !del) m[c] = (u8)b[nb - 1];
    if (sq && (nb ? memchr(b, m[c], nb) != 0 : f[c] == 2)) f[c] |= 4;
  }
  while ((k = sfill(fd[0])) != 0 && fd[1]) {
    q = fd[0]->buf + fd[0]->pos; fd[0]->pos += k; w = 0;
    do {
      r = (u8)*q++; g = f[r];
      if (g & 1) continue;
      r = m[r];
      if (sq) { if (r == last && (del || g & 2)) continue; last = g & 4 ? r : -1; }
      o[w] = r; if (++w == 128) { sputn(fd[1], (char *)o, 128); w = 0; }
    } while (--k);
    if (w) sputn(fd[1], (char *)o, w);
  }
  xf(m); xf(f); xf(o);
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
