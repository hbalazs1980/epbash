/* mcedit, an editor with the keys, the look and the functions of the mcedit of Linux (our own code). This file: the text, the undo log, moving, typing.
   The text is in RAM segments with a gap in it: only the first change at another place moves bytes. The variables are in this bank (--dataseg in
   tools/link.py): banklk keeps it in the memory while its code runs, and nothing in it may be given to far_rd/far_wr or to another bank: that is what
   me (heap) is for. */
#include "sh.h"
#ifndef HOST
#include "mced.h"
extern u8 banklk;
#include "mcedt.h"
/* ---- the text -------------------------------------------------------- */
static void brk(void) { static u8 n; if (!(++n & 7)) con_brk(); }        /* (the keys that are pressed during a long work) */
static void gapto(u16 o) {
  u16 k; u16 d;
  while (o < w.gs) { d = w.gs - o; k = d > TBUF ? TBUF : (u16)d; w.gs -= k; fr_(w.gs, me->buf, k, 0); fr_(w.gs + w.gl, me->buf, k, 1); brk(); }
  while (o > w.gs) { d = o - w.gs; k = d > TBUF ? TBUF : (u16)d; fr_(w.gs + w.gl, me->buf, k, 0); fr_(w.gs, me->buf, k, 1); w.gs += k; brk(); }
}
static u8 need(u16 n) {                 /* the gap becomes at least n bytes long: another segment comes right behind the one where it begins */
  u8 i, s; u16 e, r, q, k;
  while (w.gl < n) {
    if (w.ns >= NSG || !(s = (u8)(w.ns < 2 ? seg_mc() : seg_get()))) { lowb = 1; return 0; }
    i = (u8)(w.gs >> 14) + ((w.gs & 0x3FFF) != 0);
    memmove(&w.sg[i + 1], &w.sg[i], w.ns - i); w.sg[i] = s; w.ns++;
    e = w.gs + w.gl; r = (u16)i << 14;  /* what stood behind the gap in the old segment goes to the end of the new one */
    if (i == w.ns - 1) r -= TAIL;       /* (it was the last one) */
    if (e < r) { q = r; while (q > e) { k = q - e > TBUF ? TBUF : q - e; q -= k; fr_(q, me->buf, k, 0); fr_(q + 0x4000, me->buf, k, 1); } }
    w.gl += 0x4000;
  }
  return 1;
}
static u16 crs(u8 *p, u16 n) __naked {   /* how many CRs */
  (void)p; (void)n;
  __asm
	ld	b, d
	ld	c, e
	ld	de, #0
	ld	a, #13
1$:	cpir
	ret	nz
	inc	de
	jp	pe, 1$
	ret
  __endasm;
}
static u16 strip(u8 *p, u16 n) __naked { /* without the CRs before a LF; the new length */
  (void)p; (void)n;
  __asm
	ld	b, d
	ld	c, e
	push	hl
	ld	d, h
	ld	e, l
1$:	ld	a, (hl)
	cp	#13
	jr	nz, 2$
	inc	hl
	ld	a, (hl)
	dec	hl
	cp	#10
	jr	nz, 2$
	inc	hl
	dec	bc
	ld	a, b
	or	c
	jr	z, 3$
2$:	ldi
	jp	pe, 1$
3$:	pop	hl
	ex	de, hl
	or	a
	sbc	hl, de
	ex	de, hl
	ret
  __endasm;
}
static u16 nth(u16 l) {                 /* the beginning of the line l, from the nearest known one */
  u16 o; u16 k, n, i = 0; u8 *q;
  if (l > w.nl) l = w.nl;
  if (l >= w.cl) { o = w.ls; i = w.cl; }
  else if (w.cl - l < l) {              /* backwards */
    o = w.ls; i = w.cl;
    while (i > l) { o = bol(o - 1); i--; if (i - l > 40) {      /* far: whole blocks */
      for (;;) { k = o > TBUF ? TBUF : (u16)o; rd(o - k, me->tb, k); n = lfs(me->tb, k); if (n >= i - l) break; i -= n; o -= k; }
      o = bol(o); } }
    return o;
  } else o = 0;
  while (i < l) {
    k = rd(o, me->tb, TBUF); n = lfs(me->tb, k);
    if (n <= l - i && k == TBUF && n < l - i) { i += n; o += k; continue; }
    for (q = me->tb; i < l; i++) q += lfscan((cc *)q, k - (u16)(q - me->tb)) + 1;
    return o + (u16)(q - me->tb);
  }
  return o;
}

