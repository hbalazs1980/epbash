/* the other musics of play. All of them give the 14 registers of the AY for every 50th of a second:
   .ym (YM2, 3, 5, 6: also packed with LHA) and .vtx are records of the registers, .stc is a tune of the Sound Tracker,
   .ay has a program of its own for the Z80, which runs here in a memory of 64 KB that is like the one of a Spectrum (ayz.c) */
#include "sh.h"
#include "mus.h"
#ifndef HOST
#include "hal.h"
extern u8 fs_seg;
#else
#define seg_force() 0
#endif
static const u16 nt1[96] = {            /* the periods of the notes (nt[1] of play.c) */
   3832, 3600, 3424, 3200, 3032, 2856, 2696, 2544, 2400, 2272, 2136, 2016, 1916, 1800, 1712, 1600, 1516, 1428, 1348, 1272, 1200, 1136, 1068, 1021,
   958, 900, 856, 800, 758, 714, 674, 636, 600, 568, 534, 504, 479, 450, 428, 400, 379, 357, 337, 318, 300, 284, 266, 252,
   239, 225, 214, 200, 189, 178, 168, 159, 150, 142, 133, 126, 119, 112, 107, 100, 94, 89, 84, 79, 75, 71, 66, 63,
   59, 56, 53, 50, 47, 44, 42, 39, 37, 35, 33, 31, 29, 28, 26, 25, 23, 22, 21, 19, 18, 17, 16, 15};
typedef struct {
  u8 at_[3], x; u16 at; u8 note, on, env, orn, smp, pos, cnt, skip, nskip, rp, rl;
} Sc;                                   /* a channel of the Sound Tracker */
typedef struct {
  u8 lsg;                               /* (the first: lcopy uses it) */
  struct { u8 sg; u16 a; } p[14];       /* (the second: get14) where the next bytes of the registers are, in the page 1 */
  u8 turn;                              /* one of them came to the end of its segment */
  u8 type, nseg, seg[NSEG];             /* type: 1 records, 2 stc, 3 ay */
  u32 size, base, frames, pos, loop, clock;   /* size: of the data in the segments */
  u8 inter, regs, rate, acc, form, nx; u16 k, kv[4], kr[4];     /* inter: all the bytes of a register stand together; k: the periods * k / 256 (kv, kr: the last ones) */
  Sc c[3]; u8 delay, dcnt, ppos, npos, tr, envp; u16 pats, poss, ca, sa[16], oa[16]; u8 *cb;    /* cb: 32 bytes of the tune, in the heap: far_rd uses the page of this bank */
} Mx;
#ifdef HOST
static Mx mx;
#else
static __at (0xBC00) Mx mx;             /* behind the code (link.py knows it). The bank stays in the memory while it plays */
#endif
static u8 more(void) {                  /* a segment behind the data; 0 = none */
  u8 s;
  if (mx.nseg == NSEG) return 0;
  s = (u8)seg_get(); if (!s) s = seg_force();
  if (s) mx.seg[mx.nseg++] = s;
  return s;
}
u8 BANKED(mx_seg)(u8 i) { while (mx.nseg <= i) if (!more()) return 0; return mx.seg[i]; }
void BANKED(mx_close)(void) { while (mx.nseg) seg_put(mx.seg[--mx.nseg]); mx.type = 0; if (mx.cb) xf(mx.cb); mx.cb = 0; }
static void rd(u32 a, void *b, u16 n) { /* from the data */
  u16 k; char *p = b;
  while (n) {
    if (a >= mx.size) { memset(p, 0, n); return; }
    k = 16384 - ((u16)a & 0x3FFF); if (k > n) k = n;
    far_rd(mx.seg[(u8)(a >> 14)], (u16)a & 0x3FFF, p, k); a += k; p += k; n -= k;
  }
}
static u8 r1(u32 a) { u8 b; rd(a, &b, 1); return b; }
static u32 be4(u32 a) { u8 b[4]; rd(a, b, 4); return (u32)((u16)b[0] << 8 | b[1]) << 16 | ((u16)b[2] << 8 | b[3]); }

