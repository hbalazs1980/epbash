/* diff: the usual and the unified format, whole directories (Myers' algorithm, as GNU diff has it) */
#include "sh.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
#ifdef HOST
static u16 lfs(cc *p, u16 n) { u16 i; for (i = 0; i < n; i++) if (p[i] == '\n') break; return i; }
#else
#define lfs lfscan
#endif
/* a file: a record of 4 bytes for every line, 24 bits of it are a hash; the lines are read again when they are printed. The records are in
   RAM segments (4096 in each), or on the heap when there is none. A bit for every line: it is changed */
#define NS 4
#define NMAXL 16000
typedef struct { Str *s; cc *nm; u16 n; u8 *ch; u16 at; u8 nolf; } Fl;      /* ch: the bits; the one before the first line and the one after the last are 0 */
typedef struct { u8 *pa, *pb, sa, sb; u16 n; u8 t; } Rn;
typedef struct { Str *hs; u8 *m[4]; u8 sg[4][NS]; u8 far_, cs; u16 lim; Rn r; union { u16 h; u8 b[4]; } a, b;  u8 *qa, *qb; } Wk;       /* qa, qb: one byte of the hash of every line, 0 without memory for them: most lines differ there already */     /* m, sg: a, b, and both without the lines the other one does not have */
static Fl *fa, *fb; static Wk *wk;
static i16 *fd_, *bd_; static u16 vmax;
static const u8 bit_[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };
#define CH(f, i) chg((f)->ch, (i) + 1)
#define SET(f, i) chs((f)->ch, (i) + 1)
#define CLR(f, i) chc((f)->ch, (i) + 1)
static u8 chg(u8 *c, u16 i) { return c[i >> 3] & bit_[(u8)i & 7]; }
static void chs(u8 *c, u16 i) { c[i >> 3] |= bit_[(u8)i & 7]; }
static void chc(u8 *c, u16 i) { c[i >> 3] &= ~bit_[(u8)i & 7]; }
static u8 *bits(u16 n) { u8 *p = xm((n >> 3) + 2); memset(p, 0, (n >> 3) + 2); return p; }
static u8 anych(Fl *f) { u16 i; for (i = 0; i < (f->n >> 3) + 2; i++) if (f->ch[i]) return 1; return 0; }
/* ---- the records */
static void rdh(u8 k, u16 i, void *t) { if (wk->far_) far_rd(wk->sg[k][i >> 12], (i & 0xFFF) << 2, t, 4); else memcpy(t, wk->m[k] + i * 4u, 4); }
static u8 wrh(u8 k, u16 i, void *t) {
  if (!wk->far_) { memcpy(wk->m[k] + i * 4u, t, 4); return 0; }
#ifndef HOST
  { u8 *q = &wk->sg[k][i >> 12]; Str *z = wk->hs;
    if (!*q) { if (i >= NMAXL || !(*q = (u8)seg_mc())) { *q = 0; return 1; } z->segs[z->nseg++] = *q; }
    far_wr(*q, (i & 0xFFF) << 2, t, 4); }
#endif
  return 0;
}
static u8 same3(u8 k, u16 i, u8 l, u16 j) { Wk *w = wk; rdh(k, i, &w->a); rdh(l, j, &w->b); return w->a.h == w->b.h && w->a.b[2] == w->b.b[2]; }
#ifndef HOST
/* compares records in two segments, both are seen through page 1 (the code of the core is not there meanwhile); n: how many are left */
static void runf(Rn *r) __naked {
  (void)r;
__asm
	push	ix
	push	hl
	pop	ix
	ld	l, 0 (ix)
	ld	h, 1 (ix)
	ld	e, 2 (ix)
	ld	d, 3 (ix)
	in	a, (0xB1)
	push	af
1$:	ld	a, 4 (ix)
	out	(0xB1), a
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	a, (hl)
	inc	hl
	inc	hl
	ld	8 (ix), a
	ld	a, 5 (ix)
	out	(0xB1), a
	ex	de, hl
	ld	a, (hl)
	cp	c
	jr	nz, 9$
	inc	hl
	ld	a, (hl)
	cp	b
	jr	nz, 9$
	inc	hl
	ld	a, (hl)
	cp	8 (ix)
	jr	nz, 9$
	inc	hl
	inc	hl
	ex	de, hl
	ld	c, 6 (ix)
	ld	b, 7 (ix)
	dec	bc
	ld	6 (ix), c
	ld	7 (ix), b
	ld	a, b
	or	c
	jr	nz, 1$
9$:	pop	af
	out	(0xB1), a
	pop	ix
	ret
__endasm;
}
static void runb(Rn *r) __naked {       /* the same backwards: the pointers are at the third bytes */
  (void)r;
__asm
	push	ix
	push	hl
	pop	ix
	ld	l, 0 (ix)
	ld	h, 1 (ix)
	ld	e, 2 (ix)
	ld	d, 3 (ix)
	in	a, (0xB1)
	push	af
1$:	ld	a, 4 (ix)
	out	(0xB1), a
	ld	c, (hl)
	dec	hl
	ld	b, (hl)
	dec	hl
	ld	a, (hl)
	dec	hl
	dec	hl
	ld	8 (ix), a
	ld	a, 5 (ix)
	out	(0xB1), a
	ex	de, hl
	ld	a, (hl)
	cp	c
	jr	nz, 9$
	dec	hl
	ld	a, (hl)
	cp	b
	jr	nz, 9$
	dec	hl
	ld	a, (hl)
	cp	8 (ix)
	jr	nz, 9$
	dec	hl
	dec	hl
	ex	de, hl
	ld	c, 6 (ix)
	ld	b, 7 (ix)
	dec	bc
	ld	6 (ix), c
	ld	7 (ix), b
	ld	a, b
	or	c
	jr	nz, 1$
9$:	pop	af
	out	(0xB1), a
	pop	ix
	ret
__endasm;
}
#endif
/* how many lines are the same from x in a and y in b, at most m; bk = 2: backwards, before x and y */
static u16 run_(u16 x, u16 y, u16 m, u8 bk) {
  Wk *w = wk; u8 k = w->cs; u16 r = 0;
#ifndef HOST
  if (w->far_) {
    Rn *q = &w->r; u16 l, kx, ky;
    while (m) {
      if (bk) { x--; y--; }
      kx = x & 0xFFF; ky = y & 0xFFF; if (bk) l = (kx < ky ? kx : ky) + 1; else l = 4096 - (kx < ky ? ky : kx);
      if (l > m) l = m;
      q->pa = (u8 *)(0x4000 + (kx << 2) + bk); q->pb = (u8 *)(0x4000 + (ky << 2) + bk); q->sa = w->sg[k][x >> 12]; q->sb = w->sg[k + 1][y >> 12]; q->n = l;
      if (bk) runb(q); else runf(q);
      l -= q->n; r += l; if (q->n) break;
      m -= l; if (bk) { l--; x -= l; y -= l; } else { x += l; y += l; }
    }
    return r;
  }
#endif
  { u8 *p = w->m[k] + x * 4u, *q = w->m[k + 1] + y * 4u;
    for (; r < m; r++) { if (bk) { p -= 4; q -= 4; } if (*(u16 *)p != *(u16 *)q || p[2] != q[2]) break; if (!bk) { p += 4; q += 4; } } }
  return r;
}
#define fwd(x, y, m) run_(x, y, m, 0)
#define bwd(x, y, m) run_(x, y, m, 2)
#ifndef HOST
typedef struct { char *p; u8 m, g; u16 h; } Hs;         /* the hash of at most m characters, the end of the line stops it */
static void hash_(Hs *z) __naked {
  (void)z;
__asm
	push	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	push	de
	pop	iy			; IYL = m, IYH = g
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
1$:	ld	a, (bc)
	cp	#10
	jr	z, 2$
	inc	bc
	ld	d, h
	ld	e, l
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	or	a
	sbc	hl, de
	ld	e, a
	ld	d, #0
	add	hl, de			; h = 31 h + c
	.db	0xFD
	ld	a, h
	rlca
	xor	e
	.db	0xFD
	ld	h, a			; g = g << 1 ^ c
	.db	0xFD
	dec	l
	jr	nz, 1$
2$:	ex	(sp), hl
	ld	(hl), c
	inc	hl
	ld	(hl), b
	inc	hl
	push	iy
	pop	de
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	pop	de
	ld	(hl), e
	inc	hl
	ld	(hl), d
	ret
__endasm;
}
#endif
static u8 dq, du, dr, dN, di, dw, dbl, dcr; static u16 dcx;
static void again(Str *s) {
  s->eof = 0; s->pos = 0;
  if (s->type == S_FILE) str_seek(s, 0);
  else if (s->type == S_MEM && (s->nseg || s->spill >= 0)) { s->rp = 0; s->len = 0; }
}
static Str *inp(cc *f) {
  Str *s, *m;
  if (!eq(f, "-")) return str_open(f, 0);
  m = str_mem(); s = fd[0]; if (s) str_copy(s, m); str_rewind(m);
  return m;
}
static void many(Fl *f) { errs("diff", f->nm, "too many lines for the memory"); sh_abort(1); }
static void rdall(Fl *f) {              /* counts and hashes the lines */
  u16 n = 0, m, k, h; u8 g, c, e = 0, sp, w = f == fb, sp_ = dw | dbl | di | dcr; char *p; Str *s = f->s; union { u16 h; u8 b[4]; } r;
  if (!wk->far_) {                      /* on the heap: how many are there? */
    while ((m = sfill(s)) != 0) {
      p = s->buf + s->pos; s->pos += m; e = p[m - 1] != '\n';
      while (m) { k = lfs(p, m); if (k == m) break; n++; k++; p += k; m -= k; }
    }
    n += e;
    if (n > NMAXL || heap_free() / 4 < n + 250) many(f);
    wk->m[w] = xm(n * 4 + 4); again(s); n = 0;
  }
  h = 0; g = 1; sp = 0; c = '\n'; r.b[3] = 0;
  while ((m = sfill(s)) != 0) for (p = s->buf + s->pos, s->pos += m; m; m--) {
#ifndef HOST
    if (!sp_) {                         /* (this is where the time goes) */
      Hs z; z.p = p; z.m = k = m > 255 ? 255 : (u8)m; z.g = g; z.h = h; hash_(&z);
      h = z.h; g = z.g; k -= z.m; if (k) c = 0;
      p += k; m -= k; if (!m) break;
    }
#endif
    c = *p++;
    if (c == '\n') { r.h = h; r.b[2] = g; if (wrh(w, n++, &r)) many(f); h = 0; g = 1; sp = 0; continue; }
    if (dw | dbl) { if (isws(c) || c == '\r') { sp = 1; continue; } if (sp && dbl) { h = (h << 5) - h + 32; g += 32; } sp = 0; }
    if (c == '\r' && dcr) continue;
    if (di) c = lo(c);
    h = (h << 5) - h + c; g = (u8)(g << 1 | g >> 7) ^ c;
    c = 0;
  }
  f->nolf = c != '\n';
  if (f->nolf) { r.h = h; r.b[2] = dw | dbl ? g : ~g; if (wrh(w, n++, &r)) many(f); }
  f->n = n; f->at = 0; f->ch = bits(n);
  again(s);
}
static void rdone(Fl *f) { xf(f->ch); f->ch = 0; str_close(f->s); f->s = 0; }
/* the middle of a shortest way from (x0, y0) to (x1, y1); when it would be very long: the end of the best part of a way */
#ifndef HOST
/* the inner loop of middle(), some five times as fast as in C: goes over the diagonals until the next lines there have the same hash or the two ways
   may meet, C does that one. The operands are written into the code (mf_: forwards, mb_: backwards) */
