/* awk: numbers, printf and the functions. Numbers are decimal: 9-10 digits and an exponent, whole numbers are exact to 2^31 */
#define AWK_2
#include "awk.h"
static void aerr(cc *m, cc *w) { errs("awk", m, w); ak_die(); }
static void setn(Val *v, i32 n) { v->t = T_NUM; v->n.m = n; v->n.e = 0; }
static void sets(Val *v, char *s) { v->t = T_STR; v->s = s; }           /* takes s */
static char *str(Val *v) { return str_(v, s_cfmt); }
static void evs(N *n, Val *v) { eval(n, v); str(v); }
static char *cstr(char *a, u16 n) { char *t = xm(n + 1); memcpy(t, a, n); t[n] = 0; return t; }
/* ---- numbers ------------------------------------------------------- */
#define NMAX 2147483647L
static void nset(Num *r, i32 v) { r->m = v; r->e = 0; }
static void norm_(Num *r) {
  i32 q;
  if (!r->m) { r->e = 0; return; }
  while (r->e < 0) { q = r->m / 10; if (q * 10 != r->m) break; r->m = q; r->e++; }
  while (r->e > 0 && r->m <= 214748364L && r->m >= -214748364L) { r->m *= 10; r->e--; }
}
static void shr(Num *r) { r->m = (r->m + (r->m < 0 ? -5 : 5)) / 10; r->e++; }   /* one digit less */
static void nadd(Num *a, Num *b) {      /* a += b */
  Num t, *x = a, *y; i32 s;
  t = *b; y = &t;
  if (!x->m) { *a = t; return; }
  if (!y->m) return;
  if (x->e < y->e) { x = &t; y = a; }
  while (x->e > y->e && x->m <= 214748364L && x->m >= -214748364L) { x->m *= 10; x->e--; }
  while (x->e > y->e && y->m) shr(y);
  y->e = x->e;
  s = (i32)((u32)x->m + (u32)y->m);
  if ((x->m < 0) == (y->m < 0) && (s < 0) != (x->m < 0)) { shr(x); shr(y); s = x->m + y->m; }
  a->m = s; a->e = x->e; norm_(a);
}
static union { u32 l[2]; u8 b[8]; } mp; static u32 my;
#ifdef HOST
static void mul64(void) { uint64_t r = (uint64_t)mp.l[0] * my; mp.l[0] = (u32)r; mp.l[1] = (u32)(r >> 32); }
static u8 div10(void) { uint64_t r = (uint64_t)mp.l[1] << 32 | mp.l[0]; u8 k = (u8)(r % 10); r /= 10; mp.l[0] = (u32)r; mp.l[1] = (u32)(r >> 32); return k; }
#else
static void mul64(void) __naked {       /* mp (64 bits) = the low half of mp * my */
  __asm
	ld	b, #32
1$:	ld	a, (_mp)
	rrca
	jr	nc, 2$
	ld	hl, (_mp + 4)
	ld	de, (_my)
	add	hl, de
	ld	(_mp + 4), hl
	ld	hl, (_mp + 6)
	ld	de, (_my + 2)
	adc	hl, de
	ld	(_mp + 6), hl
2$:	ld	hl, #_mp + 7
	ld	c, #8
3$:	rr	(hl)
	dec	hl
	dec	c
	jr	nz, 3$
	djnz	1$
	ret
  __endasm;
}
static u8 div10(void) __naked {         /* mp = mp / 10, the remainder */
  __asm
	ld	hl, #_mp + 7
	ld	e, #8
	xor	a, a
1$:	ld	b, #8
2$:	sla	(hl)
	rla
	cp	#10
	jr	c, 3$
	sub	#10
	inc	(hl)
3$:	djnz	2$
	dec	hl
	dec	e
	jr	nz, 1$
	ret
  __endasm;
}
#endif
static void nmul(Num *a, Num *b) {
  u8 ng = 0, rd = 0; i32 x = a->m;
  if (x < 0) { x = -x; ng = 1; }
  mp.l[0] = x; mp.l[1] = 0; x = b->m;
  if (x < 0) { x = -x; ng ^= 1; }
  my = x; a->e += b->e;
  mul64();
  while (mp.l[1] || mp.b[3] & 0x80) { rd = div10(); a->e++; }
  x = mp.l[0]; if (rd >= 5 && x < NMAX) x++;
  a->m = ng ? -x : x; norm_(a);
}
static void ndiv(Num *a, Num *b) {
  u32 x = a->m < 0 ? -a->m : a->m, y = b->m < 0 ? -b->m : b->m, q, r; u8 ng = (a->m < 0) != (b->m < 0); i16 e = a->e - b->e;
  if (!y) aerr("division by zero", 0);
  q = x / y; r = x % y;
  if (r && y > 400000000UL) { y = (y + 5) / 10; e--; q = x / y; r = x % y; }
  while (r && q < 200000000UL) { r *= 10; q = q * 10 + r / y; r %= y; e--; }
  if (r * 2 >= y && r && q < (u32)NMAX) q++;
  a->m = ng ? -(i32)q : (i32)q; a->e = e; norm_(a);
}
static void trunc_(Num *a) { while (a->e < 0) { a->m /= 10; a->e++; } norm_(a); }
static i32 ntoi(Num *a) { Num t; t = *a; trunc_(&t); return t.e > 0 ? (t.m < 0 ? -NMAX - 1 : NMAX) : t.m; }
static void nmod(Num *a, Num *b) {
  Num x, y; x = *a; y = *b;
  if (!y.m) aerr("division by zero", "in %");
  while (x.e > y.e && x.m <= 214748364L && x.m >= -214748364L) { x.m *= 10; x.e--; }
  while (y.e > x.e && y.m <= 214748364L && y.m >= -214748364L) { y.m *= 10; y.e--; }
  if (x.e == y.e) { a->m = x.m % y.m; a->e = x.e; norm_(a); return; }
  if (x.e < y.e) return;                /* a is much less */
  x = *a; ndiv(&x, b); trunc_(&x); nmul(&x, b); x.m = -x.m; nadd(a, &x);
}
static i8 ncmp(Num *a, Num *b) {
  Num t;
  if (a->e == b->e) return a->m < b->m ? -1 : a->m > b->m;
  t = *b; t.m = -t.m; nadd(&t, a);
  return t.m < 0 ? -1 : t.m > 0;
}
/* ---- functions of numbers: short series */
static void k_(Num *r, i32 m, i16 e) { r->m = m; r->e = e; }
static void series(Num *r, Num *x2, Num *t, u8 k, u8 st, u8 odd) {      /* r += t * x2 / (k * ..) ... until nothing changes */
  Num d, o;
  for (; k < 60; k += st) {
    nmul(t, x2);
    if (odd) { o = *t; nset(&d, k); ndiv(&o, &d); }                     /* x^k / k */
    else { nset(&d, st == 1 ? k : (i32)k * (k - 1)); ndiv(t, &d); o = *t; }      /* x^k / k! */
    d = *r; nadd(r, &o);
    if (!o.m || (d.m == r->m && d.e == r->e)) break;
  }
}
static void nlog(Num *a) {
  Num f, g, t, x2; i16 k = 0; i32 m = a->m;
  if (m <= 0) aerr("log", "bad argument");
  f = *a; while (m >= 10) { m /= 10; k++; }
  f.e = -k; k += a->e; if (m >= 3) { f.e--; k++; }
  nset(&g, -1); t = f; nadd(&t, &g); g.m = 1; nadd(&f, &g); ndiv(&t, &f);       /* (f - 1) / (f + 1) */
  x2 = t; nmul(&x2, &t); f = t; series(&f, &x2, &t, 3, 2, 1);
  nset(&g, 2); nmul(&f, &g);
  nset(a, k); k_(&g, 230258509L, -8); nmul(a, &g); nadd(a, &f);
}
static void nexp(Num *a) {
  Num g, k, t, o; i16 e;
  k_(&g, 230258509L, -8); k = *a; ndiv(&k, &g); trunc_(&k); e = (i16)ntoi(&k);
  if (e > 300) aerr("exp", "too big"); if (e < -300) { nset(a, 0); return; }
  k.m = -k.m; nmul(&k, &g); nadd(a, &k);
  nset(&t, 1); o = *a; *a = t; series(a, &o, &t, 1, 1, 0);
  a->e += e; norm_(a);
}
static void nsin(Num *a, u8 c) {        /* c: cosine */
  Num p2, k, t, x2;
  k_(&p2, 628318531L, -8); nmod(a, &p2);
  t = *a; x2 = t; nmul(&x2, &t); x2.m = -x2.m;
  if (c) { nset(&t, 1); *a = t; }
  series(a, &x2, &t, c ? 2 : 3, 2, 0);
}
static void natan(Num *y, Num *x) {     /* y = atan2(y, x) */
  Num pi, t, x2, h; u8 ny = y->m < 0, nx = x->m < 0, sw = 0, k = 0;
  if (!y->m && !x->m) return;
  k_(&pi, 314159265L, -8);
  if (ny) y->m = -y->m; if (nx) x->m = -x->m;
  if (ncmp(y, x) > 0) { t = *y; *y = *x; *x = t; sw = 1; }
  ndiv(y, x); t = *y; k_(&h, 4, -1);
  if (ncmp(&t, &h) > 0) {               /* atan t = pi/4 + atan((t-1)/(t+1)) */
    k = 1; h = t; nset(&x2, 1); nadd(&h, &x2); x2.m = -1; nadd(&t, &x2); ndiv(&t, &h);
  }
  *y = t; x2 = t; nmul(&x2, &t); x2.m = -x2.m; series(y, &x2, &t, 3, 2, 1);
  k_(&h, 785398163L, -9);
  if (k) nadd(y, &h);
  if (sw) { y->m = -y->m; h = pi; nset(&t, 2); ndiv(&h, &t); nadd(y, &h); }
  if (nx) { y->m = -y->m; nadd(y, &pi); }
  if (ny) y->m = -y->m;
}
static void nsqrt(Num *a) {
  Num r, t, h, o; i32 m = a->m; i16 e = a->e; u8 i;
  if (m < 0) aerr("sqrt", "negative argument");
  if (!m) return;
  while (m >= 10) { m /= 10; e++; }
  k_(&r, 3, e >> 1); norm_(&r); k_(&h, 5, -1);
  for (i = 0; i < 12; i++) { o = r; t = *a; ndiv(&t, &r); nadd(&r, &t); nmul(&r, &h); if (r.m == o.m && r.e == o.e) break; }
  /* the last digit may be off: 4 instead of 4.00000001 */
  t = r; while (t.m > 99999999L) shr(&t); norm_(&t); o = t; nmul(&t, &o); if (t.m == a->m && t.e == a->e) r = o;
  *a = r;
}
static void npow(Num *a, Num *b) {
  Num r, x; i32 n;
  if (b->e >= 0) {
    n = ntoi(b); nset(&r, 1); x = *a;
    if (n < 0) { n = -n; if (!x.m) aerr("division by zero", 0); }
    while (n) { if (n & 1) nmul(&r, &x); n >>= 1; if (n) nmul(&x, &x); if (x.e > 1000 || x.e < -1000) break; }
    if (b->m < 0) { nset(a, 1); ndiv(a, &r); } else *a = r;
  } else if (a->m) { nlog(a); nmul(a, b); nexp(a); }
}
/* the text of a number as printf %f %e %g; pr: the precision */
static void fmtnum(Sb *b, Num *v, char c, i16 pr, u8 alt) {
  char t[14]; i16 L, pt, k, i; u8 st = 0; char z = c | 32;
  ltoa10(v->m < 0 ? -v->m : v->m, t + 1); t[0] = '0'; if (v->m < -NMAX) strcpy(t + 1, "2147483648");
  L = strlen(t + 1); pt = v->m ? L + v->e : 1;
  k = z == 'f' ? pt + pr : z == 'e' ? pr + 1 : pr ? pr : 1;
  if (k < 0) { t[1] = '0'; L = 1; pt = v->m ? pt : 1; for (i = 1; t[i]; i++) t[i] = '0'; if (z == 'f') pt = 1; }
  else if (k < L) {
    char *q = t + 1 + k; u8 up_ = *q > '5';
    if (*q == '5') { char *w = q + 1; while (*w == '0') w++; up_ = 1;
      if (!*w && !(q[-1] & 1)) { i32 f = v->m; for (i = v->e; i < 0 && f % 5 == 0; i++) f /= 5; up_ = i < 0; } }        /* (a half to the even digit, but only an exact one) */
    while (*q) *q++ = '0';
    if (up_) { q = t + k; while (*q == '9') *q-- = '0'; ++*q; }
  }
  { char *d = t + 1; if (t[0] != '0') { d = t; pt++; L++; }
    if (z == 'g') { pr = pr ? pr : 1; if (pt - 1 < -4 || pt > pr) { z = 'e'; pr--; c -= 2; } else { z = 'f'; pr -= pt; } st = !alt; }
    if (z == 'f') { if (pt <= 0) sb_c(b, '0'); for (i = 0; i < pt; i++) sb_c(b, i < L ? d[i] : '0'); i = pt; }
    else { sb_c(b, d[0]); i = 1; }
    if (pr > 0 || alt) sb_c(b, '.');
    for (; pr > 0; pr--, i++) sb_c(b, i >= 0 && i < L ? d[i] : '0');
    if (st) {                           /* %g: no zeros at the end */
      for (k = b->n - 1; k >= 0 && b->p[k] == '0'; k--) ;
      for (i = k; i >= 0 && isdg((u8)b->p[i]); i--) ;
      if (i >= 0 && b->p[i] == '.') b->n = b->p[k] == '.' ? k : k + 1;
    }
    if (z == 'e') { pt--; sb_c(b, c); if (pt < 0) { sb_c(b, '-'); pt = -pt; } else sb_c(b, '+'); if (pt < 10) sb_c(b, '0'); sb_n(b, pt); }
  }
}
void BANKED(ak_num)(cc **s, Num *r) {   /* digits, a dot, an exponent */
  cc *q = *s, *z; i32 m = 0; i16 e = 0; u8 dot_ = 0, any = 0; i16 x;
  for (;; q++) {
    if (isdg((u8)*q)) {
      any = 1;
      if (m < 214748364L || (m == 214748364L && *q < '8')) { m = m * 10 + (*q - '0'); if (dot_) e--; } else if (!dot_) e++;
    } else if (*q == '.' && !dot_) dot_ = 1;
    else break;
  }
  r->m = 0; r->e = 0;
  if (!any) return;
  if ((*q | 32) == 'e') {
    z = q + 1; if (*z == '-' || *z == '+') z++;
    if (isdg((u8)*z)) { for (x = 0; isdg((u8)*z); z++) if (x < 1000) x = x * 10 + (*z - '0'); e += q[1] == '-' ? -x : x; q = z; }
  }
  r->m = m; r->e = e; norm_(r); *s = q;
}
u8 BANKED(ak_looks)(cc *s, Num *r) {        /* a number, with blanks around it; r: its value or that of the beginning */
  cc *q; u8 ng = 0, k;
  while (isws((u8)*s)) s++;
  if (*s == '-' || *s == '+') ng = *s++ == '-';
  q = s; ak_num(&q, r); k = q != s;
  if (ng) r->m = -r->m;
  while (isws((u8)*q)) q++;
  return k && !*q;
}
static void num(Val *v, Num *r) { if (v->t == T_NUM) *r = v->n; else if (v->t == T_STR || v->t == T_IN) looks(v->s, r); else nset(r, 0); }
static char *nstr(Num *n, Sym *f) {
  char t[12];
  if (!n->e) { ltoa10(n->m, t); return sdup(t); }
  if (n->e > 0 && n->e < 8) { Sb b; sb_init(&b); if (n->m < 0) sb_c(&b, '-'); fmtnum(&b, n, 'f', 0, 0); return sb_done(&b); }
  return fmtv(f && (f->v.t == T_STR || f->v.t == T_IN) ? f->v.s : "%.6g", 0, n);
}
/* the text of a value; the value keeps it */
char *BANKED(ak_str)(Val *v, Sym *f) {
  if (v->t == T_NUM) sets(v, nstr(&v->n, f)); else if (v->t != T_STR && v->t != T_IN) sets(v, sdup(""));
  return v->s;
}
char *BANKED(ak_sstr)(Sym *s) {          /* the text of a variable (heap) */
  if (s->v.t == T_NUM) str_(&s->v, s_cfmt); else if (s->v.t == T_UN) sets(&s->v, sdup("")); else return s->v.s;
  s->v.t = T_IN; return s->v.s;
}
static void evn(N *n, Num *r) { Val v; eval(n, &v); num(&v, r); vfree(&v); }
static i32 evi(N *n) { Num r; evn(n, &r); return ntoi(&r); }
i32 BANKED(ak_toi)(Val *v) { Num r; num(v, &r); vfree(v); return ntoi(&r); }
/* ---- printf */
char *BANKED(ak_fmtv)(cc *f, N *l, Num *one) {      /* the values: l, or one number */
  Sb b, x; Val v; Num n; i16 w, pr; u8 left, zero, alt, k; char plus, c, *s;
  sb_init(&b);
  for (; *f; f++) {
    if (*f != '%') { sb_c(&b, *f); continue; }
    if (*++f == '%') { sb_c(&b, '%'); continue; }
    left = zero = alt = 0; plus = 0; w = 0; pr = -1;
    for (; ; f++) { if (*f == '-') left = 1; else if (*f == '0') zero = 1; else if (*f == '+') plus = '+'; else if (*f == ' ') { if (!plus) plus = ' '; } else if (*f == '#') alt = 1; else break; }
    if (*f == '*') { f++; if (l) { w = (i16)evi(l); l = l->d; } if (w < 0) { left = 1; w = -w; } } else while (isdg((u8)*f)) w = w * 10 + (*f++ - '0');
    if (*f == '.') { f++; pr = 0; if (*f == '*') { f++; if (l) { pr = (i16)evi(l); l = l->d; } } else while (isdg((u8)*f)) pr = pr * 10 + (*f++ - '0'); }
    while (*f == 'l' || *f == 'h') f++;
    c = *f; if (!c) break;
    if (w > 1000 || pr > 1000) aerr("printf", "too wide");
    v.t = T_UN;
    if (one) { v.t = T_NUM; v.n = *one; } else if (l) { eval(l, &v); l = l->d; } else aerr("printf", "not enough values");
    sb_init(&x);
    if (c == 's') { s = str(&v); if (pr < 0) sb_s(&x, s); else for (; *s && pr; pr--) sb_c(&x, *s++); zero = 0; }
    else if (c == 'c') { if (v.t == T_NUM) sb_c(&x, (char)ntoi(&v.n)); else if (v.t != T_UN) sb_c(&x, *v.s); zero = 0; }
    else {
      num(&v, &n);
      if (strchr("dixXou", c)) {
        char t[12]; u32 u; u8 i = 11, d, bs = c == 'o' ? 8 : (c | 32) == 'x' ? 16 : 10;
        trunc_(&n); if (n.m < 0) { sb_c(&x, '-'); n.m = -n.m; } else if (plus && bs == 10) sb_c(&x, plus);
        k = (u8)x.n;
        if (n.e) fmtnum(&x, &n, 'f', 0, 0);
        else {
          u = n.m; t[11] = 0;
          if (alt && bs == 16 && u) { sb_c(&x, '0'); sb_c(&x, c); k = (u8)x.n; }
          if (bs == 10) { ltoa10(n.m, t); i = 0; } else do { d = (u8)(u % bs); u /= bs; t[--i] = d < 10 ? '0' + d : (c == 'X' ? 'A' : 'a') - 10 + d; } while (u);
          for (d = strlen(t + i); d < pr; d++) sb_c(&x, '0');
          sb_s(&x, t + i);
        }
        if (pr >= 0) zero = 0;
      } else if (strchr("fFeEgG", c)) {
        if (n.m < 0) { sb_c(&x, '-'); n.m = -n.m; } else if (plus) sb_c(&x, plus);
        k = (u8)x.n; fmtnum(&x, &n, c == 'F' ? 'f' : c, pr < 0 ? 6 : pr, alt);
      } else { sb_c(&x, '%'); sb_c(&x, c); }
    }
    vfree(&v);
    pr = x.n; s = sb_done(&x);
    if (!left && zero) { sb_sn(&b, s, k); for (; pr < w; w--) sb_c(&b, '0'); sb_s(&b, s + k); }
    else { if (!left) for (; pr < w; w--) sb_c(&b, ' '); sb_s(&b, s); for (; pr < w; w--) sb_c(&b, ' '); }
    xf(s);
  }
  return sb_done(&b);
}
/* ---- functions */