/* ---- the file, and LHA (-lh5-) -------------------------------------- */
typedef struct {
  i16 h; u16 p, n; u8 err;              /* the buffer of the file */
  u16 bits; u8 sub, nb;                 /* the next 16 bits; what comes after them */
  u16 left; u16 dst; u8 ds;             /* the codes left in the block; where the next byte goes */
  u16 fc[256], cn[17], cs[510];         /* the characters: a table for 8 bits (symbol | length << 9), then by length */
  u16 fp[256], pn[17], ps[20];          /* the distances */
  u8 cl[510], pl[20], buf[512];
} Lz;
static Lz *z;
static u8 gc(void) {
  if (z->p >= z->n) {
    i16 k = z->err ? 0 : fs_read((u8)z->h, z->buf, 512);
    if (k <= 0) { if (z->err < 200) z->err++; return 0; }         /* (the last bits need some bytes behind the end) */
    z->n = k; z->p = 0;
  }
  return z->buf[z->p++];
}
static u16 gn(u8 n) { u16 r = gc(); if (n > 1) r |= (u16)gc() << 8; return r; }
static u32 g4_(void) { u16 a = gn(2); return (u32)gn(2) << 16 | a; }
static void drop(u8 n) {                /* n bits are used */
  while (n > z->nb) {
    n -= z->nb; z->bits = z->bits << z->nb | z->sub >> (8 - z->nb);
    z->sub = gc(); z->nb = 8;
  }
  z->bits = z->bits << n | z->sub >> (8 - n); z->sub <<= n; z->nb -= n;
}
static u16 bitsn(u8 n) { u16 r; if (!n) return 0; r = z->bits >> (16 - n); drop(n); return r; }
static void table(u8 *l, u16 n, u16 *fast, u16 *cnt, u16 *sy) {   /* the codes from their lengths */
  u16 i, k = 0, c = 0, s, m; u8 b;
  memset(cnt, 0, 34); memset(fast, 0, 512);
  for (i = 0; i < n; i++) if (l[i] <= 16) cnt[l[i]]++;
  cnt[0] = 0;
  for (b = 1; b < 17; b++) {
    if (!cnt[b]) { c <<= 1; continue; }
    for (i = 0; i < n; i++) if (l[i] == b) {
      sy[k++] = i;
      if (b <= 8) { s = c << (8 - b); m = 1 << (8 - b); while (m-- && s < 256) fast[s++] = i | (u16)b << 9; }
      c++;
    }
    c <<= 1;
  }
}
static u16 sym(u16 *fast, u16 *cnt, u16 *sy) {
  u16 c = fast[z->bits >> 8], v, f, i; u8 b;
  if (c) { drop(c >> 9); return c & 511; }
  v = f = i = 0;
  for (b = 1; b < 17; b++) {
    v = v << 1 | (z->bits >> (16 - b) & 1);
    if ((u16)(v - f) < cnt[b]) { drop(b); return sy[i + (v - f)]; }
    i += cnt[b]; f = (f + cnt[b]) << 1;
  }
  z->err = 255; return 0;
}
static void one(u8 *l, u16 n, u16 *fast, u16 *cnt, u16 v) {   /* a single code: it has no bits */
  (void)l; (void)n; memset(cnt, 0, 34); { u16 i; for (i = 0; i < 256; i++) fast[i] = v | 0x8000; }
}
static void plens(u8 nn, u8 nbit, u8 sp) {
  u8 n = (u8)bitsn(nbit), i = 0, c; u16 m;
  if (!n) { one(z->pl, nn, z->fp, z->pn, bitsn(nbit)); return; }
  if (n > nn) { z->err = 255; return; }
  memset(z->pl, 0, 20);
  while (i < n) {
    c = z->bits >> 13;
    if (c == 7) for (m = 0x1000; m & z->bits && c < 17; m >>= 1) c++;
    drop(c < 7 ? 3 : c - 3); z->pl[i++] = c;
    if (i == sp) i += (u8)bitsn(2);
  }
  table(z->pl, nn, z->fp, z->pn, z->ps);
}
static u16 psym(void) { u16 c = z->fp[0]; if (c & 0x8000) return c & 0x1FF; return sym(z->fp, z->pn, z->ps); }
static void block(void) {
  u16 n, i = 0, c;
  z->left = bitsn(16);
  plens(19, 5, 3);
  n = bitsn(9);
  if (!n) one(z->cl, 510, z->fc, z->cn, bitsn(9));
  else {
    memset(z->cl, 0, 510); if (n > 510) { z->err = 255; return; }
    while (i < n && z->err < 9) {
      c = psym();
      if (c > 2) z->cl[i++] = c - 2;
      else i += c == 0 ? 1 : c == 1 ? bitsn(4) + 3 : bitsn(9) + 20;
    }
    table(z->cl, 510, z->fc, z->cn, z->cs);
  }
  plens(14, 4, 255);
}
#ifndef HOST
static void lcopy(u16 d, u16 s, u16 n) __naked {      /* inside of the segment mx.lsg (page 1: no interrupts, the core is there) */
  (void)d; (void)s; (void)n;
  __asm
	ex	de, hl
	pop	iy
	pop	bc
	di
	in	a, (0xB1)
	push	af
	ld	a, (_mx)
	out	(0xB1), a
	ldir
	pop	af
	out	(0xB1), a
	ei
	jp	(iy)
  __endasm;
}
#endif
static u8 unlz(u32 out) {               /* the packed data go to the segments */
  u16 c, d, n, k, f; u8 s, sg; u8 *b;
  z->nb = 0; z->sub = 0; z->left = 0; z->dst = 0; z->ds = 0; mx.size = out;
  z->bits = (u16)gc() << 8; z->bits |= gc(); z->sub = gc(); z->nb = 8;
  mx.lsg = sg = mx_seg(0); if (!sg) return 2;
  b = xm(256);
  while (out) {
    if (!z->left) {
      block(); con_brk();
      if (intr) z->err = 255;
    }
    if (z->err > 9) break;
    z->left--;
    c = z->fc[z->bits >> 8];
    if (c & 0x8000) c &= 511; else if (c) { drop(c >> 9); c &= 511; } else c = sym(z->fc, z->cn, z->cs);
    if (c < 256) {
      f = c; far_wr(sg, z->dst, &f, 1); z->dst++; out--;
    } else {
      n = c - 253; if (n > out) n = (u16)out;
      d = psym(); if (d > 1) d = (1 << (d - 1)) + bitsn((u8)d - 1);
      d++; out -= n;
      while (n) {
        k = 16384 - z->dst; if (k > n) k = n;
#ifndef HOST
        if (d <= z->dst) lcopy(0x4000 + z->dst, 0x4000 + z->dst - d, k);
        else
#endif
        {
          f = z->dst - d; s = sg;
          if (f & 0x8000) { f &= 0x3FFF; if (!z->ds) { z->err = 255; break; } s = mx.seg[z->ds - 1]; if (k > 16384 - f) k = 16384 - f; }
          if (k > d) k = d;
          far_rd(s, f, b, k); far_wr(sg, z->dst, b, k);
        }
        z->dst += k; n -= k;
        if (n && z->dst == 16384) { z->dst = 0; mx.lsg = sg = mx_seg(++z->ds); if (!sg) break; }
      }
    }
    if (sg && z->dst == 16384 && out) {
      z->dst = 0; mx.lsg = sg = mx_seg(++z->ds);
    }
    if (!sg) break;
  }
  xf(b);
  return !sg ? 2 : z->err > 9 ? 4 : 0;
}
static u8 raw(u32 n) {                  /* the file as it is */
  u8 i = 0, s; i16 k;
  mx.size = n;
  for (;; i++) {
    s = mx_seg(i); if (!s) return 2;
#ifdef HOST
    { u8 *b = xm(16384); k = fs_read((u8)z->h, b, 16384); if (k > 0) far_wr(s, 0, b, k); xf(b); }
#else
    fs_seg = s; k = fs_read((u8)z->h, (void *)0x4000, 16384); fs_seg = 0;
#endif
    if (k < 0) return 1;
    if (n <= 16384) return 0;
    n -= 16384;
  }
}
static u32 str_(u32 a, char *t) {       /* a C string of the data */
  u8 i = 0, c;
  while (a < mx.size && (c = r1(a++)) != 0) if (t && i < 32) t[i++] = c < 32 || c > 126 ? ' ' : c;
  if (t) { while (i && t[i - 1] == ' ') i--; t[i] = 0; }
  return a;
}
static void skipb(u32 n) { while (n-- && !z->err) gc(); }