/* ---- the undo log ------------------------------------------------------
   records: kind, offset, length (5 bytes), the bytes, length, kind (3). K = a key begins, its offset is the cursor and its bytes the block (m1 ... mc2) and the first line on the screen before it */
#define US 0x4000u
static void ul(u16 p, u8 *b, u16 n, u8 wr) {
  u16 k, o; u8 i;
  while (n) {
    i = (u8)(p >> 14); o = p & 0x3FFF; k = 0x4000 - o;
    if (k > n) k = n;
    if (wr) far_wr(w.us[i], o, b, k); else far_rd(w.us[i], o, b, k);
    p += k; b += k; n -= k;
  }
}
static u8 uroom(u16 n) {                /* n more bytes */
  u8 s;
  if (w.nolog) return 0;
  if (n > US * NUS - 50) goto no;
  while (w.up + n > w.nu * US) {
    if (w.nu < NUS && (s = (u8)(w.nu ? seg_get() : seg_mc())) != 0) { w.us[w.nu++] = s; continue; }
    if (w.nu < 2 || n > (w.nu - 1) * US) { w.up = w.ue = 0; w.ug = 0; if (n <= w.nu * US) return 1; no: w.up = w.ue = 0; w.nolog = 1; return 0; }
    s = w.us[0]; memmove(w.us, &w.us[1], w.nu - 1); w.us[w.nu - 1] = s; w.up = w.up > 0x4000 ? w.up - 0x4000 : 0;        /* the oldest part is forgotten */
  }
  return 1;
}
typedef struct { u8 k; u16 o, n, n2; u8 k2; } Rec;
static void urec(u8 kind, u16 o, u16 n) {       /* the bytes o..o+n of the text go into the log */
  Rec *r = (Rec *)me->ob; u16 k;
   if (!uroom(n + 8)) return;
  r->k = r->k2 = kind; r->o = o; r->n = r->n2 = n;
  if (n > 16) {
    ul(w.up, (u8 *)r, 5, 1); w.up += 5;
    while (n) { k = n > TBUF ? TBUF : n; rd(o, me->buf, k); ul(w.up, me->buf, k, 1); w.up += k; o += k; n -= k; }
    ul(w.up, (u8 *)&r->n2, 3, 1); w.up += 3;
  } else {                              /* a short one at once */
    u8 *q = (u8 *)r + 5; if (kind == 'K') { memcpy(q, &w.m1, 9); memcpy(q + 9, &w.tl, 2); } else rd(o, q, n); q += n; *q++ = (u8)n; *q++ = 0; *q = kind; ul(w.up, (u8 *)r, n + 8, 1); w.up += n + 8;
  }
  w.ue = w.up;
}
static void ukey(u8 g) {                /* a new key; the same g as the last time: they are taken back together */
  w.nolog = 0;
  if (g && g == w.ug && w.up == w.ue && w.up && me->o.group) return;
  urec('K', w.cu, 11); w.ug = g;
}