static char *pattern(N *n) {            /* the text of a regular expression (heap) */
  Val v; if (n->op == O_RE) return sdup((char *)n->a);
  evs(n, &v); return v.s;
}
static void subst(N *l, u8 all, Val *r) {
  char *pat = pattern(l), *s, *q; Val with, tx; Sb b; u16 at = 0, a, e; i16 c = 0; N *t = l->d->d; static N zero, f0;
  evs(l->d, &with);
  if (!t) { zero.op = O_NUM; f0.op = O_FLD; { static Num z0; zero.a = (N *)&z0; } f0.a = &zero; t = &f0; }
  evs(t, &tx); s = tx.s;
  sb_init(&b);
  while (find(pat, s, at)) {
    a = re_so[0]; e = re_eo[0]; c++;
    sb_sn(&b, s + at, a - at);
    for (q = with.s; *q; q++) {
      if (*q == '\\' && (q[1] == '&' || q[1] == '\\')) sb_c(&b, *++q);
      else if (*q == '&') sb_sn(&b, s + a, e - a);
      else sb_c(&b, *q);
    }
    at = e;
    if (a == e) { if (!s[at]) break; sb_c(&b, s[at++]); }
    else if (all && s[at]) {            /* no empty match right after a match */
      if (find(pat, s, at) && re_so[0] == at && re_eo[0] == at) { sb_c(&b, s[at++]); }
    } else if (all) break;
    if (!all || !s[at]) { if (all && a == e && !s[at]) continue; break; }
  }
  if (c) { sb_s(&b, s + at); { Val nv; sets(&nv, sb_done(&b)); if (t->op == O_FLD || t->op == O_IDX || t->op == O_VAR || t->op == O_LOC) store(t, &nv); xf(nv.s); } }
  else xf(sb_done(&b));
  xf(pat); vfree(&with); vfree(&tx); setn(r, c);
}
void BANKED(ak_bi)(u8 f, N *l, Val *r) {
  Num x, y; char *s, *q; i32 a, b; Val v;
  switch (f) {
  case F_LENGTH:
    if (!l) { join(); setn(r, strlen(rec)); return; }
    if ((l->op == O_VAR || l->op == O_LOC)) { Val *c = cell(l); while (c->t == T_REF) c = (Val *)c->s; if (c->t == T_ARR) { Ent_ *e; a = 0; for (e = ((Arr *)c->s)->first; e; e = e->d) if (!e->dead) a++; setn(r, a); return; } }
    evs(l, &v); setn(r, strlen(v.s)); xf(v.s); return;
  case F_SUBSTR: {
    Num h, z;
    evs(l, &v); evn(l->d, &x); k_(&h, 5, -1);
    b = strlen(v.s) + 1; if (l->d->d) { evn(l->d->d, &y); nadd(&y, &x); z = y; nadd(&z, &h); if (z.m < 0) nset(&z, 0); if (ntoi(&z) < b) b = ntoi(&z); }
    nadd(&x, &h); if (x.m < 0) nset(&x, 0); a = ntoi(&x); if (a < 1) a = 1;
    if (a < b) sets(r, cstr(v.s + (u16)a - 1, (u16)(b - a))); else sets(r, sdup(""));
    xf(v.s); return; }
  case F_INDEX: { Val w; evs(l, &v); evs(l->d, &w); q = strstr(v.s, w.s); setn(r, q ? q - v.s + 1 : 0); xf(v.s); xf(w.s); return; }
  case F_SPLIT: {
    Arr *t; evs(l, &v); if (l->d->op != O_VAR && l->d->op != O_LOC) aerr("split", "an array is needed");
    s = l->d->d ? pattern(l->d->d) : sdup(symstr(s_fs));
    if (l->d->d && l->d->d->op == O_RE && !s[1]) { q = xm(5); q[0] = '['; q[1] = *s; q[2] = ']'; q[3] = 0; if (*s == '^' || *s == '\\') { q[0] = '\\'; q[2] = 0; } xf(s); s = q; }
    t = arr(l->d); aclear(t); pieces(v.s, s, t); setn(r, ak_spn);
    xf(s); xf(v.s); return; }
  case F_SUB: subst(l, 0, r); return;
  case F_GSUB: subst(l, 1, r); return;
  case F_MATCH:
    evs(l, &v); s = pattern(l->d); a = find(s, v.s, 0);
    vfree(&s_rst->v); setn(&s_rst->v, a ? re_so[0] + 1 : 0); vfree(&s_rl->v); setn(&s_rl->v, a ? (i32)(re_eo[0] - re_so[0]) : -1);
    *r = s_rst->v; xf(s); xf(v.s); return;
  case F_SPRINTF: evs(l, &v); sets(r, fmtv(v.s, l->d, 0)); xf(v.s); return;
  case F_TOLOWER: case F_TOUPPER: evs(l, r); r->t = T_STR; for (s = r->s; *s; s++) *s = f == F_TOLOWER ? lo((u8)*s) : up((u8)*s); return;
  case F_RAND: seed = seed * 1103515245L + 12345; r->t = T_NUM; k_(&r->n, (i32)(((u32)seed >> 8) % 1000000UL), -6); norm_(&r->n); return;
  case F_SRAND: setn(r, oseed); oseed = seed = l ? evi(l) : ((i32)hal_ticks() << 8) + nr; return;
  case F_SYSTEM: evs(l, &v); con_flush(); { u8 e = opt_e; opt_e = 0; setn(r, run_string(v.s)); opt_e = e; } flow = 0; xf(v.s); return;
  case F_CLOSE: evs(l, &v); setn(r, oclose(v.s)); xf(v.s); return;
  case F_FFLUSH: if (l) { evs(l, &v); xf(v.s); } con_flush(); setn(r, 0); return;
  }
  evn(l, &r->n); r->t = T_NUM;
  switch (f) {
  case F_INT: trunc_(&r->n); break; case F_SQRT: nsqrt(&r->n); break; case F_EXP: nexp(&r->n); break;
  case F_LOG: nlog(&r->n); break; case F_SIN: nsin(&r->n, 0); break; case F_COS: nsin(&r->n, 1); break;
  case F_ATAN2: evn(l->d, &x); natan(&r->n, &x); break;
  }
}
void BANKED(ak_arith)(u8 op, Num *a, Num *b) {
  switch (op) {
  case '+': nadd(a, b); break; case '-': { Num t; t = *b; t.m = -t.m; nadd(a, &t); break; }
  case '*': nmul(a, b); break; case '/': ndiv(a, b); break; case '%': nmod(a, b); break; case '^': npow(a, b); break;
  }
}
i8 BANKED(ak_cmp)(Val *a, Val *b) {
  Num x, y; i16 c;
  if (a->t != T_STR && b->t != T_STR && (a->t != T_IN || looks(a->s, &x)) && (b->t != T_IN || looks(b->s, &y))) { num(a, &x); num(b, &y); return ncmp(&x, &y); }
  c = strcmp(str(a), str(b)); return c < 0 ? -1 : c > 0;
}
