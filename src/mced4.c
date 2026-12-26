/* mcedit: search and replace, the declaration of a word, paragraphs, macros, options. No variables that must last are in this bank. */
#include "sh.h"
#ifndef HOST
#include "mced.h"
extern char *sdir;
#include "mcedu.h"
/* ---- search ------------------------------------------------------------------ */
typedef struct { u8 *p; u8 n, re, ic, wd; u16 s, e; } Fi;       /* the bytes, or (re) the pattern of a regular expression; the place that was found */
static u8 hexd(u8 c) { return isdg(c) ? c - '0' : (c = lo(c), c >= 'a' && c <= 'f') ? c - 'a' + 10 : 255; }
static u8 prep(Fi *f) {                 /* from the dialog. 0 = nothing to look for */
  char *t; cc *q; Sb b; u8 h, l;
  f->re = me->o.stype == 1 || me->o.stype == 3; f->ic = !me->o.scase; f->wd = me->o.sword;
  if (!me->pat[0]) return 0;
  t = utfout(me->pat);
  if (me->o.stype == 2) {               /* 41 42 "text" */
    f->ic = 0; sb_init(&b);
    for (q = t; *q; ) {
      if (*q == '"') { q++; while (*q && *q != '"') sb_c(&b, *q++); if (*q) q++; continue; }
      if ((h = hexd((u8)*q)) > 15) { q++; continue; } q++; l = hexd((u8)*q); if (l > 15) l = h, h = 0; else q++; sb_c(&b, (char)(h << 4 | l));
    }
    f->n = (u8)b.n; xf(t); t = sb_done(&b);
  } else if (me->o.stype == 3) {        /* * and ? */
    sb_init(&b); for (q = t; *q; q++) { if (*q == '*') sb_s(&b, "(.*)"); else if (*q == '?') sb_s(&b, "(.)"); else { if (!isid((u8)*q) && (u8)*q < 0x80 && *q != ' ') sb_c(&b, '\\'); sb_c(&b, *q); } } xf(t); t = sb_done(&b);
  }
  if (me->o.stype != 2) f->n = strlen(t); f->p = (u8 *)t; return f->n != 0;
}
static u8 wch(u16 o) { u8 *b = me->cell2; return o != 0xFFFF && OP(O_RD, o, b, 1) && (isid(*b) || *b >= 0x80); }
static u8 word(Fi *f) { return !f->wd || (!(f->s && wch(f->s - 1)) && !wch(f->e)); }
static u8 same(Fi *f, u8 *q) { u8 i, *p = f->p; for (i = 0; i < f->n; i++) if (f->ic ? lo(q[i]) != lo(p[i]) : q[i] != p[i]) return 0; return 1; }
static u8 *scan(u8 *q, u16 n, u8 a, u8 b) __naked {     /* the first a or b, 0: none (HL, DE, stack a b) */
  (void)q; (void)n; (void)a; (void)b;
  __asm
	pop	bc
	ex	(sp), hl
	push	bc
	ld	b, h			; B = b, C = a
	ld	c, l
	pop	hl
	ex	(sp), hl		; HL = q again; the return address waits
1$:	ld	a, d
	or	e
	jr	z, 2$
	ld	a, (hl)
	cp	c
	jr	z, 3$
	cp	b
	jr	z, 3$
	inc	hl
	dec	de
	jr	1$
2$:	ld	hl, #0
3$:	ex	de, hl
	ret
  __endasm;
}
static u8 find_(Fi *f, u16 o, u16 lo_, u16 hi, u8 back) {   /* from o; inside of lo_..hi. 1 = f->s, f->e */
  u16 k, i; u8 *b = me->tb, *q; u16 a; u8 c1 = f->p[0], c2 = f->ic ? up(c1) : c1; if (f->ic) c1 = lo(c1);
  if (f->re) {                          /* line by line */
    char *l; u16 ls = OP(O_BOL, o, 0, 0), le; u16 at_; i16 r;
    for (;;) {
      con_brk(); if (intr) return 0;
      le = OP(O_EOL, ls, 0, 0); k = le - ls > 1500 ? 1500 : (u16)(le - ls);
      l = xm(k + 1); for (i = 0; i < k; i += at_) { at_ = k - i > TBUF ? TBUF : k - i; OP(O_RD, ls + i, (u8 *)l + i, at_); } l[k] = 0;
      r = -1; at_ = !back && o > ls ? (u16)(o - ls) : 0;
      while (at_ <= k && re_search((cc *)f->p, l, at_, 1 | f->ic << 1)) {
        a = ls + re_so[0]; if (back ? a > o : 0) break;
        f->s = a; f->e = ls + re_eo[0]; if (a >= lo_ && f->e <= hi && word(f) && f->e > a) { r = 1; memcpy(me->so, re_so, 40); if (!back) break; me->bs = f->s; me->be = f->e; }
        at_ = re_so[0] + 1;
      }
      xf(l);
      if (r > 0) { if (back) { f->s = me->bs; f->e = me->be; } return 1; }
      if (back) { if (!ls || ls <= lo_) return 0; ls = OP(O_BOL, ls - 1, 0, 0); } else { if (le >= hi || le >= me->w.size) return 0; ls = le + 1; }
    }
  }
  if (!back) {
    if (o < lo_) o = lo_;
    while (o + f->n <= hi) {
      con_brk(); if (intr) return 0;
      k = OP(O_RD, o, b, TBUF); if (k < f->n) return 0;
      for (q = b, i = k - f->n + 1; (q = scan(q, i - (u16)(q - b), c1, c2)) != 0; q++) {
        if (same(f, q)) { f->s = o + (u16)(q - b); f->e = f->s + f->n; if (f->e > hi) return 0; if (word(f)) return 1; OP(O_RD, o, b, TBUF); }
        if ((u16)(q - b) + 1 >= i) break;
      }
      o += i;
    }
    return 0;
  }
  if (o + f->n > hi) { if (hi < f->n) return 0; o = hi - f->n; }
  for (;;) {                            /* backwards: the last one that begins at o or before it */
    con_brk(); if (intr || o < lo_) return 0;
    a = o - lo_ > TBUF - 64 ? o - (TBUF - 64) : lo_; k = (u16)(o - a) + 1; OP(O_RD, a, b, k + f->n - 1);
    for (i = k; i; i--) if ((b[i - 1] == c1 || b[i - 1] == c2) && same(f, b + i - 1)) { f->s = a + i - 1; f->e = f->s + f->n; if (word(f)) return 1; OP(O_RD, a, b, k + f->n - 1); }
    if (a <= lo_) return 0; o = a - 1;
  }
}
static void lims(u16 *a, u16 *b) { *a = 0; *b = me->w.size; if (me->o.ssel && OP(O_BLK, 0, 0, 0)) { *a = me->w.m1; *b = me->w.m2; } }
static u16 inb(u16 o, u16 a, u16 b) {   /* outside of the block the search begins at the block's end */
  if ((a || b != me->w.size) && (o < a || o >= b)) o = me->o.sback ? b - 1 : a;
  return o;
}
static void nofound(void) { if (intr) { intr = 0; say(D_MSG, "Stopped"); } else say(D_MSG, "Search string not found"); }
static void go(Fi *f) { OP(O_GOTO, f->s, 0, 0); me->w.f1 = f->s; me->w.f2 = f->e; OP(O_SET, 0, 0, 0); OP(O_CENT, 16, 0, 0); }
static void search(u8 again, u8 all) {
  Fi f; u16 a, b, o; u16 n = 0;
  if (!prep(&f)) return;
  lims(&a, &b);
  if (all) {                            /* every line with it gets a bookmark */
    u8 nb = 0; u16 l; o = a; OP(O_CMD, C_BMF, 0, 0);
    while (find_(&f, o, a, b, 0)) { l = OP(O_LINEAT, f.s, 0, 0); if (!n) go(&f); if (nb < NBM) me->w.bm[nb++] = l; else break; me->w.nb = nb; n++; o = OP(O_EOL, f.s, 0, 0) + 1; if (o >= b) break; }
    if (n) OP(O_SET, 0, 0, 0); else nofound(); xf(f.p); return;
  }
  o = me->w.cu;
  if (again) { if (me->o.sback) { if (!o) { xf(f.p); nofound(); return; } o--; } else o++; } else if (me->o.sback && o) o--;
  if (find_(&f, inb(o, a, b), a, b, me->o.sback)) go(&f); else nofound();
  xf(f.p);
}
static void replace(u8 ask) {
  Fi f; u16 a, b, o; u16 n = 0, i, m; u8 k = 0, *rp; char *r; char t[60]; Sb sb; u8 cz = 0;
  if (!prep(&f)) return;
  lims(&a, &b); o = me->w.cu; if (me->o.sback && o) o--; o = inb(o, a, b);
  r = utfout(me->rep); OP(O_KEY, 0, 0, 0); (void)ask;
  while (find_(&f, o, a, b, me->o.sback)) {
    if (k != 1) {
      go(&f); me_scr(S_DRAW, 0); me->arow = (u8)(me->w.cl - me->w.tl);
      m = f.e - f.s > 40 ? 40 : (u16)(f.e - f.s); OP(O_RD, f.s, me->tb, m); me->tb[m] = 0; for (i = 0; i < m; i++) if (me->tb[i] < 32) me->tb[i] = ' '; memcpy(t, me->tb, m + 1); { char *z = sdup(t); utfin(z); me->msg[0] = '"'; strcpy(me->msg + 1, z); strcat(me->msg, "\""); xf(z); }
      k = me_dlg(D_CONF, 0); if (k == 3) { cz = 1; break; }
      if (k == 2) { if (me->o.sback) { if (!f.s) break; o = f.s - 1; } else o = f.s + 1; k = 0; continue; }
    }
    if (f.re) {                         /* \1 ... the brackets, \0 everything */
      u16 ls = OP(O_BOL, f.s, 0, 0); char *q; sb_init(&sb);
      for (q = r; *q; q++) if (*q == '\\' && isdg(q[1])) { u8 d = *++q - '0'; u16 s = me->so[d], e = me->so[10 + d]; if (s != 0xFFFF && e > s) for (; s < e; s++) { OP(O_RD, ls + s, me->cell2, 1); sb_c(&sb, (char)me->cell2[0]); } }
        else if (*q == '\\' && q[1]) { q++; sb_c(&sb, *q == 'n' ? '\n' : *q == 't' ? '\t' : *q); } else sb_c(&sb, *q);
      m = sb.n; rp = (u8 *)sb_done(&sb);
    } else { rp = (u8 *)r; m = strlen(r); }
    OP(O_GOTO, f.s, 0, 0);             /* first the new text: without memory for it the old one stays */
    if (m && !OP(O_INS, f.s, rp, m)) { cz = 1; if (f.re) xf(rp); break; }
    OP(O_DEL, f.s + m, 0, f.e - f.s); b -= f.e - f.s;
    b += m; OP(O_GOTO, f.s + m, 0, 0); n++; if (f.re) xf(rp);
    if (me->o.sback) { if (!f.s) break; o = f.s - 1; } else o = f.s + m;
    con_brk(); if (intr) break;
  }
  me->w.f1 = me->w.f2 = 0; OP(O_SET, 0, 0, 0); xf(r); xf(f.p); OP(O_CENT, 16, 0, 0);
  if (n) { if (!cz || k == 1) { intr = 0; ltoa10(n, me->msg); strcat(me->msg, " replacements made"); me_scr(S_DRAW, 0); me_dlg(D_MSG, 0); } } else if (!cz) nofound();
}
/* the word at the cursor (heap), its beginning; back: only what stands before the cursor */
static char *wordat(u16 *s, u8 back) {
  u16 a = me->w.cu, b = a; char *t; u16 n;
  while (a && wch(a - 1) && b - a < 60) a--; if (!back) while (wch(b) && b - a < 60) b++;
  n = (u16)(b - a); t = xm(n + 1); if (n) OP(O_RD, a, (u8 *)t, n); t[n] = 0; *s = a; return t;
}
static void complete(void) {            /* ESC TAB: the words of the text that begin so */
  u16 s, o = 0; char *w = wordat(&s, 1), *t; Fi f; Vec v; u16 i; u8 n = strlen(w); u16 k;
  if (!n) { xf(w); return; }
  f.p = (u8 *)w; f.n = n; f.re = f.ic = f.wd = 0; vec_init(&v);
  while (v.n < 40 && heap_free() > 2500 && find_(&f, o, 0, me->w.size, 0)) {
    o = f.s + n; if (f.s == s || (f.s && wch(f.s - 1))) continue;
    while (wch(o) && o - f.s < 60) o++;
    k = (u16)(o - f.s); if (k <= n) continue; t = xm(k + 1); OP(O_RD, f.s, (u8 *)t, k); t[k] = 0;
    for (i = 0; i < v.n && !eq(v.v[i], t); i++) ; if (i < v.n) xf(t); else vec_add(&v, t);
  }
  intr = 0;
  if (v.n) {
    vec_sort(&v, 0); strcpy(me->in, "Completion"); k = v.n == 1 ? 0 : me_dlg(D_WLIST, &v);
    if (k != 0xFFFF) { t = v.v[k] + n; i = strlen(t); memcpy(me->tb, t, i); OP(O_KEY, 0, 0, 0); if (OP(O_INS, me->w.cu, me->tb, i)) OP(O_GOTO, me->w.cu + i, 0, 0); }
  }
  vec_free(&v); xf(w);
}
/* ---- the declaration of the word at the cursor: here, then in the files of this directory that end so */
static u8 isdecl(char *l, char *w, u8 lang) {
  u8 n = strlen(w); char *q = l; while (isws((u8)*q)) q++;
  if (lang == 1) { for (q = l; *q; q++) if (up((u8)*q) == 'D' && up((u8)q[1]) == 'E' && up((u8)q[2]) == 'F' && q[3] == ' ') return !strncmp(q + 4, w, n) && !isid((u8)q[4 + n]); return 0; }
  if (lang == 3) { if (!strncmp(q, "function ", 9)) q += 9; else { if (strncmp(q, w, n)) return 0; q += n; while (*q == ' ') q++; return *q == '('; } return !strncmp(q, w, n) && !isid((u8)q[n]); }
  if (lang == 2) return !strncmp(l, w, n) && !isid((u8)l[n]);
  return !strncmp(l, w, n) && !isid((u8)l[n]);
}
static void jpush(void) { char *t; char n[12]; if (me->nj == 8) { xf(me->jv[0]); memmove(me->jv, &me->jv[1], 14); me->nj--; } ltoa10((i32)me->w.cl + 1, n); t = xkeep(xm(strlen(n) + strlen(me->w.name) + 2)); strcpy(t, n); strcat(t, ";"); strcat(t, me->w.name); me->jv[me->nj++] = t; }
static void jump(u8 fwd) {              /* back to where the search for a declaration began, and there again */
  char *t; u8 i = me->ji;
  if (fwd) { if (i + 1 >= me->nj) return; i++; } else { if (i == me->nj) { u8 k = me->nj; if (!k) return; jpush(); i = me->nj - 1; } if (!i) return; i--; }
  me->ji = i; t = me->jv[i]; { u16 l = (u16)atol_(t); strcpy(me->in, strchr(t, ';') + 1); me_x(C_LOADF, l); }
}
static void decl(void) {
  u16 s, o = 0; char *w = wordat(&s, 0), *l; Fi f; u16 k; u8 n = strlen(w), lang = me->w.lang; cc *x;
  if (!n) { xf(w); return; }
  f.p = (u8 *)w; f.n = n; f.re = f.ic = 0; f.wd = 1;
  while (me->ji < me->nj) xf(me->jv[--me->nj]);
  while (find_(&f, o, 0, me->w.size, 0)) {
    o = f.s + n; s = OP(O_BOL, f.s, 0, 0); k = OP(O_RD, s, me->tb, 200); me->tb[k] = 0; { u16 i = lfscan((cc *)me->tb, k); me->tb[i] = 0; }
    if (isdecl((char *)me->tb, w, lang)) { jpush(); me->ji = me->nj; go(&f); xf(w); return; }
  }
  intr = 0; x = strchr(basen(me->w.name), '.');
  if (x) {
    Vec v; u16 i, ln; Str *st; Sb b; u8 dn = basen(me->w.name) - me->w.name; char *me_ = sdup(me->w.name);
    sb_init(&b); sb_sn(&b, me_, dn); sb_s(&b, "*"); sb_s(&b, x); vec_init(&v); glob(sb_done(&b), &v);
    for (i = 0; i < v.n && !intr; i++) {
      if (eq(v.v[i], me_) || !(st = str_open(v.v[i], 0))) continue;
      for (ln = 1; (l = sgets_(st)) != 0; ln++) { u8 y = isdecl(l, w, lang); xf(l); if (y) { str_close(st); jpush(); me->ji = me->nj; strncpy(me->in, v.v[i], 75); me_x(C_LOADF, ln); vec_free(&v); xf(me_); xf(w); return; } }
      str_close(st); con_brk();
    }
    vec_free(&v); xf(me_); intr = 0;
  }
  xf(w); say(D_MSG, "The declaration was not found");
}
/* ---- a paragraph is filled up to the wished length ------------------------- */
static u8 blank(u16 ls) { u8 n = (u8)OP(O_RD, ls, me->cell2, 80), i; for (i = 0; i < n; i++) { if (me->cell2[i] == '\n') return 1; if (me->cell2[i] != ' ' && me->cell2[i] != '\t') return 0; } return n < 80; }
static u16 indw(u16 ls, u8 *n) {         /* the width of the blanks before the text of a line; n: their number */
  u8 k = (u8)OP(O_RD, ls, me->cell2, 80), i, ts = me->o.tabsp; u16 x = 0;
  for (i = 0; i < k; i++) if (me->cell2[i] == '\t') x += ts - x % ts; else if (me->cell2[i] == ' ') x++; else break;
  *n = i; return x;
}
static u8 item(u16 ls) {                /* the line begins with a sign that makes it one of a list: it is not joined to the one above */
  u8 *b = me->cell2, n = (u8)OP(O_RD, ls, b, 3); b[n] = 0;
  if ((*b == '.' || *b == '-') && b[1] == *b && b[2] == *b) return 0;
  return n && strchr("-+*\\,.;:&>", *b) != 0;
}
/* typed: the line became too long while somebody typed. The blanks between the words stay, only the one before the first word of a new line goes */
static void para(u8 typed) {
  u16 a = OP(O_BOL, me->w.cu, 0, 0), b, c = me->w.cu, z, k, ind = 0; char *t, *q, *d, *o, *e, *p; u16 n, x, sc, co, w = me->o.wlen, nx; u8 nb, i1, first = 1, same_ = 1, ts = me->o.tabsp;
  if (w < 2 || blank(a)) return;
  b = OP(O_EOL, c, 0, 0);
  while (b < me->w.size && !blank(b + 1) && (typed || !item(b + 1))) b = OP(O_EOL, b + 1, 0, 0);
  while (a && (z = OP(O_BOL, a - 1, 0, 0), !blank(z)) && (typed || !item(z))) a = z;
  if (b - a > 4000 || heap_big() < (u16)(b - a) * 2 + 1000) { if (!typed) say(D_ERR, "The paragraph is too long"); return; }
  for (z = a; z < b; z = OP(O_EOL, z, 0, 0) + 1) {        /* are all lines as far from the edge? */
    k = indw(z, &nb); if (first) { ind = k; first = 0; } else if (k != ind) same_ = 0;
    if (typed && (item(z) || (z > a && nb))) return;
  }
  if (!same_) ind = 0;
  t = xm(b - a + 1); d = t; sc = 0; n = 0;
  for (z = a; z <= b; z = k + 1) {      /* the lines behind each other */
    k = OP(O_EOL, z, 0, 0); if (ind) { indw(z, &nb); z += nb; if (z > k) z = k; }
    if (c >= z) sc = (u16)(d - t) + (c - z);
    if (z > a && d > t) d[-1] = ' ';
    while (z < k) { x = k - z > TBUF ? TBUF : k - z; OP(O_RD, z, (u8 *)d, x); d += x; z += x; }
    *d++ = '\n'; if (k >= b) break;
  }
  e = d - 1; *e = 0; if (sc > (u16)(e - t)) sc = e - t;
  k = w > ind + 8 ? w - ind : 8;
  for (q = t, n = 0; ; q = p) {         /* where the lines end */
    for (p = q, x = 0; p < e; p++) { nx = *p == '\t' ? x + ts - x % ts : ((u8)*p & 0xC0) == 0x80 ? x : x + 1; if (nx > k) break; x = nx; }
    if (p >= e) break;
    if (*p != ' ' && *p != '\t') { while (p > q && p[-1] != ' ' && p[-1] != '\t') p--; if (p == q) while (p < e && *p != ' ' && *p != '\t') p++; }
    while (p < e && (*p == ' ' || *p == '\t')) p++;
    if (p >= e) break;
    p[-1] = '\n'; n++;
  }
  i1 = me->o.fill ? 0 : ind / ts; nb = (u8)(ind - i1 * ts); if (ind > 200) nb = 0;
  o = d = xm((u16)(e - t) + (n + 1) * (i1 + nb) + 2); co = 0; x = 1;
  for (q = t; ; q++) {
    if (x) { memset(d, '\t', i1); d += i1; memset(d, ' ', nb); d += nb; x = 0; }
    if ((u16)(q - t) == sc) co = d - o;
    if (q >= e) break;
    if ((*d++ = *q) == '\n') x = 1;
  }
  xf(t); n = d - o; t = 0;
  for (k = b - a, z = 0, x = n == k; x && z < k; z += TBUF) { u16 m = k - z > TBUF ? TBUF : k - z; OP(O_RD, a + z, me->tb, m); if (memcmp(o + z, me->tb, m)) x = 0; }
  if (x) { xf(o); return; }
  if (!typed) OP(O_KEY, 0, 0, 0);
  { u16 m1 = me->w.m1, m2 = me->w.m2; u8 mk = me->w.mk;
  OP(O_GOTO, a, 0, 0); OP(O_DEL, a, 0, b - a); { u16 i, m; for (i = 0; i < n; i += m) { m = n - i > TBUF ? TBUF : n - i; memcpy(me->tb, o + i, m); if (!OP(O_INS, a + i, me->tb, m)) break; } }
  OP(O_GOTO, a + co, 0, 0); xf(o);
  me->w.left = 0; me->w.mk = mk; me->w.m1 = m1 > me->w.size ? me->w.size : m1; me->w.m2 = m2 > me->w.size ? me->w.size : m2; }       /* (the block keeps its place) */
}
/* ---- macros: mcedit.mac, a line: the key, then the recorded keys (numbers) ---- */
static void macsv(void) { char *t = own(fmac), n[6]; Str *s = str_open(t, 1); u8 i, k; xf(t); if (!s) { saye(fmac); return; } for (i = 0; i < me->nm; i++) { u8 *q = me->mp[i]; ltoa10(me->mk_[i], n); sputn(s, n, strlen(n)); for (k = 1; k <= q[0]; k++) { sputc(s, ' '); ltoa10(q[k], n); sputn(s, n, strlen(n)); } sputc(s, '\n'); } str_close(s); }
static void macls(void) {
  char *t = own(fmac), *l, *q; Str *s = str_open(t, 0); xf(t); if (!s) return;
  while ((l = sgets_(s)) != 0) { u8 *b = xm(66), n = 0; q = l; if (isdg(*q) && me->nm < NMAC) { me->mk_[me->nm] = (u8)atol_(q); while (isdg(*q)) q++; while (*q == ' ' && n < 64) { q++; b[++n] = (u8)atol_(q); while (isdg(*q)) q++; } b[0] = n; { u8 *c = xkeep(xm(n + 1)); memcpy(c, b, n + 1); me->mp[me->nm++] = c; } } xf(b); xf(l); }
  str_close(s);
}
static i16 mkey(u8 d) { i16 c; me_dlg(d, 0); c = con_key(); me_dlg(D_UNDER, 0); if (intr) { intr = 0; return 27; } return c; }
static void macdel(u8 k) { u8 i; for (i = 0; i < me->nm; i++) if (me->mk_[i] == k) { xf(me->mp[i]); me->nm--; memmove(&me->mk_[i], &me->mk_[i + 1], me->nm - i); memmove(&me->mp[i], &me->mp[i + 1], (me->nm - i) * 2); return; } }
static void macro(void) {
  i16 c; u8 *b;
  if (!me->rec) { me->rec = 1; me->nmac = 0; return; }
  me->rec = 0; if (me->nmac) me->nmac--; if (!me->nmac) return;
  c = mkey(D_MACRO); if (c == 27 || c == 13) return;
  macdel((u8)c); if (me->nm >= NMAC) { say(D_ERR, "There are too many macros"); return; }
  b = xkeep(xm(me->nmac + 1)); b[0] = me->nmac; memcpy(b + 1, me->mac, me->nmac); me->mk_[me->nm] = (u8)c; me->mp[me->nm++] = b; macsv();
}
/* ---- the options ------------------------------------------------------------- */
static void optls(void) {
  static const u8 df[] = { 0, 1, 0, 0, 8, 0, 1, 1, 1, 1, 1, 0, 1, 0, 1, 72, 1, 0, 0, 0, 0, 0, 0 };
  char *t = own(fini), *l, *q; Str *s = str_open(t, 0); u8 i; xf(t);
  memcpy(&me->o, df, sizeof(df)); strcpy(me->o.bext, "bak");
  if (!s) return;
  while ((l = sgets_(s)) != 0) { if (!memcmp(l, "options", 7)) for (i = 0, q = l + 7; i < sizeof(df) && *q == ' '; i++) { q++; ((u8 *)&me->o)[i] = (u8)atol_(q); while (isdg(*q)) q++; } else if (!memcmp(l, "backup ", 7)) { l[10] = 0; strcpy(me->o.bext, l + 7); } xf(l); }
  str_close(s); if (!me->o.tabsp) me->o.tabsp = 8;
}
static void optsv(void) {
  char *t = own(fini), n[6]; Str *s = str_open(t, 1); u8 i; xf(t); if (!s) { saye(fini); return; }
  sputn(s, "options", 7); for (i = 0; i < 23; i++) { sputc(s, ' '); ltoa10(((u8 *)&me->o)[i], n); sputn(s, n, strlen(n)); }
  sputn(s, "\nbackup ", 8); sputn(s, me->o.bext, strlen(me->o.bext)); sputc(s, '\n'); str_close(s); say(D_MSG, "Setup saved to mcedit.ini");
}
u16 BANKED(me_y)(u8 c, u16 a) {         /* as me_x */
  u8 r = 1;
again:
  switch (c) {
  case C_FIND: { u8 d = me_dlg(D_SEARCH, 0); if (d < 2) search(0, d); break; }
  case C_AGAIN: if (!me->pat[0]) { c = C_FIND; goto again; } search(1, 0); break;
  case C_REPL: if (me_dlg(D_REPL, 0) == 0) replace(1); break;
  case C_RAGAIN: if (!me->pat[0]) { c = C_REPL; goto again; } replace(1); break;
  case C_DECL: decl(); break;
  case C_DBACK: jump(0); break;
  case C_DFWD: jump(1); break;
  case C_MACRO: macro(); break;
  case C_DELM: { i16 k = mkey(D_DELM); if (k != 27) { macdel((u8)k); macsv(); } break; }
  case C_REPT: if (!me->rec) { me->rec = 2; me->nmac = 0; } else { me->rec = 0; if (me->nmac) me->nmac--; strcpy(me->in, "1"); if (me->nmac && !me_dlg(D_REPT, 0)) { me->reps = (u8)atol_(me->in); if (me->reps) { me->reps--; me->play = 1; } } } break;
  case C_PARA: para((u8)a); break;
  case C_COMPL: complete(); break;
  case C_SETUP: optsv(); r = 0; break;
  case C_OPTS: optls(); macls(); break;
  }
  return r;
}
#endif
