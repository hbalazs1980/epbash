/* zip: makes a ZIP (deflate with the fixed codes) */
#include "sh.h"
#ifndef HOST
#include "hal.h"
extern u8 fs_seg;
#define pg(k) ((u8 *)((u16)(u8)(ztp + (k)) << 8))
#else
extern u8 *host_seg(u8 s); extern u8 seg_force(void);
static u8 *hpg; static u8 *pg(u8 k) { return hpg + (k - 5) * 256; }
#endif
#define B(x) i16 BANKED(x)(i16 n, char **v)
static u8 zws, ztp; static u32 zcrc;    /* the window (a RAM segment: two halves of 8 KB, the new part of the file and the one before it) */
#include "crc.h"
#define HB 1024                         /* places of the table of the last positions */
#define OB 880
static u16 zp, ze, zlim, zdist;         /* the position, the end of the new part, the end of this piece (4000h-8000h); the distance of the match */
static u8 zhis, zmax, zbuf;             /* the high byte of the oldest position; the bits that wait for a full byte (a 1 follows them) */
static u16 *zhash; static u8 *zo, *obuf; static u8 opn;
static i16 zh; static u32 zpos;         /* the output file, what is written already */

#ifdef HOST
static void put1(u8 b) { u8 c = zbuf & 1; zbuf = zbuf >> 1 | (b ? 128 : 0); if (c) { *zo++ = zbuf; zbuf = 0x80; } }
static u16 *hsh(u16 p) { u8 *w = host_seg(zws) - 0x4000, a = w[p], b = w[p + 1], c = w[p + 2], l = a << 1 ^ b; l = l << 2 | l >> 6; l ^= c; a ^= b; a = a >> 6; return zhash + (l | (a & 3) << 8); }
/* literals until a match (its length; zdist) or the end of the piece (0) */
static u8 zlz(void) {
  u8 *w = host_seg(zws) - 0x4000, c, i; u16 r, o, *h, n;
  while (zp < zlim) {
    r = ze - zp;
    if (r > 2) {
      h = hsh(zp); o = *h; *h = zp; zdist = (zp - o) & 0x3FFF;
      if (o && zdist && zdist <= ((zp - (zhis << 8)) & 0x3FFF)) {
        zmax = r > 255 ? 255 : r;
        for (n = 0; n < zmax && w[zp + n] == w[o]; n++) if (++o == 0x8000) o = 0x4000;
        if (n > 2) return (u8)n;
      }
    }
    c = w[zp++];
    if (c >= 144) { put1(1); } else c += 0x30;
    for (i = 0; i < 8; i++) { put1(c >> 7); c <<= 1; }
  }
  return 0;
}
static void zins(u16 p, u8 n) { while (n--) { *hsh(p) = p; p++; } }
#else
static u8 zsv, zml;
static u8 zlz(void) __naked {
  __asm
	in	a, (0xB1)
	ld	(_zsv), a
	ld	a, (_zws)
	out	(0xB1), a
	ld	de, (_zp)
zwl:	ld	hl, (_zlim)
	or	a
	sbc	hl, de
	jr	c, zw0
	jr	z, zw0
	ld	hl, (_ze)
	or	a
	sbc	hl, de
	ld	a, h
	or	a
	jr	nz, 1$
	ld	a, l
	cp	#3
	jp	c, zlt			; the last two bytes
	jr	2$
1$:	ld	a, #255
2$:	ld	(_zmax), a
	call	zhs
	ld	c, (hl)			; BC = the last position with the same three bytes
	ld	(hl), e
	inc	hl
	ld	b, (hl)
	ld	(hl), d
	ld	a, b
	or	a
	jr	z, zlt
	ld	a, e
	sub	c
	ld	l, a
	ld	a, d
	sbc	a, b
	and	#0x3F
	ld	h, a
	or	l
	jr	z, zlt
	ld	(_zdist), hl
	ld	a, (_zhis)		; is it still in the window?
	neg
	add	a, d
	and	#0x3F
	cp	h
	jr	c, zlt
	jr	nz, 3$
	ld	a, e
	cp	l
	jr	c, zlt
3$:	ld	h, b
	ld	l, c
	push	de
	ld	a, (_zmax)
	ld	b, a
zwb:	ld	a, (de)
	cp	(hl)
	jr	nz, zwe
	inc	de
	inc	hl
	bit	7, h
	jr	nz, zwr
zwc:	djnz	zwb
zwe:	ld	a, (_zmax)
	sub	b
	pop	de
	cp	#3
	jr	c, zlt
zw1:	ld	(_zml), a
	ld	(_zp), de
	ld	a, (_zsv)
	out	(0xB1), a
	ld	a, (_zml)
	ret
zwr:	ld	h, #0x40
	jr	zwc
zw0:	xor	a
	jr	zw1
zlt:	ld	a, (de)			; a literal: 8 bits, or 9 from 144
	inc	de
	ld	hl, #_zbuf
	ld	c, (hl)
	cp	#144
	jr	nc, 8$
	add	a, #0x30
	jr	9$
8$:	scf
	rr	c
	call	c, zst
9$:	rlca
	rr	c
	call	c, zst
	rlca
	rr	c
	call	c, zst
	rlca
	rr	c
	call	c, zst
	rlca
	rr	c
	call	c, zst
	rlca
	rr	c
	call	c, zst
	rlca
	rr	c
	call	c, zst
	rlca
	rr	c
	call	c, zst
	rlca
	rr	c
	call	c, zst
	ld	a, c
	ld	(_zbuf), a
	jp	zwl
zst:	ld	hl, (_zo)		; a full byte
	ld	(hl), c
	inc	hl
	ld	(_zo), hl
	ld	c, #0x80
	ret
; HL = the place in the table for the three bytes at DE
zhs:	ld	h, d
	ld	l, e
	ld	a, (hl)
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	ld	h, a
	add	a, a
	xor	c
	rlca
	rlca
	xor	b
	ld	l, a
	ld	a, h
	xor	c
	rlca
	rlca
	and	#3
	ld	h, a
	add	hl, hl
	ld	bc, (_zhash)
	add	hl, bc
	ret
  __endasm;
}
static u8 zcn;
/* the positions p ... p + n - 1 go into the table */
static void zins(u16 p, u8 n) __naked {
  (void)p; (void)n;
  __asm
	ex	de, hl
	pop	hl
	dec	sp			; (never let SP go above n: an interrupt would write there)
	pop	bc
	push	hl
	ld	a, b
	or	a
	ret	z
	ld	(_zcn), a
	in	a, (0xB1)
	ld	(_zsv), a
	ld	a, (_zws)
	out	(0xB1), a
1$:	call	zhs
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	de
	ld	hl, #_zcn
	dec	(hl)
	jr	nz, 1$
	ld	a, (_zsv)
	out	(0xB1), a
	ret
  __endasm;
}
#endif
/* pages 9 ... 13 from ztp: the codes of the lengths (low, high byte, number of bits); of the distances to 256, and by 128 above (code | extra bits << 5) */
#ifdef HOST
static void bits(u16 v, u8 n) {         /* the lowest bit first */
  u8 c;
  for (; n; n--) { c = zbuf & 1; zbuf >>= 1; if ((u8)v & 1) zbuf |= 0x80; v >>= 1; if (c) { *zo++ = zbuf; zbuf = 0x80; } }
}
static void mout(u8 l) {                /* a match */
  u16 x = zdist - 1; u8 c;
  bits(pg(9)[l] | (u16)pg(10)[l] << 8, pg(11)[l]);
  if (x < 256) { c = pg(12)[x]; bits(c, 5); bits(x, c >> 5); } else { c = pg(13)[x >> 7]; bits(c, 5); bits(x, (c >> 5) + 7); }
}
#else
static void bits(u16 v, u8 n) __naked {
  (void)v; (void)n;
  __asm
	pop	de
	dec	sp
	pop	bc
	push	de
	ld	a, (_zbuf)
	ld	c, a
	ld	a, b
	or	a
	ret	z
	call	zpb
	ld	a, c
	ld	(_zbuf), a
	ret
; B bits of HL
zpb:	srl	h
	rr	l
	rr	c
	jr	c, zpc
	djnz	zpb
	ret
zpc:	push	hl
	call	zst
	pop	hl
	djnz	zpb
	ret
  __endasm;
}
static u8 ztb, zts;
static u8 b1_now(void) __naked { __asm__("in a, (0xB1)\n\tret"); }
static void mout(u8 l) __naked {
  (void)l;
  __asm
	ld	l, a
	in	a, (0xB1)
	push	af
	ld	a, (_zts)		; the tables are in the segment of the output
	out	(0xB1), a
	ld	a, (_ztb)
	ld	h, a
	ld	e, (hl)
	inc	h
	ld	d, (hl)
	inc	h
	ld	b, (hl)
	ex	de, hl
	ld	a, (_zbuf)
	ld	c, a
	call	zpb
	ld	de, (_zdist)
	dec	de
	ld	a, d
	or	a
	ld	a, (_ztb)
	jr	nz, 1$
	add	a, #3
	ld	h, a
	ld	l, e
	ld	l, (hl)
	xor	a
	jr	2$
1$:	add	a, #4
	ld	h, a
	ld	a, e
	rlca				; the carry = bit 7
	ld	a, d
	rla
	ld	l, a
	ld	l, (hl)
	ld	a, #7
2$:	ld	b, a
	ld	a, l
	rlca
	rlca
	rlca
	and	#7
	add	a, b
	push	de
	push	af
	ld	b, #5
	call	zpb
	pop	af
	pop	hl
	ld	b, a
	or	a
	call	nz, zpb
	ld	a, c
	ld	(_zbuf), a
	pop	af
	out	(0xB1), a
	ret
  __endasm;
}
#endif
static u8 rev(u8 v, u8 n) { u8 r = 0; for (; n; n--) { r = r << 1 | (v & 1); v >>= 1; } return r; }
static u8 dcode(u16 x, u8 e0) {         /* the code of a distance - 1 */
  u8 e = 0;
  if (x < 4) return rev((u8)x, 5);
  while (x >> e > 3) e++;
  return rev(2 * e + 2 + ((u8)(x >> e) & 1), 5) | (e - e0) << 5;
}
#ifdef HOST
#define tp(k) pg(9 + k)
#else
#define tp(k) ((u8 *)((u16)(u8)(ztb + (k)) << 8))
#endif
static void tables(void) {
  u16 i, x; u8 l, e, c, n;
  for (i = 3; i < 256; i++) {
    l = (u8)i - 3; e = 0;
    if (l < 8) c = l + 1; else { while (l >> e > 7) e++; c = 5 + 4 * e + ((l >> e) & 3); }
    if (c < 24) n = 7; else { n = 8; c += 0xC0 - 24; }
    x = rev(c, n) | (u16)(l & ((1 << e) - 1)) << n;
    tp(0)[i] = (u8)x; tp(1)[i] = x >> 8; tp(2)[i] = n + e;
  }
  for (i = 0; i < 256; i++) tp(3)[i] = dcode(i, 0);
  for (i = 2; i < 128; i++) tp(4)[i] = dcode(i << 7, 7);
}
static void w2(u16 v) { *zo++ = (u8)v; *zo++ = v >> 8; }
static void w4(u32 v) { w2((u16)v); w2((u16)(v >> 16)); }
static u8 zwerr;
static u8 zos; static u16 zon;          /* a RAM segment for the output (0 = none), the bytes in it: few big writes are much faster than many small ones */
static void zflush(u8 all_) {            /* the segment into the file: whole sectors, or everything */
  u16 n = zon, r = 0;
  if (!all_) { r = (u16)zpos & 511; if (r > n) r = n; n -= r; }
  if (!n) return;
#ifdef HOST
  if (fs_write((u8)zh, host_seg(zos), n) != n) zwerr = 1;
#else
  fs_seg = zos; if ((u16)fs_write((u8)zh, (void *)0x4000, n) != n) zwerr = 1; fs_seg = 0;
#endif
  if (r) { far_rd(zos, n, obuf, r); far_wr(zos, 0, obuf, r); }
  zon = r;
}
static void drain(u8 all_) {            /* the output buffer into the segment, or into the file */
  u16 n = zo - obuf;
  if (zos) { if (n) far_wr(zos, zon, obuf, n); zon += n; zpos += n; zo = obuf; if (zon > 12288) zflush(0); return; }
  if (!all_) { u32 e = (zpos + n) & ~511ul; n = e > zpos ? (u16)(e - zpos) : 0; }
  if (!n) return;
  if ((u16)fs_write((u8)zh, obuf, n) != n) zwerr = 1;
  zpos += n; memmove(obuf, obuf + n, zo - obuf - n); zo -= n;
}
static void pack(void) {                /* the new part zp ... ze */
  u16 p0, n; u8 l, *o0, b0, k0;
  while (zp < ze) {
    o0 = zo; b0 = zbuf; k0 = opn; p0 = zp;
    n = zos ? 512 : 256;                /* (9 bits a byte at worst; without zos 511 bytes may still wait in obuf) */
    zlim = ze - zp > n ? zp + n : ze;
    if (!opn) { bits(2, 3); opn = 1; }
    while ((l = zlz()) != 0) {
      mout(l);
      n = ze - zp; n = n > 3 ? n - 3 : 0; if (n > l - 1) n = l - 1;
      zins(zp + 1, (u8)n); zp += l;
    }
    n = zp - p0;
    if ((u16)(zo - o0) > n + 4) {       /* it did not become shorter: a stored block */
      zo = o0; zbuf = b0;
      if (k0) bits(0, 7);
      opn = 0; bits(0, 3); while (zbuf != 0x80) bits(0, 1);
      w2(n); w2(~n);
      far_rd(zws, p0 & 0x3FFF, zo, n); zo += n;
    }
    drain(0);
  }
}