/* ---- changes ----------------------------------------------------------- */
#define ADJ(p, o, n) if (p > o) p += n
#define ADJD(p, o, n) if (p > o) p = p > o + n ? p - n : o
static void bmadj(u16 l, i16 d) {       /* lines came or went behind the line l */
  u8 i, j; u16 b;
  for (i = j = 0; i < w.nb; i++) {
    b = w.bm[i];
    if (b > l) { if (d < 0 && b - l < (u16)-d) b = l; else b += d; }
    if (!j || w.bm[j - 1] != b) w.bm[j++] = b;
  }
  w.nb = j;
}
static u16 lineat(u16 o) { return o >= w.ls ? w.cl + count(w.ls, o) : w.cl - count(o, w.ls); }
static void drk(u16 o, u16 k, u8 what) {        /* k lines came (what = 4) or went (5) at o; 0: a change inside of a line */
  u16 l;
  if (dr == 1 ? k : dr == 2) dr = 3;
  if (dr == 3 || w.mk && k) { dr = 3; return; }
  if (!dr && !k) { dr = 1; return; }
  if (dr == 1) return;
  l = lineat(o);
  if (!dr) { dr = k == 1 ? what : 3; me->da = l; }
  else if (k || l != me->da && (dr != 4 || l != me->da + 1)) dr = 3;
}
static void grown(u16 o, u16 n) {       /* n bytes stand at o since now */
  u16 k = count(o, o + n);
  if (k) { if (w.nb) bmadj(lineat(o), k); w.nl += k; }
  if (o < w.ls) { w.ls += n; w.cl += k; }
  if (o < w.tp) { w.tp += n; w.tl += k; }
  ADJ(w.cu, o, n); if (w.mk) { ADJ(w.m1, o, n); ADJ(w.m2, o, n); }
  w.mod = 1;
  if (o < w.ls) dr = 3; else drk(o, k, 4);
}
static void same(u16 a, u16 z) { if (a < me->lo_) me->lo_ = a; if (z < me->sf) me->sf = z; }    /* only the first a and the last z bytes are as they were */
static u8 ins(u16 o, u8 *b, u16 n) {    /* b: in the heap */
  if (!n) return 1;
  if (n > MAXT - w.size) { lowb = 1; return 0; }
  if (w.gl < n && !need(n)) return 0;
  gapto(o);
  { u16 g = w.gs; fr_(g, b, n, 1); }
  w.gs += n; w.gl -= n; w.size += n; same(o, w.size - o - n);
  urec('I', o, n); grown(o, n);
  return 1;
}
static void del(u16 o, u16 n) {
  u16 k; u16 e;
  if (o >= w.size) return;
  if (n > w.size - o) n = w.size - o;
  if (!n) return;
  e = o + n; urec('D', o, n);
  k = count(o, e);
  if (k) { if (w.nb) bmadj(lineat(o), -k); w.nl -= k; }
  if (o < w.tp) { if (e < w.tp) { w.tl -= k; w.tp -= n; } else { w.tl = lineat(o); w.tp = bol(o); } }
  if (o < w.ls) {
    k |= 0x8000;
    if (e <= w.ls) { w.cl -= k & 0x7FFF; w.ls -= n; if (e == w.ls + n && o && by(o - 1) != '\n') w.ls = bol(o); } else { w.cl -= count(o, w.ls); w.ls = bol(o); }
  }
  if (o < w.gs && e > w.gs) gapto(o); else gapto(e <= w.gs ? e : o);
  if (e == w.gs) w.gs = o;              /* (it stands right before the gap: nothing to move) */
  w.gl += n; w.size -= n; same(o, w.size - o);
  ADJD(w.cu, o, n); if (w.mk) { ADJD(w.m1, o, n); ADJD(w.m2, o, n); if ((w.mk & 3) == 2 && w.m1 == w.m2) w.mk = 0; }
  w.mod = 1;
  if (k == 0x8000) dr = 3; else drk(o, k & 0x7FFF, 5);
}
static u8 insr(u16 s, u16 n, u16 d) {   /* a copy of s..s+n at d */
  u16 q = 0, a, k;
  if (n > MAXT - w.size || !need(n)) { lowb = 1; return 0; }
  while (q < n) {
    a = s + q; k = n - q > TBUF ? TBUF : (n - q);
    if (a < d) { if (d - a < k) k = (d - a); } else a += q;
    rd(a, me->tb, k); if (!ins(d + q, me->tb, k)) return 0;
    q += k;
  }
  return 1;
}


static void out(void) { memcpy(&me->w, &w, sizeof(Win)); }
static void in(void) { memcpy(&w, &me->w, sizeof(Win)); banklk = B41; }
static u16 scr(u8 s, u16 a) { u16 r; out(); r = me_scr(s, a); in(); return r; }
static void call(u8 c, u16 a) { u8 r; out(); r = me_x(c, a); in(); if (r & 1) dr = 3; if (r & 2) { me->kl = 1; me->stl = 0xFFFF; } }       /* a command of mced3.c */
static void cent(u8 c) {                /* the line of the cursor comes to the row c of the screen */
  u16 l = w.cl > c ? w.cl - c : 0;
  u16 m = w.nl + 1 > WH0 ? w.nl + 1 - WH0 : 0;
  if (l > w.tl && l > m) l = m > w.tl ? m : w.tl;
  if (l != w.tl) { w.tp = nth(l); w.tl = l; }
}
static void range(u16 a, u16 b) {       /* these lines */
  u16 z; if (a > b) { z = a; a = b; b = z; }
  if (dr > 2) return; if (dr == 2) { if (me->da < a) a = me->da; if (me->db > b) b = me->db; } else if (dr) { dr = 3; return; }
  me->da = a; me->db = b; dr = 2;
}