/* ---- the records ---------------------------------------------------- */
static u8 lha(void) {                   /* the header of the archive; the first file in it */
  u8 h = z->buf[0], lev = z->buf[20]; u16 n; u32 o = z->buf[11] | (u16)z->buf[12] << 8; o |= (u32)(z->buf[13] | (u16)z->buf[14] << 8) << 16;
  if (z->buf[5] != '5') return 4;
  if (lev == 2) z->p = z->buf[0] | (u16)z->buf[1] << 8;
  else {
    z->p = h + 2;
    if (lev == 1) { n = z->buf[h] | (u16)z->buf[h + 1] << 8; while (n > 2 && !z->err) { skipb(n - 2); n = gn(2); } }
  }
  if (z->p > z->n) return 4;
  return unlz(o);
}
static u8 ymhead(char *t) {
  u8 b[8]; u16 i, n; u32 a;
  rd(0, b, 4);
  if (b[0] != 'Y' || b[1] != 'M') return 4;
  mx.inter = 1; mx.rate = 50; mx.clock = 2000000; mx.loop = 0;
  if (b[2] == '2' || b[2] == '3') {
    mx.regs = 14; mx.base = 4; a = mx.size - 4;
    if (b[3] == 'b') { a -= 4; mx.loop = be4(mx.size - 4); }
    mx.frames = a / 14;
    return 0;
  }
  if (b[2] != '5' && b[2] != '6') return 4;
  mx.frames = be4(12); mx.inter = r1(19) & 1; n = (u16)r1(20) << 8 | r1(21); mx.clock = be4(22); mx.rate = r1(27); mx.loop = be4(28);
  a = 34 + ((u16)r1(32) << 8 | r1(33));
  for (i = 0; i < n && a < mx.size; i++) a += be4(a) + 4;
  a = str_(a, t); a = str_(a, t + 34); a = str_(a, 0);
  mx.base = a; mx.regs = 16;
  return 0;
}
static u8 vtx(char *t) {
  u8 i, c, *p; char *d; u32 n;
  z->p = 3; mx.loop = gn(2); mx.clock = g4_(); mx.rate = gc(); gn(2); n = g4_();
  for (i = 0; i < 5; i++) {
    d = i == 0 ? t : t + 34; p = (u8 *)d;
    while ((c = gc()) != 0 && !z->err) if (i < 2 && p - (u8 *)d < 32) *p++ = c < 32 || c > 126 ? ' ' : c;
    if (i < 2) *p = 0;
  }
  mx.inter = 1; mx.regs = 14; mx.base = 0; mx.frames = n / 14;
  return unlz(n);
}
static u16 mulk(u8 i, u16 v) {
  u32 r;
  if (mx.kv[i] != v) { mx.kv[i] = v; r = (u32)v * mx.k >> 8; mx.kr[i] = r > 65535 ? 65535 : (u16)r; }
  return mx.kr[i];
}
#ifdef HOST
static void get14(u8 *r) { u8 i; for (i = 0; i < 14; i++) { far_rd(mx.p[i].sg, mx.p[i].a & 0x3FFF, r + i, 1); if (++mx.p[i].a & 0x8000) mx.turn = 1; } }
#else
static void get14(u8 *r) __naked {      /* a byte of every register */
  (void)r;
  __asm
	ex	de, hl
	ld	hl, #_mx + 1
	di
	in	a, (0xB1)
	push	af
	ld	b, #14
1$:	ld	a, (hl)
	inc	hl
	out	(0xB1), a
	push	hl
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	ld	a, (hl)
	ld	(de), a
	inc	de
	pop	hl
	inc	(hl)
	inc	hl
	jr	nz, 2$
	inc	(hl)
	bit	7, (hl)
	jr	z, 2$
	ld	a, #1
	ld	(_mx + 43), a
2$:	inc	hl
	djnz	1$
	pop	af
	out	(0xB1), a
	ei
	ret
  __endasm;
}
#endif
static void point(void) {               /* the places of the registers for mx.pos */
  u8 i; u32 a = mx.base + mx.pos;
  for (i = 0; i < 14; i++, a += mx.frames) { mx.p[i].sg = mx.seg[(u8)(a >> 14)]; mx.p[i].a = (u16)a & 0x3FFF | 0x4000; }
  mx.nx = 1;
}
static u8 rec(u8 *r) {
  u8 i, q = 0, l = 0;
  mx.acc += mx.rate;                    /* (nearly always 50) */
  while (mx.acc >= 50) { mx.acc -= 50; if (mx.nx != 1) mx.nx = 0; else mx.nx = 2; if (++mx.pos >= mx.frames) { mx.pos = mx.loop; l = 1; mx.nx = 0; } }
  if (mx.inter) {
    if (mx.nx != 2) point();
    get14(r); mx.nx = 1;
    if (mx.turn) { mx.turn = 0; for (i = 0; i < 14; i++) if (mx.p[i].a & 0x8000) { u8 k = 0; while (mx.seg[k] != mx.p[i].sg) k++; mx.p[i].a = 0x4000; if (++k < mx.nseg) mx.p[i].sg = mx.seg[k]; } }
  } else rd(mx.base + mx.pos * mx.regs, r, 14);
  r[1] &= 15; r[3] &= 15; r[5] &= 15; r[6] &= 31; r[7] &= 63; r[8] &= 31; r[9] &= 31; r[10] &= 31;
  if (r[13] != 255) { mx.envp = r[13] & 15; q = 1; }
  r[13] = mx.envp; r[14] = q;
  if (mx.k != 256) {                    /* another clock than the one of the Spectrum */
    for (i = 0; i < 3; i++) { u16 v = mulk(i, *(u16 *)(r + i * 2)); if (v > 4095) v = 4095; *(u16 *)(r + i * 2) = v; }
    if ((r[8] | r[9] | r[10]) & 16) { u16 v = mulk(3, r[11] | (u16)r[12] << 8); r[11] = (u8)v; r[12] = v >> 8; }
    if ((r[7] & 0x38) != 0x38) { u16 v = r[6] * mx.k >> 8; r[6] = v > 31 ? 31 : (u8)v; }
  }
  return l;
}