typedef struct { Str *cd; u16 cnt; u8 q, j, dry; char *self, *tmp; cc *pre; Vec nm; } Out;      /* dry: only the names are collected (nm); pre: the directory in the ZIP */
static Out *z;
static void head(cc *nm, Ent *e, u8 local, u16 m, u32 cs, u32 off) {   /* a local header, or one of the central directory */
  u8 i; u8 *p = zo;
  w4(local ? 0x04034B50ul : 0x02014B50ul);
  if (!local) w2(20);
  w2(20); w2(0); w2(m); w2(e->time); w2(e->date ? e->date : 33); w4(zcrc); w4(cs); w4(e->size); w2(strlen(nm)); w2(0);
  if (!local) { w2(0); w2(0); w2(0); w4(e->attr); w4(off); }
  for (; *nm; nm++) *zo++ = *nm;
  if (!local) { sputn(z->cd, (char *)p, zo - p); zo = p; }
}
static u32 cb;
/* (functions of their own: SDCC 4.6.0 cannot compile them in one) */
static void sizes(u32 off, u32 cs, u32 done) {
  u8 *p;
  drain(1);                             /* the sizes into the local header: it may be still in the segment */
  w4(zcrc); w4(cs); w4(done);
  cb = zpos - zon;
  if (zos && off >= cb) { cb = off - cb; far_wr(zos, (u16)cb, obuf, 12); }
  else {
    zo = obuf + 12; p = xm(12); memcpy(p, obuf, 12); zflush(1);
    fs_seek((u8)zh, off); if (fs_write((u8)zh, p, 12) != 12) zwerr = 1; xf(p); fs_seek((u8)zh, zpos);
  }
}
static void chunk(u8 half, u16 k, u16 m) {
  static u16 n;
  n = k; zp = (u16)half << 8; ze = zp + n;
  if (m) pack(); else { far_rd(zws, zp & 0x3FFF, zo, n); zo += n; }
}
static i16 zfile(cc *path, cc *nm, Ent *e) {
  i16 h = 0, k = 0; u32 off, cs, done = 0; u16 m; u8 *p; static u8 half;
  if (z->dry) { vec_add(&z->nm, sdup(nm)); return 0; }
  half = 0x40;
  if (e->attr & A_DIR) e->size = 0;
  else { h = fs_open(path, 0); if (h < 0) { errfs("zip", path); return 1; } }
  if (!z->q) { outs("  adding: "); outs(nm); con_flush(); }
  drain(1); off = zpos; m = e->size > 3 ? 8 : 0; zcrc = 0xFFFFFFFFul; zp = 0;
  head(nm, e, 1, m, 0, 0); cs = zpos + (zo - obuf);
  zbuf = 0x80; opn = 0; memset(zhash, 0, HB * 2); zhis = 0x40;
  while (!(e->attr & A_DIR)) {
#ifdef HOST
    k = fs_read((u8)h, host_seg(zws) + (half - 0x40) * 256, 8192);
#else
    fs_seg = zws; k = fs_read((u8)h, (void *)((u16)half << 8), 8192); fs_seg = 0;
#endif
    if (k <= 0) break;
    zcs = half; crc_(k); done += k;
    chunk(half, k, m);
    zhis = half; half ^= 0x20;
    if (!z->q && tty(1) && done < e->size) { outc('.'); con_flush(); }    /* it takes long: a dot for every 8 KB */
    con_brk(); if (intr || zwerr) break;
  }
  if (!(e->attr & A_DIR)) fs_close((u8)h);
  if (m) { if (opn) bits(0, 7); bits(3, 10); while (zbuf != 0x80) bits(0, 1); }       /* (an empty last block) */
  e->size = done; zcrc = ~zcrc; if (e->attr & A_DIR) zcrc = 0;
  cs = zpos + (zo - obuf) - cs;
  sizes(off + 14, cs, done);
  zo = obuf;
  head(nm, e, 0, m, cs, off); z->cnt++;
  if (!z->q) { if (m) { outs(" (deflated "); cb = 0; if (done > cs) { cb = done - cs; cb = cb * 100 / done; } outn((i32)cb); outln("%)"); } else outln(" (stored 0%)"); }
  if (intr || zwerr) return 1;
  return k < 0;
}
static i16 zadd(char *path, u8 deep) {
  Ent *e = xm(sizeof(Ent)); Dir *d; Str *l; u16 i; i16 st = 0; char *t, *nm, *r; cc *p;
  if (fs_stat(path, e)) { if (!z->dry) errfs("zip", path); xf(e); return 1; }
  t = fs_abs(path); i = eq(t, z->self) || eq(t, z->tmp); xf(t); if (i) { xf(e); return 0; }     /* (not itself) */
  for (p = path; ; ) { if (p[0] && p[1] == ':') p += 2; else if (*p == '/') p++; else if (*p == '.' && p[1] == '/') p += 2; else if (*p == '.' && p[1] == '.' && p[2] == '/') p += 3; else break; }
  if (z->j) p = basen(p);
  nm = xm(strlen(z->pre) + strlen(p) + 3); *nm = 0; if (*z->pre) { strcpy(nm, z->pre); strcat(nm, "/"); }
  strcat(nm, p); i = strlen(p); if (i && p[i - 1] == '/') { nm[strlen(nm) - 1] = 0; i--; }
  if (e->attr & A_DIR) {
    if (i && !eq(p, dot) && !eq(p, "..") && !z->j) { strcat(nm, "/"); st = zfile(path, nm, e); }
    if (deep < 12) {
      d = xm(sizeof(Dir)); l = str_mem();       /* (a stream: many names would fill the heap) */
      if (!fs_opendir(d, path)) while (fs_readdir(d, e)) { sputn(l, e->name, strlen(e->name)); sputc(l, '\n'); }
      xf(d); str_rewind(l);
      while (!intr && !zwerr && (r = sgets_(l)) != 0) { t = eq(path, dot) ? sdup(r) : joinpath(path, r); st |= zadd(t, deep + 1); xf(t); xf(r); }
      str_close(l);
    }
  } else st = zfile(path, nm, e);
  xf(nm); xf(e);
  return st;
}
static i16 keep(u8 del) {               /* the entries of the old ZIP which stay. del: 0 or how zo_next deletes. 0, 2 = damaged, 12 = no such name in it */
  u32 off, len, o0 = 0, l0 = 0, at = 0; u8 r;
  for (;;) {
    off = len = 0; r = zo_next(z->cd, &z->nm, del, at, &off, &len);
    if (r == 2) { errs("zip", 0, "the old ZIP is damaged, it was not changed"); return 2; }
    if (r == 1) { z->cnt++; at += len; if (l0 && o0 + l0 == off) { l0 += len; continue; } }       /* (neighbours at once) */
    if (l0 && zo_copy(zws, (u8)zh, o0, l0)) { zwerr = 1; return 1; }
    o0 = off; l0 = len;
    if (r != 1 || intr) break;
  }
  zpos = at; return del && !r ? 12 : 0;
}
B(c_zip) {
  i16 i, st = 0; char *f, *p; Ent *e; u16 g; u32 a, b; u8 fo = 0, del = 0, old, was;
  z = xm(sizeof(Out)); memset(z, 0, sizeof(Out)); z->pre = ""; vec_init(&z->nm);
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'q') z->q = 1; else if (*p == 'j') z->j = 1; else if (*p == 'f') fo = 1; else if (*p == 'd') del = 1;
    else if (*p == 'p' && !p[1] && i + 1 < n) { z->pre = v[++i]; break; }
    else if (*p != 'r' && !isdg(*p)) { errs(v[0], v[i], "invalid option"); xf(z); return 2; }
  }
  if (n - i < 2) { xf(z); outln("usage: zip [-f new ZIP] [-j no directories] [-p directory in the ZIP] [-q quiet] file.zip file|directory ...\n       zip -d file.zip name ...   deletes from the ZIP"); return 2; }
  f = xm(strlen(v[i]) + 5); strcpy(f, v[i++]); if (!strchr(basen(f), '.')) strcat(f, ".zip");
  e = xm(sizeof(Ent));
  was = !fs_stat(f, e); if (was && e->attr & (A_DIR | A_RO)) { fs_err = 0xA7; errfs(v[0], f); xf(e); xf(z); xf(f); return 1; }
  old = was && !fo;
  z->self = fs_abs(f); z->tmp = sdup(z->self); zwerr = 0; zpos = 0;
  if (del && !old) { errfs(v[0], f); xf(e); goto no; }
  /* it is made as zip0.tmp: an old ZIP stays as it is until everything is written, and after STOP there is no half of a ZIP */
  p = (char *)basen(z->tmp); g = p - z->tmp; p = xm(g + 9); memcpy(p, z->tmp, g); strcpy(p + g, "zip0.tmp"); xf(z->tmp); z->tmp = p;
  while (!fs_stat(p, e) && p[g + 3] < '9') p[g + 3]++;
  xf(e);
  if (old) {
    if (del) for (; i < n; i++) vec_add(&z->nm, sdup(v[i])); else { z->dry = 1; for (g = i; g < (u16)n; g++) zadd(v[g], 0); z->dry = 0; }
    z->cd = str_mem();                  /* (first the things which stay: no holes in the heap) */
    if (zo_open(f)) { str_close(z->cd); goto no; }
  }
  else z->cd = str_mem();
  p = 0; zhash = 0; obuf = 0;
  if (!zws) { g = seg_get(); zws = g ? (u8)g : seg_force(); }
  if (!zws) { errs(v[0], 0, "out of memory"); st = 1; goto out; }
  zh = fs_open(z->tmp, 3);              /* (it goes away by itself, see fs_keep) */
  if (zh < 0) { errfs(v[0], z->tmp); st = 1; goto out; }
  if (old) { st = keep(del ? 1 + z->q : 0); zo_close(); }             /* (its buffers go before those of the packing come) */
  if (st == 12) errs(v[0], f, "no such name in it");
  if (!zos) zos = (u8)seg_get();       /* (after an abort it may be still there) */
  obuf = xm(OB); zo = obuf; zon = 0;
  if (!del && st < 2) {
    zhash = xm(HB * 2);
#ifdef HOST
    hpg = xm(9 * 256); crctab(); tables();
#else
    p = xm((zos ? 4 : 9) * 256 + 255); ztp = (u8)(((u16)p + 255) >> 8) - 5; crctab();
    if (zos) {                          /* the tables live behind the output in its segment */
      char *w = (char *)zhash;          /* (made in the hash table, which is still free) */
      ztb = (u8)(((u16)w + 255) >> 8);
      tables(); far_wr(zos, 0x3B00, (char *)((u16)ztb << 8), 5 * 256); ztb = 0x7B; zts = zos;
    } else { ztb = ztp + 9; zts = b1_now(); tables(); }
#endif
  }
  for (; i < n && !del && !intr && !zwerr && st < 2; i++) st |= zadd(v[i], 0);
  if (!intr && !zwerr && st < 2) {
    drain(1); a = zpos; str_rewind(z->cd);
    while ((g = sfill(z->cd)) != 0) { if (g > 256) g = 256; memcpy(zo, z->cd->buf + z->cd->pos, g); zo += g; z->cd->pos += g; drain(0); }
    b = zpos + (zo - obuf) - a;
    w4(0x06054B50ul); w4(0); w2(z->cnt); w2(z->cnt); w4(b); w4(a); w2(0); drain(1); zflush(1);
  }
  str_close(z->cd); z->cd = 0;
  if (!intr && !zwerr && st < 2 && (z->cnt || del)) {
    fs_keep((u8)zh);
    if (fs_close((u8)zh)) { zwerr = 1; fs_unlink(z->tmp); }
    else if (was && fs_unlink(f)) { errfs(v[0], f); fs_unlink(z->tmp); st = 1; }
    else if (fs_rename(z->tmp, basen(f))) { errfs(v[0], z->tmp); st = 1; }      /* (everything is in the scratch file) */
  } else {
    fs_close((u8)zh);
    if (!intr && !zwerr && st < 2) { errs(v[0], 0, "nothing to do"); st = 12; } else if (st < 12) st = 1;
  }
  if (zwerr) { errs(v[0], f, "write error (is the disk full?)"); st = 1; }
out:
  zo_close(); if (z->cd) str_close(z->cd); if (zws) seg_put(zws); zws = 0; if (zos) seg_put(zos); zos = 0; xf(zhash); xf(obuf); xf(p); xf(z->self); xf(z->tmp); vec_free(&z->nm); xf(z); xf(f);
#ifdef HOST
  xf(hpg); hpg = 0;
#endif
  if (!mc_on) chkint();
  return st ? (st & 12 ? 12 : 1) : 0;
no:
  xf(z->self); xf(z->tmp); vec_free(&z->nm); xf(z); xf(f); return 1;
}