/* ---- moving ------------------------------------------------------------------ */
static void to(u16 o) {                 /* the cursor to o; its line is looked for */
  u16 n;
  if (o > w.size) o = w.size;
  if (o < w.ls) { if (o < w.ls - o && o < w.size) { w.cl = count(0, o); } else { n = count(o, w.ls); w.cl -= n; } w.ls = bol(o); }
  else { n = count(w.ls, o); if (n) { w.cl += n; w.ls = bol(o); } }
  w.cu = o;
}
static void toline(u16 l) { u16 o = nth(l); w.cl = l > w.nl ? w.nl : l; w.ls = w.cu = o; }
static u8 leadsp(void) {                /* only blanks stand before the cursor */
  u16 o = w.ls; u8 c; if (w.cu - o > 200) return 0;
  for (; o < w.cu; o++) if ((c = by(o)) != ' ' && c != '\t') return 0;
  return 1;
}
static u8 four(u8 back) {               /* "fake half tabs": so many blanks count as one, before the text of a line, at the places of half tabs */
  u8 h = me->o.tabsp >> 1, i; u16 o = w.cu;
  if (!me->o.half || !h || !leadsp() || colat(w.ls, o) % h) return 1;
  if (back) { if (o - w.ls < h) return 1; o -= h; }
  for (i = 0; i < h; i++) if (by(o + i) != ' ') return 1;
  return h;
}
static void vert(u16 l) {               /* to another line, in the wished column */
  u8 h = me->o.tabsp >> 1; u16 x, o;
  if (lr) w.want = colat(w.ls, w.cu); lr = 0; toline(l); o = w.cu = atcol(w.ls, w.want);
  if (me->o.half && h && leadsp() && (x = colat(w.ls, o)) % h) { w.cu = atcol(w.ls, x - x % h); if (four(0) == 1) w.cu = o; }
}
static void left(void) { if (!w.cu) return; w.cu--; while (w.cu && cont(by(w.cu))) w.cu--; if (w.cu < w.ls) { w.cl--; w.ls = bol(w.cu); } }
static void right(void) { u8 c; if (w.cu >= w.size) return; c = by(w.cu++); if (c == '\n') { w.cl++; w.ls = w.cu; } else while (w.cu < w.size && cont(by(w.cu))) w.cu++; }
/* the kinds of characters as mcedit has them: a letter can be of several, and only two without a common one are a border */
static u16 wt(u8 c) {
  static cc g[] = "=&|<>^~! \1:;, \1'\1`\1.?\1\"\1( \1) \1{ \1} \1a \1+-*/=|<> \1[ \1] \1\\#"; cc *q; u16 x = 1, r = 0;
  if (isws(c) || c == '\n') c = ' '; else if (c != '_' && isid(c)) c = 'a';
  for (q = g; *q; q++) if (*q == 1) x <<= 1; else if ((u8)*q == c) r |= x;
  return r ? r : 0xFFFF;
}
static u8 blk1(u8 c) { return c == ' ' || (c >= 9 && c <= 13); }
static u8 edge(u8 all) {                /* a word begins (all: or ends) at the cursor */
  u8 a = by(w.cu - 1), b = by(w.cu), x = blk1(a), y = blk1(b);
  return a == '\n' || b == '\n' || (x && !y) || (all && y && !x) || !(wt(a) & wt(b));
}
static void wordr(void) { do right(); while (w.cu < w.size && !edge(0)); }
static void wordl(void) { do left(); while (w.cu && !edge(0)); }
static void scrl(i16 d) {               /* the text moves under the cursor */
  u16 l;
  if (d < 0) { u16 k = -d; l = w.tl > k ? w.tl - k : 0; vert(w.cl > k ? w.cl - k : 0); }
  else {
    u16 m = w.nl + 1 > WH0 ? w.nl + 1 - WH0 : 0;
    l = w.tl + d; if (l > m) l = m > w.tl ? m : w.tl; vert(w.cl + d > w.nl ? w.nl : w.cl + d);
  }
  if (l == w.tl) return;
  w.tp = nth(l); w.tl = l;              /* (the screen moves in show()) */
}