/* ---- Sound Tracker -------------------------------------------------- */
static u8 sb_(u16 a) {
  if ((a & 0xFFE0) != mx.ca) { mx.ca = a & 0xFFE0; far_rd(mx.seg[a >> 14], mx.ca & 0x3FFF, mx.cb, 32); }
  return mx.cb[a & 31];
}
static u16 sw_(u16 a) { return sb_(a) | (u16)sb_(a + 1) << 8; }
static u16 item(u16 a, u16 n, u8 no) {  /* the ornament, sample ... with the number no in a list of things of n bytes; behind its number */
  u8 k;
  for (k = 0; k < 64 && a < (u16)mx.size; k++, a += n) if (sb_(a) == no) return a + 1;
  return 0;
}
static void spos(void) {
  u8 p = sb_(mx.poss + 1 + mx.ppos * 2), i; u16 a = item(mx.pats, 7, p);
  mx.tr = sb_(mx.poss + 2 + mx.ppos * 2);
  for (i = 0; i < 3; i++) { mx.c[i].at = sw_(a + i * 2); mx.c[i].skip = 1; }
}
static u8 stc(void) {
  u8 i; u16 o;
  if (mx.size < 130 || mx.size > 32768) return 4;
  mx.ca = 1; mx.cb = xm(32); mx.delay = sb_(0); mx.poss = sw_(1); o = sw_(3); mx.pats = sw_(5);
  if (!mx.delay || mx.delay > 64 || mx.poss >= (u16)mx.size || o >= (u16)mx.size || mx.pats >= (u16)mx.size || mx.poss < 27 || (mx.poss - 27) % 99 || !o || !mx.pats) return 4;
  mx.npos = sb_(mx.poss) + 1; mx.ppos = 0; mx.dcnt = 1; mx.envp = 0;
  for (i = 0; i < mx.npos; i++) if (!item(mx.pats, 7, sb_(mx.poss + 1 + i * 2))) return 4;
  for (i = 0; i < 16; i++) { mx.sa[i] = item(27, 99, i); mx.oa[i] = item(o, 33, i); }
  memset(mx.c, 0, sizeof(mx.c));
  for (i = 0; i < 3; i++) mx.c[i].smp = 1;
  spos(); return 0;
}
static u8 stick(u8 *r) {
  u8 i, b, g, l = 0, b0, b1, j; u16 t, a; Sc *c;
  r[14] = 0; r[11] = mx.envp; r[12] = 0; r[13] = mx.form;
  if (!--mx.dcnt) {
    mx.dcnt = mx.delay;
    for (i = 0, c = mx.c; i < 3; i++, c++) if (!--c->skip) {
      if (!i && sb_(c->at) == 0xFF) { if (++mx.ppos >= mx.npos) { mx.ppos = 0; l = 1; } spos(); }
      for (g = 64; g--; ) {
        b = sb_(c->at++);
        if (b < 0x60) { c->note = b; c->pos = 0; c->cnt = 32; c->on = 1; break; }
        else if (b < 0x70) c->smp = b & 15;
        else if (b < 0x80) { c->orn = b & 15; c->env = 0; }
        else if (b == 0x80) { c->on = 0; break; }
        else if (b == 0x81) break;
        else if (b == 0x82) { c->orn = 0; c->env = 0; }
        else if (b < 0x8F) { mx.form = r[13] = b & 15; r[14] = 1; mx.envp = r[11] = sb_(c->at++); c->env = 1; c->orn = 0; }
        else if (b == 0xFF) { c->at--; break; }
        else c->nskip = b - 0xA1;
      }
      c->skip = c->nskip + 1;
    }
  }
  r[7] = 0;
  for (i = 0, c = mx.c; i < 3; i++, c++) {
    r[8 + i] = 0; r[7] >>= 1;
    if (c->on && !--c->cnt) {           /* the 32 steps are over: the part that is repeated, or silence */
      a = mx.sa[c->smp] + 96;
      if ((b = sb_(a)) != 0) { c->pos = b - 1 & 31; c->cnt = sb_(a + 1) + 1; } else c->on = 0;
    }
    if (!c->on) { r[7] |= 0x24; continue; }
    j = c->note + mx.tr + sb_(mx.oa[c->orn] + c->pos); if (j > 95) j = j < 176 ? 95 : 0;
    a = mx.sa[c->smp] + c->pos * 3; b0 = sb_(a); b1 = sb_(a + 1);
    t = sb_(a + 2) | (u16)(b0 & 0xF0) << 4; t = (b1 & 0x20 ? nt1[j] + t : nt1[j] - t) & 0xFFF;
    r[i * 2] = (u8)t; r[i * 2 + 1] = t >> 8;
    if (b1 & 0x80) r[7] |= 0x20; else r[6] = b1 & 31;
    if (b1 & 0x40) r[7] |= 4;
    r[8 + i] = b0 & 15 | (c->env ? 16 : 0);
    c->pos = c->pos + 1 & 31;
  }
  return l;
}

