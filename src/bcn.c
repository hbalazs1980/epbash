/* the numbers of bc */
#include "bc.h"
/* ---- numbers ------------------------------------------------------ */
static N *trunc_(N *a, u16 s) { if (a->s > s) { a->s = s; norm(a); } return a; }
static i8 cmpm(N *a, N *b) {            /* without the signs */
  u16 i, n; u8 x, y;
  if (a->l != b->l) return a->l < b->l ? -1 : 1;
  n = a->l + (a->s > b->s ? a->s : b->s);
  for (i = 0; i < n; i++) { x = i < a->l + a->s ? a->d[i] : 0; y = i < b->l + b->s ? b->d[i] : 0; if (x != y) return x < y ? -1 : 1; }
  return 0;
}
static i8 cmp_(N *a, N *b) { i8 r; if (a->n != b->n) return a->n ? -1 : 1; r = cmpm(a, b); return a->n ? -r : r; }
static N *add(N *a, N *b, u8 sub) {     /* a and b stay */
  u8 bn = b->n ^ sub, c, x; N *r, *t; u16 l, s, i; u8 *q, *e;
  l = a->l > b->l ? a->l : b->l; s = a->s > b->s ? a->s : b->s;
  if (zero(b)) bn = a->n;
  if (a->n == bn) {
    r = new_(l + 1, s); if (er) return r;
    i = l + 1 - a->l; memcpy(r->d + i, a->d, a->l + a->s);
    q = r->d + 1 + l + b->s; e = b->d + b->l + b->s; c = 0;
    for (i = b->l + b->s; i; i--) { x = *--q + *--e + c; if ((c = x > 9)) x -= 10; *q = x; }
    while (c) { x = *--q + 1; if ((c = x > 9)) x -= 10; *q = x; }
    r->n = a->n;
    return norm(r);
  }
  x = a->n; if (cmpm(a, b) < 0) { t = a; a = b; b = t; x = bn; }
  r = new_(l, s); if (er) return r;
  i = l - a->l; memcpy(r->d + i, a->d, a->l + a->s); r->n = x;
  q = r->d + l + b->s; e = b->d + b->l + b->s; c = 0;
  for (i = b->l + b->s; i; i--) { x = *--q - *--e - c; if ((c = x > 127)) x += 10; *q = x; }
  while (c) { x = *--q - 1; if ((c = x > 127)) x += 10; *q = x; }
  return norm(r);
}
#ifdef HOST
static void row(u16 *t, u8 *b, u16 n, u8 k) { while (n--) *t++ += k * *b++; }
#else
static u16 *rt; static u8 *rb_, *tab; static u16 rn;   /* tab: 10 products at the beginning of a page */
static void row_(void) __naked {        /* rt[i] += tab[rb_[i]], rn times */
__asm
	push	ix
	ld	ix, (_rn)
	ld	bc, (_rt)
	ld	de, (_rb_)
	ld	hl, (_tab)
1$:	ld	a, (de)
	inc	de
	ld	l, a
	ld	l, (hl)
	ld	a, (bc)
	add	a, l
	ld	(bc), a
	inc	bc
	jr	nc, 2$
	ld	a, (bc)
	inc	a
	ld	(bc), a
2$:	inc	bc
	dec	ix
	.db	0xDD, 0x7D	; ld a, ixl
	.db	0xDD, 0xB4	; or ixh
	jr	nz, 1$
	pop	ix
	ret
__endasm;
}
static void row(u16 *t, u8 *b, u16 n, u8 k) { u8 i, v = 0; for (i = 0; i < 10; i++, v += k) tab[i] = v; rt = t; rb_ = b; rn = n; if (n) row_(); }
#endif
static N *mul(N *a, N *b, u16 s) {      /* s: digits behind the point */
  u16 la = a->l + a->s, lb = b->l + b->s, i, j, c, n = la + lb; u16 *t; N *r; u8 k = 0; void *w = 0;
  if (n > 12000) { err("the number is too long"); return new_(0, 0); }
  t = xm(n * 2 + 2); memset(t, 0, n * 2 + 2);
#ifndef HOST
  { u8 *q = xm(268); w = q; tab = (u8 *)(((u16)q + 255) & 0xFF00); }
#endif
  for (i = la; i; i--) {
    if (a->d[i - 1]) { c = n - la + i - lb; row(t + c, b->d, lb, a->d[i - 1]); }
    if (++k == 200) { k = 0; chkint(); for (c = 0, j = n; j; j--) { c += t[j - 1]; t[j - 1] = c % 10; c /= 10; } }
  }
  r = new_(a->l + b->l, a->s + b->s);
  if (!er) for (c = 0, j = n; j; j--) { c += t[j - 1]; r->d[j - 1] = (u8)(c % 10); c /= 10; }
  xf(t); xf(w); r->n = a->n ^ b->n;
  return trunc_(norm(r), s);
}
#ifdef HOST
static u8 subr(u8 *y, u8 *b, u16 n) { u8 c = 0, x; for (; n; n--) { x = *y - *b-- - c; if ((c = x > 127)) x += 10; *y-- = x; } return c; }
#else
/* y -= b, n digits; y and b: the last ones. The borrow */
static u8 *sy, *sb; static u16 sn;
static u8 subr_(void) __naked {
__asm
	ld	de, (_sy)
	ld	hl, (_sb)
	ld	bc, (_sn)
	ld	a, c
	ld	c, b
	ld	b, a
	or	a
	jr	z, 1$
	inc	c
1$:	or	a
2$:	ld	a, (de)
	sbc	a, (hl)
	jr	nc, 3$
	add	a, #10
3$:	ld	(de), a
	dec	hl
	dec	de
	djnz	2$
	dec	c
	jr	nz, 2$
	ld	a, #0
	rla
	ret
__endasm;
}
static u8 subr(u8 *y, u8 *b, u16 n) { sy = y; sb = b; sn = n; return subr_(); }
#endif
static N *div_(N *a, N *b, u16 s) {
  u16 lb = b->l + b->s, la, i, j, o = 0, k; N *q; u8 *r, *bd = b->d, dg;
  while (o < lb && !bd[o]) o++;
  if (o == lb) { err("divide by zero"); return new_(0, 0); }
  bd += o; lb -= o;
  la = a->l + b->s;                     /* the digits of the quotient before the point */
  q = new_(la, s); if (er) return q;
  k = la + s; o = a->l + a->s;
  if (lb < 4) {                         /* a small number: 16 bits are enough */
    u16 v = 0, m = 0;
    for (i = 0; i < lb; i++) v = v * 10 + bd[i];
    for (i = 0; i < k; i++) { m = (m << 3) + (m << 1); if (i < o) m += a->d[i]; for (dg = 0; m >= v; dg++) m -= v; q->d[i] = dg; }
    q->n = a->n ^ b->n;
    return norm(q);
  }
  r = xm(lb + 1); memset(r, 0, lb + 1);
  for (i = 0; i < k; i++) {
    if (!(i & 15)) chkint();
    memmove(r, r + 1, lb); r[lb] = i < o ? a->d[i] : 0;
    for (dg = 0; ; dg++) {              /* as often as b goes into r */
      if (!r[0]) { j = memcmp(r + 1, bd, lb) < 0; if (j) break; }
      if (subr(r + lb, bd + lb - 1, lb)) r[0]--;
    }
    q->d[i] = dg;
  }
  xf(r); q->n = a->n ^ b->n;
  return norm(q);
}
static N *mod(N *a, N *b) { N *q = div_(a, b, sc), *m, *r; u16 s = sc + b->s; if (s < a->s) s = a->s; if (er) return q; m = mul(q, b, 20000); r = add(a, m, 1); xf(q); xf(m); return trunc_(r, s); }
static N *pow_(N *a, N *b) {
  u16 e = toint(b), s; N *r = inum(1), *x, *t;
  if (e == 0xFFFF) { err("the exponent is too big"); return r; }
  if (b->n && e) s = sc; else { u32 k = (u32)a->s * e; s = sc > a->s ? sc : a->s; if (k < s) s = (u16)k; }
  x = cpy(a);
  for (;;) {
    if (e & 1) { t = mul(r, x, 20000); xf(r); r = t; }
    e >>= 1; if (!e || er) break;
    t = mul(x, x, 20000); xf(x); x = t;
  }
  xf(x);
  if (b->n && !zero(b)) { x = inum(1); t = div_(x, r, s); xf(x); xf(r); return t; }
  return trunc_(r, s);
}
N *BANKED(bn_sqrt)(N *a) {                 /* Newton, then the last digit is made right */
  u16 s = sc > a->s ? sc : a->s, w = 3, f = s + 2; N *x, *t, *u, *h; u8 k = 0;
  if (a->n) { err("square root of a negative number"); return new_(0, 0); }
  if (zero(a)) return new_(0, 0);
  h = inum(1); k = !cmp_(a, h); if (k) return h; xf(h);
  if (a->l) { x = new_((a->l + 1) >> 1, 0); if (er) return x; x->d[0] = a->l & 1 ? (a->d[0] > 3 ? 3 : 1) : (a->d[0] > 3 ? 8 : 4); }
  else x = inum(1);
  h = new_(0, 1); h->d[0] = 5;
  while (!er) {
    t = div_(a, x, w); u = add(t, x, 0); xf(t); t = mul(u, h, w); xf(u);
    u = add(t, x, 1); xf(x); x = t;
    { u16 i, n = u->l + u->s; for (i = 0; i < n && !u->d[i]; i++) ; if (u->l || u->s - i > (w > 6 ? w / 2 - 1 : 1)) k = 0; else k = 1; }     /* k: half of the digits are right */
    xf(u);
    if (k) { if (w == f) break; w = w * 2 < f ? w * 2 : f; }
  }
  xf(h); trunc_(x, s);
  if (er) return x;
  h = new_(0, s); if (s) h->d[s - 1] = 1; else { xf(h); h = inum(1); }
  for (;;) { t = mul(x, x, 20000); if (cmp_(t, a) <= 0) break; xf(t); t = add(x, h, 1); xf(x); x = t; }
  xf(t);
  for (;;) { u = add(x, h, 0); t = mul(u, u, 20000); if (cmp_(t, a) > 0) break; xf(t); xf(x); x = u; }
  xf(t); xf(u); xf(h);
  if (x->s < s) { t = new_(x->l, s); memcpy(t->d, x->d, x->l + x->s); xf(x); x = t; }
  return x;
}
/* ---- output ------------------------------------------------------- */
static void och(char c) { if (++col == 69) { outs("\\\n"); col = 1; } outc(c); }
static void dgt(u16 v, u8 sp) {          /* a digit of the base obase */
  char t[7]; u8 i, w;
  if (obase <= 16) { och("0123456789ABCDEF"[v]); return; }
  if (obase <= 100) w = 2; else if (obase <= 1000) w = 3; else w = 4;
  if (sp) och(' ');
  for (i = w; i; i--) { t[i - 1] = '0' + v % 10; v /= 10; }
  for (i = 0; i < w; i++) och(t[i]);
}
static u16 divs(N *a, u16 b) { u32 r = 0; u16 i; for (i = 0; i < a->l; i++) { r = r * 10 + a->d[i]; a->d[i] = (u8)(r / b); r %= b; } norm(a); return (u16)r; }      /* the whole number a /= b, the remainder */
void BANKED(bn_out)(N *a) {
  u16 i, n = a->l + a->s;
  if (zero(a)) { och('0'); return; }
  if (a->n) och('-');
  if (obase == 10) { for (i = 0; i < n; i++) { if (i == a->l) och('.'); och('0' + a->d[i]); } return; }
  { N *t = cpy(a), *b, *f, *g; Sb s; u16 v;
    t->s = 0; t->n = 0; sb_init(&s);
    norm(t); while (t->l) { v = divs(t, obase); sb_c(&s, (char)v); sb_c(&s, (char)(v >> 8)); chkint(); }
    for (i = s.n; i; i -= 2) dgt((u8)s.p[i - 2] | (u16)(u8)s.p[i - 1] << 8, 1);
    xf(s.p); xf(t);
    if (!a->s) return;
    och('.');
    f = new_(0, a->s); memcpy(f->d, a->d + a->l, a->s); b = inum(obase); g = inum(1); i = 0;
    while (g->l <= a->s && !er) {
      t = mul(f, b, a->s); xf(f); f = t; n = t->s; t->s = 0; v = toint(t); t->s = n;
      n = t->l; memmove(t->d, t->d + n, t->s); t->l = 0;
      dgt(v, i != 0); i = 1; t = mul(g, b, 0); xf(g); g = t;
    }
    xf(f); xf(b); xf(g); }
}
/* ---- a number in the text ---------------------------------------- */
N *BANKED(bn_const)(void) {
  cc *q; u16 n, i, l = 0; u8 one; N *a, *b, *t, *m;
  for (q = tp, n = 0; isdg(*q) || (*q >= 'A' && *q <= 'F') || *q == '.'; q++) { if (*q == '.') { if (l) break; l = q - tp + 1; } n++; while (q[1] == '\\' && q[2] == '\n') q += 2; }
  one = (l ? l - 1 : n) == 1; m = 0;    /* one digit alone before the point may be bigger than the base */
  if (ib == 10 && !(one && !l && *tp > '9')) {
    a = new_(l ? l - 1 : n, l ? n - l : 0); i = 0;
    if (!er) for (; tp < q; tp++) if (isdg(*tp)) a->d[i++] = *tp - '0'; else if (*tp >= 'A') a->d[i++] = 9;
    tp = q; return norm(a);
  }
  a = inum(0); b = inum(ib);
  for (i = 0; tp < q && !er; tp++) {
    u8 v; if (*tp == '.') { m = inum(1); continue; }
    if (*tp == '\\' || *tp == '\n') continue;
    v = isdg(*tp) ? *tp - '0' : *tp - 'A' + 10; if (v >= ib && (m || !one)) v = (u8)ib - 1;
    t = mul(a, b, 0); xf(a); { N *d = inum(v); a = add(t, d, 0); xf(d); } xf(t);
    if (m) { t = mul(m, b, 0); xf(m); m = t; i++; }
  }
  if (m) { t = div_(a, m, i); xf(a); xf(m); a = t; }
  xf(b); tp = q;
  return a;
}
N *BANKED(bn_op)(char o, N *a, N *b) {     /* frees both */
  N *r; u16 s;
  if (er) { xf(a); xf(b); return new_(0, 0); }
  switch (o) {
  case '+': r = add(a, b, 0); break; case '-': r = add(a, b, 1); break;
  case '*': s = sc; if (a->s > s) s = a->s; if (b->s > s) s = b->s; if (a->s + b->s < s) s = a->s + b->s; r = mul(a, b, s); break;
  case '/': r = div_(a, b, sc); break; case '%': r = mod(a, b); break;
  default: if (b->s) { err("the exponent is not a whole number"); r = new_(0, 0); } else r = pow_(a, b);
  }
  xf(a); xf(b);
  return r;
}
i8 BANKED(bn_cmp)(N *a, N *b) { return cmp_(a, b); }