/* ---- blocks -------------------------------------------------------------------- */
static u8 bl(u16 *a, u16 *b) {          /* the block: 0 none */
  u16 z; if (!w.mk) return 0;
  *a = w.m1; *b = (w.mk & 3) == 1 ? w.cu : w.m2; if (*a > *b) { z = *a; *a = *b; *b = z; }
  return *a != *b || w.mk & 4;
}
static void fix(void) {                 /* the block does not grow any more */
  if ((w.mk & 3) != 1) return;
  w.m2 = w.cu; w.mc2 = colat(w.ls, w.cu); w.mk = w.mk & 4 | 2; if (w.m1 == w.m2) w.mk = 0; dr = 3;
}
static void mark(u8 col) {              /* F3 */
  if ((w.mk & 3) == 1) { fix(); return; }
  w.m1 = w.m2 = w.cu; w.mc1 = colat(w.ls, w.cu); w.mk = 1 | col; dr = 3;
}

static void remove(void) {
  u16 a, b; if (!bl(&a, &b)) return;
  if (w.mk & 4) { fix(); scr(S_COLDEL, 0); } else { to(a); del(a, b - a); }
  w.mk = 0; dr = 3;
}

/* ---- editing ---------------------------------------------------------------------- */
static void put(u8 *b, u8 n) {          /* typed text; b: heap */
  u8 nw = *b == '\n';
  if (w.ovw && w.cu < w.size && by(w.cu) != '\n') { u16 a = w.cu; right(); { u16 z = w.cu; to(a); del(a, z - a); } }
  if (ins(w.cu, b, n)) { w.cu += n; if (nw) { w.cl++; w.ls = w.cu; } }
}
static void ins1(u8 *b, u8 n) { u8 z = w.ovw; w.ovw = 0; put(b, n); w.ovw = z; }
static u8 *one(u8 c) { u8 *b = me->ob + 120; *b = c; return b; }
static void enter(void) {
  u16 o = w.ls; u8 n = 0, c;
  if (me->o.autoi) while (o < w.cu && n < 100 && ((c = by(o)) == ' ' || c == '\t')) { me->cell[n < 80 ? n : 79] = c; n++; o++; }
  if (n > 80) n = 80;
  ins1(one('\n'), 1); if (n) ins1((u8 *)me->cell, n);
}
static void tab(void) {                 /* (it never types over a character) */
  u8 ts = me->o.tabsp, h = ts >> 1, c, n; u16 x = colat(w.ls, w.cu);
  if (me->o.half && h && leadsp()) {    /* half tabs: blanks; two halves become a tab again */
    n = h - x % h; memset(me->tb, ' ', n); ins1(me->tb, n); x += n;
    if (!me->o.fill && !(x % ts)) {
      u16 o = w.cu; n = 0; while (n < ts && o > w.ls && by(o - 1) == ' ') { o--; n++; }
      if (n == ts) { to(o); del(o, ts); ins1(one('\t'), 1); }
    }
    return;
  }
  if (me->o.fill) { n = ts - x % ts; memset(me->tb, ' ', n); ins1(me->tb, n); } else ins1(one('\t'), 1);
}
static void bs(void) {
  u8 n; u16 x; u16 a = w.cu;
  if (!a) return;
  if ((n = four(1)) > 1) { to(a - n); del(w.cu, n); return; }
  if (me->o.bstab && by(w.cu - 1) == '\t') { x = colat(w.ls, w.cu) - colat(w.ls, w.cu - 1); a = w.cu - 1; to(a); del(a, 1); if (x > 1) { memset(me->tb, ' ', x - 1); put(me->tb, (u8)(x - 1)); } return; }
  a = w.cu; left(); { u16 o = w.cu; del(o, a - o); }
}
static void dell(void) { u16 a = w.cu; u16 z; u8 n = four(0); if (n > 1) z = a + n; else { right(); z = w.cu; to(a); } del(a, z - a); }
static void delw(u8 back) {
  u16 a = w.cu, z;
  if (back) { if (!a) return; do left(); while (w.cu && !edge(1)); z = a; a = w.cu; }
  else { if (a >= w.size) return; do right(); while (w.cu < w.size && !edge(1)); z = w.cu; to(a); }
  del(a, z - a);
}
static void undo(u8 re) {               /* the changes since the last K, or (re) up to the next one */
  Rec *r = (Rec *)me->ob; u16 p, s, n, o, c = w.cu, j, up, ue = w.ue; u8 k, any = 0, chg = 0, blk[11];
  if (!re && w.up == ue) { w.uc = w.cu; memcpy(w.um, &w.m1, 9); memcpy(w.um + 9, &w.tl, 2); }
  for (;;) {
    if (!re) {
      if (w.up < 8) break;
      ul(w.up - 3, (u8 *)&r->n2, 3, 0); n = r->n2; if (n > w.up - 8) { w.up = 0; break; } s = w.up - 8 - n;
    } else {
      if (w.up >= ue) { if (any) { c = w.uc; memcpy(blk, w.um, 11); any = 2; } break; }
      s = w.up;
    }
    ul(s, (u8 *)r, 5, 0); k = r->k; o = r->o; n = r->n; up = re ? s + 8 + n : s;
    if (k == 'K') { if (re && !any) { any = 1; w.up = up; continue; } ul(s + 5, blk, 11, 0); c = o; if (!re) w.up = up;
      if (!chg && o == w.cu && !memcmp(blk, &w.m1, 9)) { if (re) w.up = up; continue; }       /* (a key that did nothing) */
      any = 2; break; }
    chg = 1; con_brk();
    w.nolog = 1;
    if ((k == 'I') == !re) del(o, n);
    else if (need(n)) for (p = 0; p < n; p += j) { j = n - p > TBUF ? TBUF : n - p; ul(s + 5 + p, me->tb, j, 0); ins(o + p, me->tb, j); }
    w.nolog = 0; w.up = up; w.ue = ue;
  }
  con_brk(); w.ue = ue; to(c); if (any > 1) { memcpy(&w.m1, blk, 9); w.tl = *(u16 *)(blk + 9); w.tp = nth(w.tl); }
  w.ug = 0; dr = 3;
}
static void bmk(u8 what) {              /* 0 on/off, 1 next, 2 previous, 3 all away */
  u8 i; u16 l = w.cl;
  if (what == 3) { w.nb = 0; dr = 3; return; }
  if (what == 1) { for (i = 0; i < w.nb; i++) if (w.bm[i] > l) { vert(w.bm[i]); return; } return; }
  if (what == 2) { for (i = w.nb; i; i--) if (w.bm[i - 1] < l) { vert(w.bm[i - 1]); return; } return; }
  for (i = 0; i < w.nb && w.bm[i] < l; i++) ;
  if (i < w.nb && w.bm[i] == l) { w.nb--; memmove(&w.bm[i], &w.bm[i + 1], (w.nb - i) * 2); }
  else if (w.nb < NBM) { memmove(&w.bm[i + 1], &w.bm[i], (w.nb - i) * 2); w.bm[i] = l; w.nb++; }
  range(l, l);
}

