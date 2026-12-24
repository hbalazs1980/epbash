/* inflate; unzip; the ZIP directories of mc */
#include "sh.h"
#ifndef HOST
#include "hal.h"
#endif
#ifndef HOST
i16 b_zcreate(char *t);
#else                                   /* (own functions are called without the thunk) */
#define b_zcreate zcreate
#define b_mkdirs mkdirs
#define b_want want
#define b_stamp stamp
#define b_under under
#endif
#include "zip.h"
#define B(x) i16 BANKED(x)(i16 n, char **v)
/* ---- inflate: the window is one or two RAM segments, each full one is written out.
   Pages of 256 bytes from ztp: 0 literal lengths, 1 literals, 2 distance lengths, 3 distances (tables for the next 8 bits),
   4 input, 5-8 CRC. The state between C and the assembly: */
static u8 ztp;                          /* the first page */
static u16 zbits; static u8 zcnt;       /* the next 8 bits, then zcnt (1-8) more */
static u8 zip_;                         /* the next byte of the input page */
static u16 zop;                         /* the next place in the window: 4000h-7FFFh */
static u8 zws, zerr, zlen; static u16 zdist;    /* the segment of the window; the match for zcopy */
static u32 zcrc;
static u8 zw[2], zn, zi; static u32 zpos, zleft; static Str *zin, *zs; static i16 zh, zb;
typedef struct { u16 cnt[16]; u16 f9, i9; u16 *sym; } Tree;
static Tree *zt; static u8 *zl;         /* the two trees, the code lengths and the symbols behind them */
static char *ztmp; static u8 *zmem;
#ifdef HOST
static u8 *hpg; static u8 *pg(u8 k) { return hpg + k * 256; }
extern u8 *host_seg(u8 s);
#else
#define pg(k) ((u8 *)((u16)(u8)(ztp + (k)) << 8))
extern u8 fs_seg;                       /* (hal.c) the data of fs_write is in this segment */
#endif
static void zfill(void) {               /* the next 256 bytes of the input */
  u8 *q = pg(4); u16 k = 256, m;
  zip_ = 0;
  while (k && zleft && (m = sfill(zin)) != 0) {
    if (m > k) m = k; if (m > zleft) m = (u16)zleft;
    memcpy(q, zin->buf + zin->pos, m); zin->pos += m; q += m; k -= m; zleft -= m;
  }
  if (k == 256) zerr |= 128;            /* (once more than the end is normal) */
  if (k == 256 && zerr & 64) zerr |= 1;
  if (zerr & 128) zerr |= 64;
}
static u8 zbyte(void) { u8 c = pg(4)[zip_]; if (!++zip_) zfill(); return c; }
static void zstart(void) { zfill(); zbits = zbyte(); zbits |= (u16)zbyte() << 8; zcnt = 8; }
static u8 bit(void) { u8 b = (u8)zbits & 1; zbits >>= 1; if (!--zcnt) { zbits |= (u16)zbyte() << 8; zcnt = 8; } return b; }
static u16 bits(u8 n) { u16 v = 0, m = 1; for (; n; n--) { if (bit()) v |= m; m <<= 1; } return v; }

#include "crc.h"
static void zout(u16 n) {               /* the first n bytes of the segment go out */
  u16 k, o;
  if (!n) return;
  crc_(n);
#ifndef HOST
  if (zh >= 0) { u16 r; fs_seg = zws; r = (u16)fs_write((u8)zh, (void *)0x4000, n); fs_seg = 0; if (r != n) goto bad; }
  else if (zb >= 0) { fs_seg = zws; fs_write((u8)zb, (void *)0x4000, n); fs_seg = 0; }
#else
  if (zh >= 0 && (u16)fs_write((u8)zh, host_seg(zws), n) != n) goto bad;
#endif
  if (zs) for (o = 0; o < n; o += k) { k = n - o > 256 ? 256 : n - o; far_rd(zws, o, ztmp, k); sputn(zs, ztmp, k); }
#ifndef HOST
  con_brk();
#endif
  chkint();
  return;
bad:
  errfs("write error", 0); sh_abort(1);
}
static void zflush(void) {              /* the segment is full */
  zout(0x4000); zpos += 0x4000; zop = 0x4000;
  zi ^= 1; if (zi >= zn) zi = 0; zws = zw[zi];
}
static void zput(cc *p, u16 n) {        /* stored data */
  u16 k;
  while (n) { k = 0x8000u - zop; if (k > n) k = n; far_wr(zws, zop - 0x4000, p, k); p += k; n -= k; zop += k; if (zop == 0x8000u) zflush(); }
}
static void zcopy(void) {               /* the match zlen + 3, zdist, in pieces */
  u16 n = zlen + 3, k, o; u32 p = zpos + (zop - 0x4000), q;
  if (zdist > p) { zerr |= 1; return; }
  while (n) {
    q = p - zdist; o = (u16)q & 0x3FFF; k = 0x4000 - o; if (k > n) k = n; if (k > zdist) k = zdist; if (k > 0x8000u - zop) k = 0x8000u - zop;    /* (zout uses ztmp too) */
    if (zdist > 0x4000 && zn < 2) { i16 h = zh >= 0 ? zh : zb; fs_seek((u8)h, q); fs_read((u8)h, ztmp, k); fs_seek((u8)h, zpos); }
    else far_rd(zw[zn > 1 ? (u8)(q >> 14) & 1 : 0], o, ztmp, k);
    zput(ztmp, k); n -= k; p += k;
  }
}
static u16 zlong(u8 t) {                /* a code of more than 8 bits, t: 0 literals, 1 distances */
  Tree *q = zt + t; u16 c = 0, f = q->f9, x = q->i9, k; u8 i;
  for (i = 0; i < 8; i++) c = c << 1 | bit();
  for (i = 9; i < 16; i++) {
    c = c << 1 | bit(); k = q->cnt[i];
    if (c - f < k) return q->sym[x + (c - f)];
    x += k; f = (f + k) << 1;
  }
  zerr |= 1; return 256;
}
static const u16 lb[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 | 1 << 8, 10 | 1 << 8, 12 | 1 << 8, 14 | 1 << 8, 16 | 2 << 8, 20 | 2 << 8, 24 | 2 << 8, 28 | 2 << 8,
  32 | 3 << 8, 40 | 3 << 8, 48 | 3 << 8, 56 | 3 << 8, 64 | 4 << 8, 80 | 4 << 8, 96 | 4 << 8, 112 | 4 << 8, 128 | 5 << 8, 160 | 5 << 8, 192 | 5 << 8, 224 | 5 << 8, 255 };       /* length - 3, extra bits */