u8 BANKED(mx_open)(cc *f, u32 size, char *t) {        /* t: the title and the author, 34 bytes each. 0, 1 file, 2 memory, 4 unknown, 5 it needs another machine */
  u8 r; i16 h;
  mx.nseg = 0; mx.type = 0; mx.cb = 0; t[0] = t[34] = 0;
  h = fs_open(f, 0); if (h < 0) return 1;
  z = xm(sizeof(Lz)); memset(z, 0, sizeof(Lz)); z->h = h;
  gc(); z->p = 0;
  mx.pos = 0; mx.acc = 0; mx.envp = 0; mx.form = 0; mx.k = 256; mx.nx = mx.turn = 0; memset(mx.kv, 0, 16);
  if (z->buf[2] == '-' && z->buf[3] == 'l' && z->buf[4] == 'h') { r = lha(); if (!r) { r = ymhead(t); mx.type = 1; } }
  else if (lo(z->buf[0]) == 'a' && lo(z->buf[1]) == 'y' && extis(f, ".vtx") || lo(z->buf[0]) == 'y' && lo(z->buf[1]) == 'm' && extis(f, ".vtx")) { r = vtx(t); mx.type = 1; }
  else {
    fs_seek((u8)h, 0);
    if (!memcmp(z->buf, "ZXAYEMUL", 8)) { r = size > 65535 ? 4 : raw(size); if (!r) r = ay_open(size, t); mx.type = 3; }
    else {
      r = raw(size);
      if (!r) { mx.type = 1; r = ymhead(t); if (r && extis(f, ".stc")) { mx.type = 2; r = stc(); } }
    }
  }
  if (!r && mx.type == 1) {
    if (!mx.frames || mx.base + mx.frames * mx.regs > mx.size + 64) r = 4;
    if (mx.loop >= mx.frames) mx.loop = 0;
    if (mx.rate < 10 || mx.rate > 200) mx.rate = 50;
    if (mx.clock > 3000000) mx.clock >>= 1;
    if (mx.clock > 900000 && (mx.clock < 1760000 || mx.clock > 1790000)) mx.k = (u16)(453990400 / mx.clock);
    mx.pos = 0xFFFFFFFF; if (mx.rate < 50) mx.acc = 50 - mx.rate;       /* (the first step goes to the first frame) */
  }
  fs_close((u8)h); xf(z);
  if (r) mx_close();
  return r;
}
u8 BANKED(mx_tick)(u8 *r) {
  if (mx.type == 1) return rec(r);
  if (mx.type == 2) return stick(r);
  return ay_tick(r);
}