/* ---- the windows --------------------------------------------------------------------- */
static u8 newwin(void) {                /* an empty text; 0: no memory */
  u8 s;
  memset(&w, 0, sizeof(w)); me->stl = 0xFFFF;
  if (!(s = (u8)seg_mc())) return 0;
  w.sg[0] = s; w.ns = 1; w.gl = 0x4000 - TAIL;
  dr = 3; lr = 1; shm = 0; return 1;
}
static void freewin(void) { u8 i; for (i = 0; i < w.nu; i++) seg_put(w.us[i]); for (i = 0; i < w.ns; i++) seg_put(w.sg[i]); w.ns = w.nu = 0; }
static void swtch(u8 i) {               /* the window i of the list comes, this one goes to its place */
  Win *t = me->wl[i]; { u16 n = sizeof(Win), k; u8 *a = (u8 *)&w, *b = (u8 *)t; while (n) { k = n > TBUF ? TBUF : n; memcpy(me->tb, b, k); memcpy(b, a, k); memcpy(a, me->tb, k); a += k; b += k; n -= k; } }
  dr = 3; lr = 1; me->stl = 0xFFFF;
}

/* ---- the keys --------------------------------------------------------------------------- */
static u8 twrap(void) {                 /* the kinds of wrapping while text is typed */
  u16 x; u16 o; u8 c;
  if (!me->o.wrap || !me->o.wlen) return 0;
  x = colat(w.ls, w.cu); if (x <= me->o.wlen) return 0;
  if (me->o.wrap == 1) return 1;
  for (o = w.cu; o > w.ls && (c = by(o - 1)) != ' ' && c != '\t'; o--) ;
  if (o > w.ls && o < w.cu) { u16 cu = w.cu; to(o); ins1(one('\n'), 1); to(cu + 1); dr = 3; }
  return 0;
}
static void moved(u8 c, u8 sh, u8 col) {        /* a moving command; sh: with a growing block, col: of columns */
  u16 p = WH0 - 1, l0;
  l0 = w.cl;
  if (sh) { if (!shm || (w.mk & 3) != 1 || (w.mk & 4) != col) { w.mk = 0; mark(col); shm = 1; } }
  else if (shm) { shm = 0; if ((w.mk & 3) == 1) { fix(); if (!me->o.pers) { w.mk = 0; dr = 3; } } }
  switch (c) {
  case C_UP: if (w.cl) vert(w.cl - 1); break;
  case C_DOWN: if (w.cl < w.nl) vert(w.cl + 1); break;
  case C_LEFT: { u8 n = four(1); if (n > 1) w.cu -= n; else left(); lr = 1; break; }
  case C_RIGHT: { u8 n = four(0); if (n > 1) w.cu += n; else right(); lr = 1; break; }
  case C_WLEFT: wordl(); lr = 1; break;
  case C_WRIGHT: wordr(); lr = 1; break;
  case C_PGUP: scrl(-(i16)p); break;
  case C_PGDN: scrl(p); break;
  case C_HOME: w.cu = w.ls; lr = 1; break;
  case C_END: w.cu = eol(w.ls); lr = 1; break;
  case C_TOP: vert(0); break;
  case C_BOT: vert(w.nl); if (w.nl >= WH0 - 1 && w.tl > w.nl - (WH0 - 1)) { w.tl = w.nl - (WH0 - 1); w.tp = nth(w.tl); } break;
  case C_SUP: scrl(-1); break;
  case C_SDN: scrl(1); break;
  case C_TSCR: vert(w.tl); break;
  case C_BSCR: vert(w.tl + WH0 - 1); break;
  }
  if ((w.mk & 3) == 1) { if (w.mk & 4) dr = 3; else range(l0, w.cl); }
}
static void cmd(u8 c, u8 ch) {
  u8 k = 0, g;
  if (c <= C_BSCR && c) { ukey(c); moved(c, 0, 0); return; }
  g = c == C_ENTER || c == C_TAB ? C_ENTER : c == C_DELL || c == C_CHAR ? c : 0;       /* a word is taken back at once */
  if (c < C_UNDO || (c > C_REDO && c < C_BRACK) || c == C_CHAR || c == C_LIT) { if (g == C_CHAR && !blk1(ch) && blk1(by(w.cu - 1))) w.ug = 0; ukey(g); }
  if (shm && c != C_CHAR && c != C_NUMS && c != C_TWRAP && c != C_SYN) { if ((w.mk & 3) == 1) fix(); shm = 0; }
  if (c == C_ENTER || c == C_BS || c == C_DEL || c == C_CHAR || c == C_TAB) { if (shm) { fix(); shm = 0; } if (!me->o.pers && (w.mk & 3) == 2) { remove(); if (c == C_BS || c == C_DEL) return; } }
  k = lr; lr = 1;
  switch (c) {
  case C_CHAR: put(one(ch), 1); if (twrap()) call(C_PARA, 1); break;
  case C_ENTER: enter(); break;
  case C_BS: bs(); break;
  case C_DEL: dell(); break;
  case C_TAB: tab(); break;
  case C_DELE: del(w.cu, eol(w.cu) - w.cu); break;
  case C_DELW: delw(0); break;
  case C_DELWB: delw(1); break;
  case C_UNDO: undo(0); break;
  case C_REDO: undo(1); break;
  case C_INS: w.ovw = !w.ovw; break;
  case C_MARK: case C_CMARK: shm = 0; mark(c == C_CMARK ? 4 : 0); break;
  case C_MALL: w.m1 = 0; w.m2 = w.size; w.mk = w.size ? 2 : 0; dr = 3; break;
  case C_UNMARK: w.mk = 0; dr = 3; break;
  case C_COPY: scr(S_COPY, 0); break;
  case C_MOVE: scr(S_COPY, 1); break;
  case C_REMOVE: fix(); if (w.mk) { remove(); break; }  /* no block: the line, as C-y */ /* fall through */
  case C_DELL: { u16 a = w.ls, z = eol(w.ls); to(a); del(a, z - a + 1); break; }
  case C_BRACK: { u16 o = scr(S_BRACK, 0); if (o <= w.size) to(o); break; }
  case C_NUMS: me->o.nums = !me->o.nums; dr = 3; break;
  case C_TWRAP: me->o.vtab = me->o.vtr = !me->o.vtab; dr = 3; break;
  case C_SYN: me->o.syn = !me->o.syn; dr = 3; break;
  case C_BM: bmk(0); break; case C_BMN: bmk(1); break; case C_BMP: bmk(2); break; case C_BMF: bmk(3); break;
  case C_REFR: scr(S_REFR, 0); break;
  default: lr = k; call(c, 0);
  }
}
u16 BANKED(me_op)(u8 op, u16 a, u8 *p, u16 n) {
  u16 r = 0; u8 ob = banklk;
  banklk = B41;
  if (op < O_NTH) {                     /* only reading */
    memcpy(&w, &me->w, HOT);
    switch (op) {
    case O_RD: r = rd(a, p, n); break;
    case O_BOL: r = bol(a); break;
    case O_EOL: r = eol(a); break;
    case O_LINEAT: r = lineat(a); break;
    }
    banklk = ob; return r;
  }
  in();
  switch (op) {
  case O_NTH: r = nth(a); break;
  case O_INS: r = ins(a, p, n); break;
  case O_DEL: del(a, n); break;
  case O_INSR: r = insr(a, n, *(u16 *)p); break;
  case O_PUT: if (a) { u16 e = w.cu; left(); a = w.cu; del(a, e - a); } put(p, (u8)n); lr = 1; break;
  case O_STRIP: {                       /* CR LF -> LF. a = 0: are there as many CRs as LFs? 1: does it, the number of them */
    u16 o, d = 0; u16 k, j; u8 *t = me->tb;
    if (!a) { for (o = 0; o < w.size; o += k) { k = rd(o, t, TBUF); d += crs(t, k); } r = d && d == w.nl; break; }
    for (o = 0; o < w.size; o += k) {
      k = rd(o, t, TBUF); if (o + k < w.size && t[k - 1] == 13 && k > 1) k--;
      j = strip(t, k); r += k - j; if (j) fr_(d, t, j, 1); d += j;
    }
    w.gl += w.size - d; w.gs = w.size = d; break; }
  case O_BLK: { u16 x, y; fix(); r = bl(&x, &y); if (r) { w.m1 = x; w.m2 = y; } break; }
  case O_GOTO: to(a); lr = 1; break;
  case O_LINE: vert(a); lr = 1; break;
  case O_CENT: if (a == 16) { if (w.cl > w.tl + 16) cent(16); else if (w.cl < w.tl + 5) cent(5); break; }        /* a text that was found */
    if (n || w.cl < w.tl || w.cl >= w.tl + WH0) cent((u8)a); break;
  case O_KEY: ukey((u8)a); break;
  case O_NEW: r = newwin(); break;
  case O_FREE: freewin(); break;
  case O_LOADSEG:                       /* a = 0: room for 16 KB, the segment and the place for them; else: a bytes were read there */
    if (!a) { if (!w.gl && !need(1)) break; r = w.sg[(u8)(w.gs >> 14)]; n = w.gs & 0x3FFF; me->rv = n; me->rc = 0x4000 - n; if (me->rc > w.gl) me->rc = w.gl; }
    else { u16 o = w.gs; w.gs += a; w.gl -= a; w.size += a; w.nl += count(o, w.gs); } break;
  case O_SET: lowb = 0; dr = 3; lr = 1; shm = 0; break;
  case O_SWITCH: swtch((u8)a); break;
  case O_CMD: { u16 l = w.cl; u8 d = dr; cmd((u8)a, a >> 8); if (d == 1 && w.cl != l) dr = 3; break; }
  case O_MOVE: w.ug = 0; ukey((u8)a); { u16 l = w.cl; u8 d = dr; moved((u8)a, 1, a >> 8); if (d == 1 && w.cl != l) dr = 3; } break;
  case O_NOFND: w.f1 = w.f2 = 0; range(w.cl, w.cl); break;
  case O_MARK: w.mk = 0; dr = 3; break;
  case O_REM: remove(); break;
  }
  con_brk();
  out(); banklk = ob;
  if (lowb && op == O_INS) r = 0;
  return r;
}
#endif