static const u16 db_[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
#ifdef HOST
static u16 zsym(u8 t) { u8 i = (u8)zbits, l = pg(t * 2)[i], k; u16 s = pg(t * 2 + 1)[i] | (l & 128) << 1; if (!l) return zlong(t); for (k = l & 15; k; k--) bit(); return s; }
static void zcodes(void) {
  u16 s;
  while (!(zerr & 1)) {
    s = zsym(0);
    if (s < 256) { u8 c = (u8)s; far_wr(zws, zop - 0x4000, &c, 1); if (++zop == 0x8000) zflush(); continue; }
    if (s == 256) return;
    s -= 257; if (s > 28) { zerr |= 1; return; }
    zlen = (u8)(lb[s] & 255) + bits((u8)(lb[s] >> 8));
    s = zsym(1); if (s > 29) { zerr |= 1; return; }
    zdist = db_[s] + bits(s < 4 ? 0 : (u8)(s >> 1) - 1); zcopy();
  }
}
#else
static u8 zsv, ztr;                     /* the page 1 of the shell; the tree for zlong */
static void zc_long(void) { zdist = zlong(ztr); }
/* the codes of a block. DE: the next bits (E is always full), B: the valid bits of D, IXL: the input; the window is in page 1 */
static void zcodes(void) __naked {
  __asm
	push	ix
	in	a, (0xB1)
	ld	(_zsv), a
	ld	a, (_ztp)
	ld	(zp1+1), a
	add	a, #2
	ld	(zp2+1), a
	call	zload
zloop:
zp1:	ld	h, #0
	ld	l, e
	ld	a, (hl)
	or	a
	jp	z, zl1
	ld	c, a
	inc	h
	ld	h, (hl)
	and	#15
1$:	srl	d
	rr	e
	djnz	2$
	ld	b, #8
	ld	d, 0 (ix)
	.db	0xDD, 0x2C		; inc ixl
	call	z, zinp
2$:	dec	a
	jr	nz, 1$
	bit	7, c
	jr	nz, zmatch
zlit:	ld	a, h
zout1:	ld	(0), a
	ld	hl, #zout1+1
	inc	(hl)
	jr	nz, zloop
	inc	hl
	inc	(hl)
	bit	7, (hl)
	jr	z, zloop
	call	zsave
	call	_zflush
	call	zload
	jr	zloop
zl1:	xor	a			; a long literal code
	ld	(_ztr), a
	call	zsave
	call	_zc_long
	call	zload
	ld	hl, (_zdist)
	ld	a, h
	ld	h, l
	or	a
	jr	z, zlit
zmatch:	ld	a, h
	or	a
	jp	z, zend
	cp	#30
	jp	nc, zbad
	dec	a
	add	a, a
	ld	hl, #_lb
	add	a, l
	ld	l, a
	jr	nc, 3$
	inc	h
3$:	ld	c, (hl)
	inc	hl
	ld	a, (hl)
	or	a
	jr	z, 4$
	call	zgb
	add	a, c
	ld	c, a
4$:	ld	a, c
	ld	(_zlen), a
zp2:	ld	h, #0
	ld	l, e
	ld	a, (hl)
	or	a
	jp	z, zd1
	inc	h
	ld	c, (hl)
	call	zdrop
zd2:	ld	a, c
	cp	#30
	jp	nc, zbad
	add	a, a
	ld	hl, #_db_
	add	a, l
	ld	l, a
	jr	nc, 5$
	inc	h
5$:	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	ld	(_zdist), hl
	ld	a, c
	sub	#4
	jr	c, 7$
	srl	a
	inc	a			; the number of the extra bits
	cp	#9
	jr	c, 6$
	sub	#8
	ld	c, a
	ld	l, e
	ld	a, #8
	push	hl
	call	zdrop
	pop	hl
	ld	a, c
	ld	c, l
	call	zgb
	ld	h, a
	ld	l, c
	jr	8$
6$:	call	zgb
	ld	l, a
	ld	h, #0
8$:	push	de
	ld	de, (_zdist)
	add	hl, de
	ld	(_zdist), hl
	pop	de
7$:	push	de			; ---- the copy
	push	bc
	ld	de, (_zdist)
	ld	hl, (zout1+1)
	push	hl
	or	a
	sbc	hl, de
	pop	de			; DE = to, HL = from
	jr	c, zslow
	ld	a, h
	cp	#0x40
	jr	c, zslow
	push	hl
	ld	a, (_zlen)
	ld	c, a
	ld	b, #0
	inc	bc
	inc	bc
	inc	bc
	ld	l, c
	ld	h, b
	add	hl, de
	bit	7, h
	pop	hl
	jr	nz, zslow
	ldir
	ld	(zout1+1), de
	pop	bc
	pop	de
	jp	zloop
zslow:	pop	bc
	pop	de
	call	zsave
	call	_zcopy
	ld	a, (_zerr)
	rra
	jr	c, zend1
	call	zload
	jp	zloop
zd1:	ld	a, #1			; a long distance code
	ld	(_ztr), a
	call	zsave
	call	_zc_long
	call	zload
	ld	hl, (_zdist)
	ld	c, l
	ld	a, h
	or	a
	jp	z, zd2
zbad:	ld	hl, #_zerr
	set	0, (hl)
zend:	call	zsave
zend1:	pop	ix
	ret
zdrop:	srl	d			; A bits are done
	rr	e
	djnz	1$
	ld	b, #8
	ld	d, 0 (ix)
	.db	0xDD, 0x2C
	call	z, zinp
1$:	dec	a
	jr	nz, zdrop
	ret
zgb:	push	bc			; A = the value of the next A (1-8) bits
	ld	c, a
	ld	hl, #zmask-1
	add	a, l
	ld	l, a
	jr	nc, 1$
	inc	h
1$:	ld	a, (hl)
	and	e
	ld	l, a
	ld	a, c
	pop	bc
	push	hl
	call	zdrop
	pop	hl
	ld	a, l
	ret
zmask:	.db	1, 3, 7, 15, 31, 63, 127, 255
zinp:	push	af			; the input page is empty; an endless input ends here too
	push	hl
	push	de
	push	bc
	ld	a, (_zsv)
	out	(0xB1), a
	call	_zfill
	ld	a, (_zws)
	out	(0xB1), a
	pop	bc
	pop	de
	pop	hl
	ld	a, (_zerr)
	rra
	jr	c, 1$
	pop	af
	ret
1$:	pop	af
	ld	sp, (zspv)		; damaged: straight to the end
	jr	zend
zspv:	.dw	0
zsave:	ld	(_zbits), de
	ld	a, b
	ld	(_zcnt), a
	.db	0xDD, 0x7D		; ld a, ixl
	ld	(_zip_), a
	ld	hl, (zout1+1)
	ld	(_zop), hl
	ld	a, (_zsv)
	out	(0xB1), a
	ret
zload:	ld	(zspv), sp
	ld	hl, (zspv)
	inc	hl
	inc	hl
	ld	(zspv), hl
	ld	de, (_zbits)
	ld	a, (_zcnt)
	ld	b, a
	ld	a, (_ztp)
	add	a, #4
	.db	0xDD, 0x67		; ld ixh, a
	ld	a, (_zip_)
	.db	0xDD, 0x6F		; ld ixl, a
	ld	hl, (_zop)
	ld	(zout1+1), hl
	ld	a, (_zws)
	out	(0xB1), a
	ret
  __endasm;
}
#endif
static u8 tree(u8 t, u8 *len, u16 n) {  /* the canonical code and the table for the next 8 bits */
  Tree *q = zt + t; u16 off[16], i, s, c; u8 l, r, k, st; u8 *pl = pg(t * 2), *ps = pg(t * 2 + 1); i16 left = 1; u16 nc[9];
  memset(q->cnt, 0, 32); memset(pl, 0, 256);
  for (i = 0; i < n; i++) q->cnt[len[i]]++;
  q->cnt[0] = 0;
  for (l = 1; l < 16; l++) { left = (left << 1) - (i16)q->cnt[l]; if (left < 0) return 1; }
  off[1] = 0; for (l = 1; l < 15; l++) off[l + 1] = off[l] + q->cnt[l];
  for (c = 0, l = 1; l < 9; l++) { nc[l] = c; c = (c + q->cnt[l]) << 1; }
  q->f9 = c; q->i9 = off[9];
  for (i = 0; i < n; i++) if (len[i]) q->sym[off[len[i]]++] = i;
  for (i = 0; i < n; i++) if ((l = len[i]) != 0 && l < 9) {
    c = nc[l]++; r = 0; for (k = l; k; k--) { r = r << 1 | (u8)c & 1; c >>= 1; }
    st = 1 << l; s = r;
    do { pl[s] = i > 255 ? l | 128 : l; ps[s] = (u8)i; s += l == 8 ? 256 : st; } while (s < 256);
  }
  return 0;
}
static u8 dyn(void) {                   /* the code tables of a block */
  static const u8 ord[] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
  u16 nl = bits(5) + 257, i, s, m; u8 nd = (u8)bits(5) + 1, nc = (u8)bits(4) + 4, c, k;
  if (nl > 286) return 1;
  memset(zl, 0, 320);
  for (i = 0; i < nc; i++) zl[ord[i]] = (u8)bits(3);
  if (tree(0, zl, 19)) return 1;
  m = nl + nd;
  for (i = 0; i < m; ) {
    s = pg(0)[(u8)zbits]; if (!s) return 1;
    c = pg(1)[(u8)zbits]; bits((u8)s & 15);
    if (c < 16) { zl[i++] = c; continue; }
    if (c == 16) { if (!i) return 1; c = zl[i - 1]; k = (u8)bits(2) + 3; }
    else if (c == 17) { c = 0; k = (u8)bits(3) + 3; }
    else { c = 0; k = (u8)bits(7) + 11; }
    if (i + k > m || zerr & 1) return 1;
    while (k--) zl[i++] = c;
  }
  return tree(1, zl + nl, nd) || tree(0, zl, nl);
}
static void zinit(void) {               /* the memory; the segments stay until zdone */
  u16 g;
#ifdef HOST
  hpg = zmem = xm(2304 + 1024);
#else
  zmem = xm(2304 + 255); ztp = (u8)(((u16)zmem + 255) >> 8);
#endif
  zt = xm(2 * sizeof(Tree)); zl = xm(320 + 2 * (288 + 32) + 2); ztmp = xm(258);
  zt[0].sym = (u16 *)(zl + 320); zt[1].sym = zt[0].sym + 288;
  crctab(); zcs = 0x40;
  while (zn < 2 && (g = seg_get()) != 0) zw[zn++] = (u8)g;
#ifndef HOST
  if (!zn) { zw[0] = seg_force(); zn = 1; if (!zw[0]) { zn = 0; errs("unzip", 0, "out of memory"); sh_abort(1); } }
#endif
}
static void zdone(void) { while (zn) seg_put(zw[--zn]); xf(zmem); xf(zt); xf(zl); xf(ztmp); }
/* the data of zin go to the file h (>= 0) or the stream s; 1: error. method 0 stored, 8 deflated */
static u8 zdata(u8 method, u32 csize, i16 h, Str *s) {
  u8 last, t; u16 n;
  zh = h; zs = s; zb = -1; zleft = csize; zpos = 0; zop = 0x4000; zi = 0; zws = zw[0]; zcrc = 0xFFFFFFFFul; zerr = 0;
#ifndef HOST
  if (zn < 2 && h < 0 && method) { char *f = sdup("bash1.tmp"); do zb = fs_open(f, 3); while (zb < 0 && f[4]++ < '7'); xf(f); }  /* the old part of the window */
#endif
  if (!method) {
    while (zleft && (n = sfill(zin)) != 0) { if (n > zleft) n = (u16)zleft; zput(zin->buf + zin->pos, n); zin->pos += n; zleft -= n; }
    if (zleft) zerr = 1;
  } else {
    zstart();
    do {
      last = bit(); t = (u8)bits(2);
      if (t == 3) zerr = 1;
      else if (!t) {
        while (zcnt != 8) bit();
        n = zbits; zbits = zbyte(); zbits |= (u16)zbyte() << 8;
        if ((n ^ zbits) != 0xFFFF) { zerr = 1; break; }
        while (n && !(zerr & 1)) {      /* (what is not in the input page yet comes in pages) */
          u16 k = 256 - zip_; if (k > n) k = n;
          zput((char *)pg(4) + zip_, k); n -= k; zip_ += (u8)k; if (!zip_) zfill();
        }
        zbits = zbyte(); zbits |= (u16)zbyte() << 8;
      } else {
        if (t == 1) {
          memset(zl, 8, 144); memset(zl + 144, 9, 112); memset(zl + 256, 7, 24); memset(zl + 280, 8, 8);
          tree(0, zl, 288); memset(zl, 5, 30); tree(1, zl, 30);
        } else if (dyn()) { zerr = 1; break; }
        zcodes();
      }
    } while (!last && !(zerr & 1));
  }
  zout(zop - 0x4000); zpos += zop - 0x4000; zcrc = ~zcrc;
  if (zb >= 0) fs_close((u8)zb);
  return zerr & 1;
}

/* ---- the directory of a ZIP --------------------------------------- */
typedef struct { u8 dk; Str *s, *d; u16 left; u16 flags, method, time, date; u32 crc, csize, usize, off, base; char ln[130]; char sn[SN + 16]; } Zip;
static u16 g2(Str *s) { u16 a = (u8)sgetc(s); return a | (u16)(u8)sgetc(s) << 8; }
static u32 g4(Str *s) { u16 a = g2(s); return a | (u32)g2(s) << 16; }
static void skip(Str *s, u16 n) { while (n) { u16 k = sfill(s); if (!k) return; if (k > n) k = n; s->pos += k; n -= k; } }
static void sseek(Str *s, u32 o) { fs_seek(s->h, o); s->pos = s->len = 0; s->eof = 0; }
static Zip *zopen(cc *f) {              /* 0: no such file or no ZIP (fs_err = 0) */
  Ent *e = xm(sizeof(Ent)); Zip *z; Str *s; u32 sz, o, b; u16 n, i; char *t;
  if (!dk_open(f)) { xf(e); z = xm(sizeof(Zip)); memset(z, 0, sizeof(Zip)); z->dk = 1; return z; }      /* a disk image */
  i = fs_stat(f, e); sz = e->size; xf(e);
  if (i || !(s = str_open(f, 0))) return 0;
  z = xm(sizeof(Zip)); memset(z, 0, sizeof(Zip)); z->s = s; uniq0();
  t = xm(512 + 22);
  for (o = sz > 512 ? sz - 512 : 0; ; o = o > 490 ? o - 490 : 0) {      /* the end record, from behind */
    fs_seek(s->h, o); n = (u16)fs_read(s->h, t, 512);
    for (i = n < 22 ? 0 : n - 21; i; i--) if (t[i - 1] == 'P' && t[i] == 'K' && t[i + 1] == 5 && t[i + 2] == 6) break;
    if (i) break;
    if (!o || sz - o > 66000) { str_close(s); xf(t); xf(z); fs_err = 0; return 0; }
  }
  o += i - 1; xf(t);
  sseek(s, o + 10); z->left = g2(s); b = g4(s); z->off = g4(s);
  z->base = o - b - z->off;             /* (something may stand before the ZIP) */
  sseek(s, z->off + z->base);
  return z;
}
static void zclose(Zip *z) { if (z->dk) { dk_close(); xf(z); return; } str_close(z->s); if (z->d) str_close(z->d); uniq1(); xf(z); }
static u8 znext(Zip *z) {               /* the next entry */
  Str *s = z->s; u16 nl, xl, cl; u8 i; static Ent de;
  if (z->dk) { if (!dk_next(&de, z->sn)) return 0; z->time = de.time; z->date = de.date; z->usize = de.size; strcpy(z->ln, z->sn); return 1; }
again:
  if (!z->left--) { z->left = 0; return 0; }
  if (g4(s) != 0x02014B50ul) { z->left = 0; errs("unzip", 0, "damaged directory"); return 0; }
  skip(s, 4); z->flags = g2(s); z->method = g2(s); z->time = g2(s); z->date = g2(s); z->crc = g4(s); z->csize = g4(s); z->usize = g4(s);
  nl = g2(s); xl = g2(s); cl = g2(s); skip(s, 8); z->off = g4(s) + z->base;
  for (i = 0; nl; nl--) { char c = (char)sgetc(s); if (i < 129) z->ln[i++] = c; }
  z->ln[i] = 0; skip(s, xl); skip(s, cl);
  short_(z->ln, z->sn);
  if (!z->sn[0]) goto again;
  if (z->sn[strlen(z->sn) - 1] != '/') uniq_(z->sn);
  return 1;
}
static u8 zdir(Zip *z) { return z->sn[strlen(z->sn) - 1] == '/'; }
static cc *zbegin(Zip *z, cc *f) {      /* to the data of the entry; an error text or 0 */
  if (z->flags & 1) return "the file is encrypted";
  if (z->method != 0 && z->method != 8) return "unknown compression";
  if (!z->d && !(z->d = str_open(f, 0))) return "cannot open";
  zin = z->d; sseek(zin, z->off);
  if (g4(zin) != 0x04034B50ul) return "damaged file";
  skip(zin, 22); { u16 a = g2(zin); skip(zin, g2(zin)); skip(zin, a); }
  return 0;
}
static cc *zone(Zip *z, cc *f, Str *s) {        /* the entry to the stream s, or only read (0) */
  cc *m = 0;
  if (z->dk) return dk_data(-1, s) ? "damaged file" : 0;
  m = zbegin(z, f);
  if (!m && (zdata((u8)z->method, z->csize, -1, s) || zcrc != z->crc)) m = "bad CRC";
  return m;
}
u8 BANKED(mkdirs)(char *p, u8 self) {    /* the directories of a path */
  char *q; Ent *e = xm(sizeof(Ent)); u8 r = 0;
  for (q = p; *q; q++) if (*q == '/' && q > p && q[-1] != ':') { *q = 0; if (fs_stat(p, e)) r = fs_mkdir(p); *q = '/'; }
  if (self && fs_stat(p, e)) r = fs_mkdir(p);
  xf(e); return r;
}
/* writes the entry of z to the file t (the name is in RAM); quiet: no message about the damage */
static u8 zsave_(Zip *z, cc *zf, char *t) {
  cc *m = z->dk ? 0 : zbegin(z, zf); i16 h; u8 r = 0;
  if (m) { errs("unzip", z->sn, m); return 1; }
  h = b_zcreate(t);
  if (h < 0) { errfs("unzip", t); return 1; }
  if (z->dk) r = dk_data(h, 0); else zdata((u8)z->method, z->csize, h, 0);
  fs_close((u8)h);
  fs_setattr(t, A_ARC, z->time, z->date);
  if (z->dk) { if (r) errs("unzip", t, r == 1 ? "damaged file" : "cannot write"); return r != 0; }
  if (zerr & 1 || zcrc != z->crc) { errs("unzip", t, "bad CRC, the file is damaged"); return 1; }
  return 0;
}
static i16 yes(cc *t) {                 /* the file is there: y n A N */
  i16 c;
  con_flush(); outs("replace "); outs(t); outs("? [y]es, [n]o, [A]ll, [N]one: "); con_flush();
  for (;;) { c = con_key(); if (c == 'y' || c == 'n' || c == 'A' || c == 'N' || c == 27 || c == 3) break; }
  if (c == 27 || c == 3) c = 'N';
  outc((char)c); nl();
  return c;
}
static void two(u8 v) { outc('0' + v / 10 % 10); outc('0' + v % 10); }
void BANKED(stamp)(u16 d, u16 t) { outn((d >> 9) + 1980); outc('-'); two((u8)(d >> 5) & 15); outc('-'); two(d & 31); outc(' '); two(t >> 11); outc(':'); two((u8)(t >> 5) & 63); }
u8 BANKED(want)(char **v, i16 i, i16 n, cc *s, cc *l) {
  u8 r;
  if (i >= n) return 1;
  for (; i < n; i++) { nocase = 1; r = match(v[i], s) || match(v[i], l) || match(v[i], basen(s)); nocase = 0; if (r) return 1; }
  return 0;
}
B(c_unzip) {
  char *f = 0, *dir = 0, *p, *t, *tz = 0; i16 i, st = 0, r; u8 o = 0, q = 0; Zip *z; u32 tot = 0; u16 cnt = 0; char b[12]; Ent *e; cc *m;
  for (i = 1; i < n; i++) {
    if (v[i][0] == '-' && v[i][1] && !f) {
      for (p = v[i] + 1; *p; p++) {
        if (*p == 'd') goto dopt;
        if (*p == 'q') q = 1; else if (*p == 'l' || *p == 'v') o |= 1; else if (*p == 't') o |= 2; else if (*p == 'p') o |= 4;
        else if (*p == 'o') o |= 8; else if (*p == 'n') o |= 16; else if (*p == 'j') o |= 32; else { errs(v[0], v[i], "invalid option"); return 2; }
      }
      continue;
    dopt: if (p[1]) dir = p + 1; else if (++i < n) dir = v[i];
      continue;
    }
    if (!f) { f = v[i]; continue; }
    break;
  }
  if (!f) { outln("usage: unzip [-l list] [-t test] [-p to stdout] [-o overwrite] [-n never overwrite] [-j no directories] [-q quiet] file.zip [name ...] [-d directory]"); return 2; }
  for (r = i; r < n; r++) if (eq(v[r], "-d")) { if (r + 1 < n) dir = v[r + 1]; n = r; break; }
  z = zopen(f);
  if (!z && fs_err && !extis(f, ".zip")) { tz = xm(strlen(f) + 5); strcpy(tz, f); strcat(tz, ".zip"); f = tz; z = zopen(f); }
  if (!z) { if (fs_err) errfs(v[0], f); else errs(v[0], f, "not a ZIP file or a disk image"); xf(tz); return 9; }
  if (!q && !(o & 4)) { outs("Archive:  "); outln(f); }
  if (o & 1) { outln("  Length      Date    Time    Name"); outln("---------  ---------- -----   ----"); }
  else zinit();
  e = xm(sizeof(Ent));
  while (znext(z)) {
    chkint();
    if (!b_want(v, i, n, z->sn, z->ln)) continue;
    cnt++;
    if (o & 1) {
      ltoa10(z->usize, b); outpad(b, -9); outs("  "); b_stamp(z->date, z->time); outs("   "); outs(z->sn);
      { char *a = xm(130); for (r = 0; z->ln[r]; r++) a[r] = lo((u8)z->ln[r]); a[r] = 0; if (!eq(a, z->sn)) { outs("  ("); outs(z->ln); outc(')'); } xf(a); }
      nl(); tot += z->usize; continue;
    }
    if (o & 6) {
      if (zdir(z)) continue;
      if (o & 2) { outs("    testing: "); outpad(z->sn, 22); con_flush(); }
      m = zone(z, f, o & 4 ? fd[1] : 0);
      if (o & 2) outln(m ? m : " OK"); else if (m) errs(v[0], z->sn, m);
      if (m) st = 2;
      continue;
    }
    p = o & 32 ? (char *)basen(z->sn) : z->sn;
    t = dir ? joinpath(dir, p) : sdup(p);
    if (zdir(z)) {
      if (!(o & 32)) { t[strlen(t) - 1] = 0; if (fs_stat(t, e)) { if (!q) { outs("   creating: "); outs(t); outln("/"); } if (mkdirs(t, 1)) { errfs(v[0], t); st = 2; } } }
      xf(t); continue;
    }
    if (!(o & 8) && !fs_stat(t, e)) {
      if (!(o & 16)) { r = tty(0) ? yes(t) : 'N'; if (r == 'A') o |= 8; if (r == 'N') o |= 16; } else r = 'n';
      if (r == 'n' || r == 'N') { xf(t); continue; }
    }
    if (!q) { outs(z->method ? "  inflating: " : " extracting: "); outln(t); con_flush(); }
    if (zsave_(z, f, t)) st = 2;
    xf(t);
  }
  if (o & 1) { outln("---------                     -------"); ltoa10(tot, b); outpad(b, -9); outs("                     "); outn(cnt); outln(cnt == 1 ? " file" : " files"); }
  else { zdone(); if (!cnt && i < n) { errs(v[0], v[i], "no such file in the ZIP"); st = 11; } }
  zclose(z); xf(e); xf(tz);
  return st;
}

/* ---- for mc: a ZIP is a directory --------------------------------- */
static Zip *lz; static Vec ld; static cc *lin;
cc *BANKED(under)(cc *s, cc *in) {       /* the rest of s below the directory in */
  u8 k = strlen(in);
  if (!k) return s;
  return memcmp(s, in, k) || s[k] != '/' ? 0 : s + k + 1;
}
u8 BANKED(zip_dir)(cc *f, cc *in, Ent *e) {     /* f: begins (0 = ok); f = 0: the next entry (1 = got one) */
  cc *p, *q; u16 i;
  if (f) { lin = in; vec_init(&ld); lz = zopen(f); return !lz; }
  while (znext(lz)) {
    p = b_under(lz->sn, lin); if (!p || !*p) continue;
    memset(e, 0, sizeof(Ent)); e->time = lz->time; e->date = lz->date;
    q = strchr(p, '/');
    if (!q) { strcpy(e->name, p); e->size = lz->usize; return 1; }
    memcpy(e->name, p, q - p); e->attr = A_DIR;
    for (i = 0; i < ld.n; i++) if (eq(ld.v[i], e->name)) break;
    if (i < ld.n) continue;
    vec_add(&ld, sdup(e->name));
    return 1;
  }
  zclose(lz); vec_free(&ld);
  return 0;
}
/* the files names (in the directory in) go to the directory to, or the first one to the stream s */
i16 BANKED(zip_get)(cc *f, cc *in, Vec *names, cc *to, Str *s) {
  Zip *z = zopen(f); cc *p; u16 i; i16 st = 0; char *t; u8 all = 0; Ent *e; cc *m;
  if (!z) return 1;
  zinit(); e = xm(sizeof(Ent));
  while (znext(z)) {
    p = b_under(z->sn, in); if (!p) continue;
    for (i = 0; i < names->n; i++) if (eq(p, names->v[i]) || b_under(p, names->v[i])) break;
    if (i == names->n) continue;
    if (s) { m = zone(z, f, s); if (m) { errs("unzip", z->sn, m); st = 1; } break; }
    t = joinpath(to, p);
    if (zdir(z)) { t[strlen(t) - 1] = 0; b_mkdirs(t, 1); }
    else {
      if (!all && !fs_stat(t, e)) { i = yes(t); if (i == 'N') { xf(t); break; } if (i == 'A') all = 1; if (i == 'n') { xf(t); continue; } }
      outs("  "); outln(t); con_flush();
      if (zsave_(z, f, t)) st = 1;
    }
    xf(t);
  }
  zdone(); zclose(z); xf(e);
  return st;
}

/* ---- gzip (for tar.c) ---------------------------------------------- */
/* s is a .gz: it is unpacked to the stream d or the file h; 1 damaged, 2 bad CRC */
u8 BANKED(gz)(Str *s, Str *d, i16 h) {
  u8 fl, r; u32 a; i16 c;
  zinit(); zin = s; s->pos += 3;
  fl = (u8)sgetc(zin); skip(zin, 6);
  if (fl & 4) skip(zin, g2(zin));
  if (fl & 8) while ((c = sgetc(zin)) > 0) ;
  if (fl & 16) while ((c = sgetc(zin)) > 0) ;
  if (fl & 2) skip(zin, 2);
  if (zdata(8, 0xFFFFFFFFul, h, d)) r = 1;
  else {                                /* the CRC: 16 bits are read already */
    while (zcnt != 8) bit();
    a = zbits; zbits = zbyte(); zbits |= (u16)zbyte() << 8; a |= (u32)zbits << 16;
    r = a == zcrc ? 0 : 2;
  }
  zdone();
  return r;
}
/* a new file for zdata: with a small window its old part is read back from the file */
i16 BANKED(zcreate)(char *t) {
  i16 h;
  b_mkdirs(t, 0);
  h = fs_open(t, 3);
  if (h >= 0) fs_keep((u8)h);
  return h;
}
/* ---- an old ZIP goes into a new one (zip): the entries which stay are copied as they are, bit by bit. Only one at a time */
static Zip *oz; static char *ob;        /* ob: a record of the central directory */
static u8 same(cc *a, cc *b, u16 n) { for (; n; n--) if (lo(*a++) != lo(*b++)) return 0; return 1; }
static u8 named(cc *w, cc *n) {         /* the pattern w, or the directory w with everything in it */
  u8 r; u16 k = strlen(w);
  nocase = 1; r = match(w, n); nocase = 0;
  return r || (k && k < strlen(n) && (n[k] == '/' || w[k - 1] == '/') && same(w, n, k));
}
static u32 u4(char *p) { u32 v; memcpy(&v, p, 4); return v; }
u8 BANKED(zo_open)(cc *f) {              /* 0 or 1 = it cannot be used (said) */
  cc *m = 0;
  oz = zopen(f);
  if (!oz) { if (fs_err) { errfs("zip", f); return 1; } m = "not a ZIP file (-f makes a new one)"; }
  else if (oz->dk) m = "this is a disk image"; else if (oz->base) m = "there is something before the ZIP in it"; else if (oz->left == 0xFFFF || oz->off == 0xFFFFFFFFul) m = "ZIP64";
  if (m) { errs("zip", f, m); if (oz) zclose(oz); oz = 0; return 1; }
  if (!(oz->d = str_open(f, 0))) { errfs("zip", f); zclose(oz); oz = 0; return 1; }
  ob = xm(46); oz->time = 0; return 0;
}
void BANKED(zo_close)(void) { if (oz) zclose(oz); oz = 0; xf(ob); ob = 0; }
/* the next entry which stays: its place and length in the old file. nm: the names which go away (del: patterns or directories; 1 = says it), at: its place in the new file, cd: gets its record. 0 = the end, 3 = the end and something went away, 2 = the ZIP is damaged */
u8 BANKED(zo_next)(Str *cd, Vec *nm, u8 del, u32 at, u32 *off, u32 *len) {
  Str *s = oz->s, *d = oz->d; u16 nl, i, k; u32 cs, o; char *n; u8 hit;
  for (;;) {
    if (!oz->left) return oz->time ? 3 : 0;
    oz->left--;
    for (i = 0; i < 46; i++) { i16 c = sgetc(s); if (c < 0) return 2; ob[i] = (char)c; }
    if (u4(ob) != 0x02014B50ul) return 2;
    nl = *(u16 *)(ob + 28); cs = u4(ob + 20); o = u4(ob + 42); if (cs == 0xFFFFFFFFul || o == 0xFFFFFFFFul || nl > 1000) return 2;
    n = xm(nl + 1); for (i = 0; i < nl; i++) n[i] = (char)sgetc(s); n[nl] = 0;
    if (del) { short_(n, oz->sn); if (oz->sn[0] && oz->sn[strlen(oz->sn) - 1] != '/') uniq_(oz->sn); }        /* (the names as mc and unzip show them) */
    for (i = 0, hit = 0; i < nm->n && !hit; i++) {
      cc *w = nm->v[i];
      hit = del ? named(w, n) || named(w, oz->sn) : strlen(w) == nl && same(w, n, nl);
    }
    if (hit) oz->time = 1;
    if (hit && del == 1) { outs("deleting: "); outln(n); }
    k = *(u16 *)(ob + 30); k += *(u16 *)(ob + 32);
    if (hit) { skip(s, k); xf(n); continue; }
    memcpy(ob + 42, &at, 4); sputn(cd, ob, 46); sputn(cd, n, nl); xf(n); for (; k; k--) sputc(cd, (char)sgetc(s));
    sseek(d, o); if (g4(d) != 0x04034B50ul) return 2;
    skip(d, 22); k = g2(d); k += g2(d);
    *off = o; *len = 30 + cs + k;
    if (ob[8] & 8) { sseek(d, o + *len); *len += g4(d) == 0x08074B50ul ? 16 : 12; }     /* the sizes are behind the data */
    return 1;
  }
}
u8 BANKED(zo_copy)(u8 sg, u8 h, u32 off, u32 len) {    /* 1 = write error or damaged */
  u16 n; u8 g = oz->d->h;
  while (len) {
    n = len > 16384 ? 16384 : (u16)len; fs_seek(g, off);
#ifdef HOST
    if ((u16)fs_read(g, host_seg(sg), n) != n || (u16)fs_write(h, host_seg(sg), n) != n) return 1;
#else
    fs_seg = sg; if ((u16)fs_read(g, (void *)0x4000, n) != n || (u16)fs_write(h, (void *)0x4000, n) != n) { fs_seg = 0; return 1; } fs_seg = 0;
#endif
    off += n; len -= n; con_brk(); if (intr) return 1;
  }
  return 0;
}