extern u16 mf_a, mf_b, mf_o, mb_a, mb_b, mb_o; extern u8 mf_n, mb_n, mf_j[2], mb_j[2], mf_z, mb_z;
static u16 mfwd(i16 *p) __naked {           /* p: the diagonal below the first one; mf_n: how many */
  (void)p; __asm
mf1:	ld	e, (hl)			; t = p[-1], u = p[1]
	inc	hl
	ld	d, (hl)
	inc	de			; t + 1
	inc	hl
	inc	hl
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	ld	a, e
	sub	c
	ld	a, d
	sbc	a, b
	jp	p, mf2
	ld	e, c
	ld	d, b
mf2:	dec	hl
	dec	hl
	ld	(hl), d			; p[0] = x
	dec	hl
	ld	(hl), e
	push	hl
_mf_j::	jr	mf3			; (or two NOPs: do the two ways meet here?)
_mf_o == . + 1
	ld	bc, #0
	add	hl, bc
	ld	a, e
	sub	(hl)
	inc	hl
	ld	a, d
	sbc	a, (hl)
	jp	p, mf4
mf3:
_mf_a == . + 1
	ld	hl, #0			; the hashes of the two lines
	add	hl, de
	ld	a, (hl)
_mf_b == . + 1
	ld	hl, #0
	add	hl, de
	cp	(hl)
_mf_z::	jp	z, mf4
	ld	hl, (_mf_b)
	inc	hl
	inc	hl
	ld	(_mf_b), hl
	pop	hl
	ld	bc, #-6
	add	hl, bc
	ld	bc, #_mf_n
	ld	a, (bc)
	dec	a
	ld	(bc), a
	jp	nz, mf1
	ret
mf4:	pop	hl			; C looks at this one
	ret
_mf_n::	.db	0
  __endasm;
}
static u16 mbwd(i16 *p) __naked {           /* p: the diagonal below the first one; mb_n: how many */
  (void)p; __asm
mb1:	ld	e, (hl)			; t = p[-1], u = p[1]
	inc	hl
	ld	d, (hl)
	inc	hl
	inc	hl
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	dec	bc			; u - 1
	ld	a, e
	sub	c
	ld	a, d
	sbc	a, b
	jp	m, mb2
	ld	e, c
	ld	d, b
mb2:	dec	hl
	dec	hl
	ld	(hl), d			; p[0] = x
	dec	hl
	ld	(hl), e
	push	hl
_mb_j::	jr	mb3			; (or two NOPs: do the two ways meet here?)
_mb_o == . + 1
	ld	bc, #0
	add	hl, bc
	ld	a, (hl)
	sub	e
	inc	hl
	ld	a, (hl)
	sbc	a, d
	jp	p, mb4
mb3:
_mb_a == . + 1
	ld	hl, #0			; the hashes of the two lines
	add	hl, de
	ld	a, (hl)
_mb_b == . + 1
	ld	hl, #0
	add	hl, de
	cp	(hl)
_mb_z::	jp	z, mb4
	ld	hl, (_mb_b)
	inc	hl
	inc	hl
	ld	(_mb_b), hl
	pop	hl
	ld	bc, #-6
	add	hl, bc
	ld	bc, #_mb_n
	ld	a, (bc)
	dec	a
	ld	(bc), a
	jp	nz, mb1
	ret
mb4:	pop	hl			; C looks at this one
	ret
_mb_n::	.db	0
  __endasm;
}
#endif
static u16 mx, my;
static void middle(u16 x0, u16 x1, u16 y0, u16 y1) {
  i16 *f, *b; i16 dmin = (i16)(x0 - y1), dmax = (i16)(x1 - y0), fm = (i16)(x0 - y0), bm = (i16)(x1 - y1), fmin = fm, fmax = fm, bmin = bm, bmax = bm, d, t, u; u8 odd = (u8)(fm - bm) & 1; i16 x, y, a0 = x0, a1 = x1, b0 = y0, b1 = y1;       /* (signed: a diagonal can begin before the first line) */
  u16 c = wk->lim; u8 *qa = wk->qa, *qb = wk->qb;
#ifndef HOST
  u16 n; u8 k;
#define JR3 0x0C18                      /* JR mf3, JR mb3 */
#endif
  if (x1 - x0 + (y1 - y0) <= vmax) { f = fd_ - (dmin - 1); b = bd_ - (dmin - 1); }
  else { t = vmax / 2; f = fd_ + (t - fm); b = bd_ + (t - bm); if (c > (u16)t - 1) c = t - 1; }       /* (only the diagonals which can be reached) */
#ifndef HOST
  t = x1 - x0 + (y1 - y0); if ((u16)t > vmax) t = vmax;  /* (what was not reached yet never meets) */
  t += 2; fd_[0] = -1; bd_[0] = 32767; memcpy(fd_ + 1, fd_, t * 2); memcpy(bd_ + 1, bd_, t * 2);
#endif
  f[fm] = (i16)x0; b[bm] = (i16)x1;
  for (;;) {
    chkint();
    if (fmin > dmin) f[--fmin - 1] = -1; else ++fmin;
    if (fmax < dmax) f[++fmax + 1] = -1; else --fmax;
#ifdef HOST
    for (d = fmax; d >= fmin; d -= 2) {
      t = f[d - 1]; u = f[d + 1]; x = t < u ? u : t + 1; y = x - d;
      if (x < a1 && y < b1 && (!qa || qa[x] == qb[y])) { t = a1 - x; u = b1 - y; x += fwd(x, y, t < u ? t : u); }
      f[d] = x;
      if (odd && bmin <= d && d <= bmax && b[d] <= x) { mx = x; my = x - d; return; }
    }
#else
    d = fmax; if ((n = (fmax - fmin + 2) >> 1) != 0) {
      mf_a = (u16)qa; mf_b = (u16)qb - d; mf_o = (u16)b - (u16)f; mf_z = qa ? 0xCA : 0xC3; *(u16 *)mf_j = odd ? 0 : JR3;
      do {
        k = n > 255 ? 255 : (u8)n; mf_n = k; x = mfwd(f + d - 1); k -= mf_n; n -= k; d -= k; d -= k;
        if (!mf_n) continue;
        y = x - d;
        if (x < a1 && y < b1 && (!qa || qa[x] == qb[y])) { t = a1 - x; u = b1 - y; x += fwd(x, y, t < u ? t : u); }
        f[d] = x;
        if (odd && bmin <= d && d <= bmax && b[d] <= x) { mx = x; my = x - d; return; }
        n--; d -= 2; mf_b += 2;
      } while (n);
    }
#endif
    if (bmin > dmin) b[--bmin - 1] = 32767; else ++bmin;
    if (bmax < dmax) b[++bmax + 1] = 32767; else --bmax;
#ifdef HOST
    for (d = bmax; d >= bmin; d -= 2) {
      t = b[d - 1]; u = b[d + 1]; x = t < u ? t : u - 1; y = x - d;
      if (a0 < x && b0 < y && (!qa || qa[x - 1] == qb[y - 1])) { t = x - a0; u = y - b0; x -= bwd(x, y, t < u ? t : u); }
      b[d] = x;
      if (!odd && fmin <= d && d <= fmax && x <= f[d]) { mx = x; my = x - d; return; }
    }
#else
    d = bmax; if ((n = (bmax - bmin + 2) >> 1) != 0) {
      mb_a = (u16)qa - 1; mb_b = (u16)qb - 1 - d; mb_o = (u16)f - (u16)b; mb_z = qa ? 0xCA : 0xC3; *(u16 *)mb_j = !odd ? 0 : JR3;
      do {
        k = n > 255 ? 255 : (u8)n; mb_n = k; x = mbwd(b + d - 1); k -= mb_n; n -= k; d -= k; d -= k;
        if (!mb_n) continue;
        y = x - d;
        if (a0 < x && b0 < y && (!qa || qa[x - 1] == qb[y - 1])) { t = x - a0; u = y - b0; x -= bwd(x, y, t < u ? t : u); }
        b[d] = x;
        if (!odd && fmin <= d && d <= fmax && x <= f[d]) { mx = x; my = x - d; return; }
        n--; d -= 2; mb_b += 2;
      } while (n);
    }
#endif
    if (!--c) break;
  }
  /* it costs too much: the way which has got the furthest, forwards or backwards */
  { u16 bf = 0, bb = 0, k, fx = x0, fy = y0;
    mx = x1; my = y1;
    for (d = fmax; d >= fmin; d -= 2) {
      x = f[d]; if (x > a1) x = a1; y = x - d; if (y > b1) { y = b1; x = y + d; }
      if (x < a0 || y < b0) continue;
      k = (u16)(x - a0) + (u16)(y - b0); if (k > bf) { bf = k; fx = x; fy = y; }
    }
    for (d = bmax; d >= bmin; d -= 2) {
      x = b[d]; if (x < a0) x = a0; y = x - d; if (y < b0) { y = b0; x = y + d; }
      if (x > a1 || y > b1) continue;
      k = (u16)(a1 - x) + (u16)(b1 - y); if (k > bb) { bb = k; mx = x; my = y; }
    }
    if (bf >= bb) { mx = fx; my = fy; }
  }
}
static void comp(u16 x0, u16 x1, u16 y0, u16 y1) {
  u16 a, b;
  for (;;) {
    a = x1 - x0; b = y1 - y0; if (b < a) a = b; a = fwd(x0, y0, a); x0 += a; y0 += a;
    a = x1 - x0; b = y1 - y0; if (b < a) a = b; a = bwd(x1, y1, a); x1 -= a; y1 -= a;
    if (x0 == x1) { while (y0 < y1) { SET(fb, y0); y0++; } return; }
    if (y0 == y1) { while (x0 < x1) { SET(fa, x0); x0++; } return; }
    middle(x0, x1, y0, y1);
    a = mx; b = my;
    comp(x0, a, y0, b); x0 = a; y0 = b;
  }
}
/* moves the groups of changed lines to where they join others, or as far down as possible */
static void shift(Fl *f, Fl *g) {
  u16 i = 0, j = 0, e = f->n, s, r, k; u8 *c = f->ch, *o = g->ch, w = f == fb;
#define EQ(x, y) same3(w, x, w, y)
#define C(i) chg(c, (i) + 1)
#define O(i) chg(o, (i) + 1)
  for (;;) {
    while (i < e && !C(i)) { while (O(j)) j++; j++; i++; }
    if (i == e) break;
    s = i; i++; while (C(i)) i++;
    while (O(j)) j++;
    do {
      r = i - s;
      while (s && EQ(s - 1, i - 1)) { s--; SET(f, s); i--; CLR(f, i); while (s && C(s - 1)) s--; j--; while (O(j)) j--; }
      k = j && O(j - 1) ? i : e;
      while (i != e && EQ(s, i)) { CLR(f, s); s++; SET(f, i); i++; while (C(i)) i++; j++; while (O(j)) { k = i; j++; } }
    } while (r != i - s);
    while (k < i) { s--; SET(f, s); i--; CLR(f, i); j--; while (O(j)) j--; }
  }
}
/* ---- output ------------------------------------------------------- */
static void lines(Fl *f, u16 a, u16 b, char m) {        /* the lines a ... b - 1, with m before them (0: nothing is printed) */
  Str *s = f->s; u16 n, k; u8 start; char *p;
  while (f->at < b) {
    if (m && f->at >= a) { if (tty(1)) { outs(m == '-' || m == '<' ? "\033[31m" : m == '+' || m == '>' ? "\033[32m" : ""); } outc(m); if (!du) outc(' '); }
    for (start = 0; !start && (n = sfill(s)) != 0; s->pos += k) {
      p = s->buf + s->pos; k = lfs(p, n); if (k < n) { k++; start = 1; }
      if (m && f->at >= a) sputn(fd[1], p, k);
    }
    if (m && f->at >= a) { if (!start) outs("\n\\ No newline at end of file\n"); if (tty(1) && m != ' ') outs("\033[0m"); }
    f->at++;
  }
}
static void rng(u16 a, u16 b) {         /* lines a ... b - 1 */
  if (du) { outn(b == a ? a : a + 1); if (b - a != 1) { outc(','); outn(b - a); } }
  else { outn(b == a ? a : a + 1); if (b > a + 1) { outc(','); outn(b); } }
}
static void name(char m, Fl *f, cc *nm) {
  u8 i; Ent *e; char *t, *u; Sb b;
  for (i = 0; i < 3; i++) outc(m);
  outc(' '); outs(nm); outc('\t');
  e = xm(sizeof(Ent)); sb_init(&b); t = sdup("%Y-%m-%d %H:%M:%S");
  if (f->s->type != S_FILE || fs_stat(nm, e)) date_text(t, &b, 0, 0xFFFF); else date_text(t, &b, e->time, e->date);
  xf(e); xf(t); u = sb_done(&b); outln(u); xf(u);
}
static void show(void) {
  u16 i = 0, j = 0, x, y, x2, y2, k, m; u8 first = 1;
#define A(i) CH(fa, i)
#define B_(i) CH(fb, i)
  for (;;) {
    while (i < fa->n && !A(i) && !B_(j)) i++, j++;
    if (i >= fa->n && j >= fb->n) break;
    x = i; y = j;
    if (!du) {
      while (A(i)) i++;
      while (B_(j)) j++;
      rng(x, i); outc(x == i ? 'a' : y == j ? 'd' : 'c'); rng(y, j); nl();
      lines(fa, x, i, '<'); if (x < i && y < j) outln("---"); lines(fb, y, j, '>');
      continue;
    }
    if (first) { name('-', fa, fa->nm); name('+', fb, fb->nm); first = 0; }
    for (;;) {                          /* the end of the hunk: groups at most 2 * dcx lines apart belong together */
      while (A(i)) i++;
      while (B_(j)) j++;
      for (k = 0; i + k < fa->n && !A(i + k) && !B_(j + k); k++) if (k > 2 * dcx) break;
      if (k > 2 * dcx || (i + k >= fa->n && !B_(j + k))) break;
      i += k; j += k;
    }
    k = x < dcx ? x : dcx; x -= k; y -= k; m = fa->n - i; if (m > dcx) m = dcx; x2 = i + m; y2 = j + m;
    if (tty(1)) outs("\033[36m");
    outs("@@ -"); rng(x, x2); outs(" +"); rng(y, y2); outs(" @@"); if (tty(1)) outs("\033[0m"); nl();
    while (x < x2 || y < y2) {
      for (k = x; k < x2 && !A(k) && !B_(y + k - x); k++) ;
      lines(fa, x, k, ' '); y += k - x; lines(fb, 0, y, 0); x = k;
      for (k = x; A(k); k++) ;
      lines(fa, x, k, '-'); x = k;
      for (k = y; B_(k); k++) ;
      lines(fb, y, k, '+'); y = k;
    }
    i = x2; j = y2;
  }
}
/* ---- files and directories ---------------------------------------- */
static char *opts;                      /* for the line "diff -r a b" */
/* a line which the other file does not have cannot be in the common part: big files are compared without them (2 bits for a hash) */
static void thin(u8 k, u8 *kept, u16 *nk) {
  Fl *f = k ? fb : fa, *g = k ? fa : fb; Wk *w = wk; u16 i, m, z; u8 *t; 
  z = heap_free() > 9000 ? 4096 : 1024; t = xm(z); memset(t, 0, z); z = (z << 3) - 1;
#define H1 ((u16)(w->a.h ^ (u16)w->a.b[2] << 7) & z)
#define H2 ((u16)((w->a.h >> 5 | w->a.h << 11) + ((u16)w->a.b[2] << 5) + w->a.b[2]) & z)
  for (i = 0; i < g->n; i++) { rdh(k ^ 1, i, &w->a); m = H1; t[m >> 3] |= bit_[(u8)m & 7]; m = H2; t[m >> 3] |= bit_[(u8)m & 7]; }
  chkint();
  for (i = m = 0; i < f->n; i++) { rdh(k, i, &w->a); if (chg(t, H1) && chg(t, H2)) { chs(kept, i); if (wrh(k + 2, m++, &w->a)) many(f); } }
  *nk = m; xf(t); chkint();
}
static void fat(Fl *f, u8 *kept, u8 *all) {     /* the bits of the thin file (f->ch) belong to these lines of the whole one */
  u16 i, m = 0; u8 *c = f->ch;
  for (i = 0; i < f->n; i++) if (!chg(kept, i) || chg(c, ++m)) chs(all, i + 1);
  xf(c); xf(kept); f->ch = all;
}
#ifndef BIGN
#define BIGN 1200
#endif
static void work(void) {                /* finds the differences of fa and fb */
  u16 k, na, nb; u8 *ka = 0, *kb = 0, *ca = 0, *cb = 0;
  wk = xm(sizeof(Wk)); memset(wk, 0, sizeof(Wk));
#ifndef HOST
  wk->hs = str_mem(); wk->hs->segs = xm(4 * NS);        /* (the segments of a stream are freed by an abort, too) */
  if ((k = seg_mc()) != 0) { wk->hs->segs[0] = wk->sg[0][0] = (u8)k; wk->hs->nseg = 1; wk->far_ = 1; }
#endif
  rdall(fa); rdall(fb); na = fa->n; nb = fb->n; wk->lim = 400;
  if (na + nb > (wk->far_ ? BIGN : 400)) {
    if (!wk->far_) {                    /* on the heap: in the same place, the records are read again after it */
#ifdef HOST
      if (na + nb > BIGN) { wk->m[2] = xm(na * 4 + 4); wk->m[3] = xm(nb * 4 + 4); } else
#endif
      { wk->m[2] = wk->m[0]; wk->m[3] = wk->m[1]; }
    }
    ka = bits(na); kb = bits(nb); thin(0, ka, &na); thin(1, kb, &nb);
    ca = fa->ch; cb = fb->ch; fa->ch = bits(na); fb->ch = bits(nb); wk->cs = 2; wk->lim = 200;
  }
  k = heap_free(); k = k < 1700 ? 50 : (k - 1500) / 4; if (k > heap_big() / 4) k = heap_big() / 4; vmax = na + nb + 3; if (vmax > k) vmax = k;
#ifdef VMX
  vmax = VMX;
#endif
  fd_ = xm(vmax * 2 + 2); bd_ = xm(vmax * 2 + 2); vmax -= 3;
  if (na + nb < 4000 && heap_big() > na + nb + 2000) { u8 t[4]; u8 *qa = wk->qa = xm(na + nb + 1), *qb = wk->qb = qa + na; for (k = 0; k < na; k++) { rdh(wk->cs, k, t); qa[k] = t[0]; } for (k = 0; k < nb; k++) { rdh(wk->cs + 1, k, t); qb[k] = t[0]; } }
  comp(0, na, 0, nb); xf(wk->qa); xf(bd_); xf(fd_);
  if (ka) { fat(fb, kb, cb); fat(fa, ka, ca); }
  if (wk->m[2] == wk->m[0] && ka && !wk->far_) {
    xf(wk->m[1]); xf(wk->m[0]); wk->m[2] = wk->m[3] = 0; ca = fa->ch; cb = fb->ch; rdall(fa); xf(fa->ch); fa->ch = ca; rdall(fb); xf(fb->ch); fb->ch = cb;
  }
  shift(fa, fb); shift(fb, fa);
#ifdef HOST
  for (k = 0; k < 4; k++) xf(wk->m[k]);
#else
  if (wk->far_) str_close(wk->hs); else { xf(wk->m[0]); xf(wk->m[1]); str_close(wk->hs); }
#endif
  xf(wk);
}
/* for mcdiff: the list of the differences, sorted; cr: a CR doesn't count. 0 = done, 1 / 2 = a / b can't be opened, 3 = binary */
u8 BANKED(df_make)(cc *a, cc *b, u8 cr, Dh **o, u16 *no) {
  Fl *f = xm(2 * sizeof(Fl)); u8 bin, r = 0; u16 i, j, n; Dh *h;
  memset(f, 0, 2 * sizeof(Fl)); fa = f; fb = f + 1; fa->nm = a; fb->nm = b; di = dw = dbl = 0; dcr = cr; *o = 0; *no = 0;
  fa->s = str_open(a, 0); if (!fa->s) { xf(f); return 1; }
  fb->s = str_open(b, 0); if (!fb->s) { str_close(fa->s); xf(f); return 2; }
  if (!df_same(fa->s, fb->s, &bin)) {
    if (bin) r = 3;
    else {
      work();
      for (h = 0; ; h = *o = xm((n + 1) * sizeof(Dh))) {     /* (first they are counted) */
        for (i = j = n = 0; ; n++) {
          while (i < fa->n && !CH(fa, i) && !CH(fb, j)) i++, j++;
          if (i >= fa->n && j >= fb->n) break;
          if (h) { h[n].x = i; h[n].y = j; h[n].st = 0; }
          while (CH(fa, i)) i++;
          while (CH(fb, j)) j++;
          if (h) { h[n].nx = i - h[n].x; h[n].ny = j - h[n].y; }
        }
        if (h) break;
      }
      *no = n;
    }
  }
  rdone(fa); rdone(fb); xf(f); return r;
}
static i16 files(cc *a, cc *b, u8 rec, u8 miss) {       /* miss: 1 / 2 = a / b does not exist, it counts as empty */
  Fl *f; u8 bin, r; i16 st = 0;
  f = xm(2 * sizeof(Fl)); memset(f, 0, 2 * sizeof(Fl)); fa = f; fb = f + 1;
  fa->nm = a; fb->nm = b;
  fa->s = miss == 1 ? str_mem() : inp(a); if (!fa->s) { errfs("diff", a); xf(f); return 2; }
  if (miss == 1) str_rewind(fa->s);
  fb->s = miss == 2 ? str_mem() : inp(b); if (!fb->s) { errfs("diff", b); str_close(fa->s); xf(f); return 2; }
  if (miss == 2) str_rewind(fb->s);
  r = df_same(fa->s, fb->s, &bin);
  if (r) goto out;
  if ((dq && !(di | dw | dbl)) || bin) { st = 1; outs(bin && !dq ? "Binary files " : "Files "); outs(a); outs(" and "); outs(b); outln(" differ"); goto out; }
  work();
  if (anych(fa) || anych(fb)) {
    st = 1;
    if (dq) { outs("Files "); outs(a); outs(" and "); outs(b); outln(" differ"); }
    else { if (rec) { outs("diff"); outs(opts); outc(' '); outs(a); outc(' '); outln(b); } show(); }
  }
out:
  rdone(fa); rdone(fb); xf(f);
  return st;
}
static u8 isdir(cc *p, u8 *no) { Ent *e = xm(sizeof(Ent)); u8 r = 0; *no = 0; if (!eq(p, "-")) { if (fs_stat(p, e)) *no = 1; else r = (e->attr & A_DIR) != 0; } xf(e); return r; }
static u8 list(cc *p, Vec *l) {
  Dir *d = xm(sizeof(Dir)); Ent *e = xm(sizeof(Ent)); u8 r = fs_opendir(d, p);
  vec_init(l); if (r) { if (dN) r = 0; else errfs("diff", p); } else while (fs_readdir(d, e)) vec_add(l, sdup(e->name));
  xf(d); xf(e); vec_sort(l, 0);
  return r;
}
static i16 dirs(cc *a, cc *b) {
  Vec x, y; u16 i = 0, j = 0; i16 r, st = 0, k; char *p, *q, *m; u8 da, db_, no;
  if (list(a, &x) | list(b, &y)) st = 2;
  while (i < x.n || j < y.n) {
    chkint();
    r = i >= x.n ? 1 : j >= y.n ? -1 : strcmp(x.v[i], y.v[j]);
    m = r <= 0 ? x.v[i] : y.v[j]; p = joinpath(a, m); q = joinpath(b, m); k = 0;
    da = r <= 0 && isdir(p, &no); db_ = r >= 0 && isdir(q, &no);
    if (dN && dr && (da || db_) && (da == db_ || r)) k = dirs(p, q);
    else if (r && (!dN || da || db_)) { outs("Only in "); outs(r < 0 ? a : b); outs(": "); outln(m); k = 1; }
    else if (r) k = files(p, q, 1, r < 0 ? 2 : 1);
    else if (da && db_) { if (dr) k = dirs(p, q); else { outs("Common subdirectories: "); outs(p); outs(" and "); outln(q); } }
    else if (da || db_) { outs("File "); outs(p); outs(da ? " is a directory while file " : " is a regular file while file "); outs(q); outln(db_ ? " is a directory" : " is a regular file"); k = 1; }
    else k = files(p, q, 1, 0);
    if (k > st) st = k;
    xf(p); xf(q);
    if (r <= 0) i++;
    if (r >= 0) j++;
  }
  vec_free(&x); vec_free(&y);
  return st;
}
B(c_diff) {
  i16 i = 1, st; char *p, *t; u8 a, b, na, nb; Sb o;
  dq = du = dr = dN = di = dw = dbl = dcr = 0; dcx = 3; sb_init(&o);
  for (; i < n && v[i][0] == '-' && v[i][1]; i++) {
    sb_c(&o, ' '); sb_s(&o, v[i]);
    for (p = v[i] + 1; *p; p++) switch (*p) {
      case 'q': dq = 1; break;
      case 'u': du = 1; break;
      case 'r': dr = 1; break;
      case 'N': dN = 1; break;
      case 'i': di = 1; break;
      case 'w': dw = 1; break;
      case 'b': dbl = 1; break;
      case 'a': break;
      case 'U': du = 1; if (p[1]) p++; else if (i + 1 < n) { p = v[++i]; sb_c(&o, ' '); sb_s(&o, p); } else goto use; dcx = (u16)atol_(p); while (isdg(p[1])) p++; break;
      default: goto use;
    }
  }
  if (n - i != 2) goto use;
  opts = sb_done(&o);
  a = isdir(v[i], &na); b = isdir(v[i + 1], &nb);
  if (na || nb) {
    if (dN && na != nb) st = files(v[i], v[i + 1], 0, na ? 1 : 2);
    else { if (na) { isdir(v[i], &a); errfs("diff", v[i]); } if (nb) { isdir(v[i + 1], &a); errfs("diff", v[i + 1]); } st = 2; }
  } else if (a && b) st = dirs(v[i], v[i + 1]);
  else if (a) { t = joinpath(v[i], basen(v[i + 1])); st = files(t, v[i + 1], 0, 0); xf(t); }
  else if (b) { t = joinpath(v[i + 1], basen(v[i])); st = files(v[i], t, 0, 0); xf(t); }
  else st = files(v[i], v[i + 1], 0, 0);
  xf(opts);
  return st;
use:
  p = sb_done(&o); xf(p);
  errs("usage", v[0], "[-uqrNbwi] [-U lines] file1 file2   (or two directories)"); return 2;
}
