/* zip: makes a ZIP (deflate with the fixed codes) */
#include "sh.h"
#ifndef HOST
#include "hal.h"
extern u8 fs_seg;
#define pg(k) ((u8 *)((u16)(u8)(ztp + (k)) << 8))
#else
extern u8 *host_seg(u8 s);
static u8 *hpg; static u8 *pg(u8 k) { return hpg + (k - 5) * 256; }
#endif
#define B(x) i16 BANKED(x)(i16 n, char **v)
static u8 zws, ztp; static u32 zcrc;    /* the window (a RAM segment: two halves of 8 KB, the new part of the file and the one before it) */
#include "crc.h"
#define HB 1024                         /* places of the table of the last positions */
#define OB 3000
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
	cp	#144
	jr	nc, 8$
	add	a, #0x30
	jr	9$
8$:	scf
	rr	(hl)
	call	c, zst
9$:	ld	b, #8
10$:	rlca
	rr	(hl)
	call	c, zst
	djnz	10$
	jp	zwl
zst:	push	af			; a full byte
	push	de
	ld	a, (hl)
	ld	(hl), #0x80
	ld	de, (_zo)
	ld	(de), a
	inc	de
	ld	(_zo), de
	pop	de
	pop	af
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
	pop	bc
	dec	sp
	push	hl
	ld	a, c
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
static void bits(u16 v, u8 n) {         /* the lowest bit first */
  u8 c;
  for (; n; n--) { c = zbuf & 1; zbuf >>= 1; if ((u8)v & 1) zbuf |= 0x80; v >>= 1; if (c) { *zo++ = zbuf; zbuf = 0x80; } }
}
static void code(u8 v, u8 n) { u8 r = 0, k; for (k = n; k; k--) { r = r << 1 | (v & 1); v >>= 1; } bits(r, n); }       /* a Huffman code: the highest bit first */
static void mout(u8 len) {              /* a match */
  u8 l = len - 3, e = 0, c; u16 x = zdist - 1;
  if (l < 8) code(l + 1, 7);
  else {
    while (l >> e > 7) e++;
    c = 4 + 4 * e + ((l >> e) & 3) + 1; /* the code - 256 */
    if (c < 24) code(c, 7); else code(0xC0 + c - 24, 8);
    bits(l & ((1 << e) - 1), e);
  }
  if (x < 4) code((u8)x, 5);
  else {
    e = 0; while (x >> e > 3) e++;
    code(2 * e + 2 + ((u8)(x >> e) & 1), 5);
    bits(x & (((u16)1 << e) - 1), e);
  }
}
static void w2(u16 v) { *zo++ = (u8)v; *zo++ = v >> 8; }
static void w4(u32 v) { w2((u16)v); w2((u16)(v >> 16)); }
static u8 werr;
static void drain(u8 all_) {            /* the output buffer: whole sectors, or everything */
  u16 n = zo - obuf;
  if (!all_) { u32 e = (zpos + n) & ~511ul; n = e > zpos ? (u16)(e - zpos) : 0; }
  if (!n) return;
  if ((u16)fs_write((u8)zh, obuf, n) != n) werr = 1;
  zpos += n; memmove(obuf, obuf + n, zo - obuf - n); zo -= n;
}
static void pack(void) {                /* the new part zp ... ze */
  u16 p0, n; u8 l, *o0, b0, k0;
  while (zp < ze) {
    o0 = zo; b0 = zbuf; k0 = opn; p0 = zp;
    zlim = ze - zp > 1024 ? zp + 1024 : ze;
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

typedef struct { Str *cd; u16 cnt; u8 q, j, st; char *self; } Out;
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
static i16 zfile(cc *path, cc *nm, Ent *e) {
  i16 h = 0, k; u32 off, cs, done = 0; u16 m; char *f; u8 *p; u8 half = 0x40;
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
    if (m) { zp = (u16)half << 8; ze = zp + k; pack(); } else { far_rd(zws, (half - 0x40) << 8, zo, k); zo += k; }
    zhis = half; half ^= 0x20;
    con_brk(); if (intr || werr) break;
  }
  if (!(e->attr & A_DIR)) fs_close((u8)h);
  if (m) { if (opn) bits(0, 7); bits(3, 10); while (zbuf != 0x80) bits(0, 1); }       /* (an empty last block) */
  e->size = done; zcrc = ~zcrc; if (e->attr & A_DIR) zcrc = 0;
  cs = zpos + (zo - obuf) - cs;
  drain(1);
  fs_seek((u8)zh, off + 14); w4(zcrc); w4(cs); w4(done); if (fs_write((u8)zh, obuf, 12) != 12) werr = 1; zo = obuf; fs_seek((u8)zh, zpos);
  head(nm, e, 0, m, cs, off); z->cnt++;
  if (!z->q) { if (m) { outs(" (deflated "); outn(done > cs ? (i32)((done - cs) * 100 / done) : 0); outln("%)"); } else outln(" (stored 0%)"); }
  if (intr || werr) return 1;
  return k < 0;
}
static i16 zadd(char *path, u8 deep) {
  Ent *e = xm(sizeof(Ent)); Dir *d; Vec l; u16 i; i16 st = 0; char *t, *nm; cc *p;
  if (fs_stat(path, e)) { errfs("zip", path); xf(e); return 1; }
  t = fs_abs(path); i = eq(t, z->self); xf(t); if (i) { xf(e); return 0; }     /* (not itself) */
  for (p = path; ; ) { if (p[0] && p[1] == ':') p += 2; else if (*p == '/') p++; else if (*p == '.' && p[1] == '/') p += 2; else if (*p == '.' && p[1] == '.' && p[2] == '/') p += 3; else break; }
  if (z->j) p = basen(p);
  nm = xm(strlen(p) + 2); strcpy(nm, p); i = strlen(nm); if (i && nm[i - 1] == '/') nm[--i] = 0;
  if (e->attr & A_DIR) {
    if (i && !eq(nm, dot) && !eq(nm, "..") && !z->j) { strcat(nm, "/"); st = zfile(path, nm, e); }
    if (deep < 12) {
      d = xm(sizeof(Dir)); vec_init(&l);
      if (!fs_opendir(d, path)) while (fs_readdir(d, e)) vec_add(&l, sdup(e->name));
      xf(d);
      for (i = 0; i < l.n && !intr && !werr; i++) { t = eq(path, dot) ? sdup(l.v[i]) : joinpath(path, l.v[i]); st |= zadd(t, deep + 1); xf(t); }
      vec_free(&l);
    }
  } else st = zfile(path, nm, e);
  xf(nm); xf(e);
  return st;
}
B(c_zip) {
  i16 i, st = 0, c; char *f, *p, *t; Ent *e; u16 g; u32 a, b; u8 fo = 0;
  z = xm(sizeof(Out)); memset(z, 0, sizeof(Out));
  for (i = 1; i < n && v[i][0] == '-' && v[i][1]; i++) for (p = v[i] + 1; *p; p++) {
    if (*p == 'q') z->q = 1; else if (*p == 'j') z->j = 1; else if (*p == 'f') fo = 1;
    else if (*p != 'r' && !isdg(*p)) { errs(v[0], v[i], "invalid option"); return 2; }
  }
  if (n - i < 2) { outln("usage: zip [-f overwrite] [-j no directories] [-q quiet] file.zip file|directory ..."); return 2; }
  f = xm(strlen(v[i]) + 5); strcpy(f, v[i++]); if (!strchr(basen(f), '.')) strcat(f, ".zip");
  e = xm(sizeof(Ent));
  if (!fs_stat(f, e) && !fo) {
    if (tty(0)) { outs("replace "); outs(f); outs("? [y]es, [n]o: "); con_flush(); c = con_key(); intr = 0; outc(c == 'y' ? 'y' : 'n'); nl(); } else c = 'n';
    if (c != 'y') { errs(v[0], f, "the file exists"); return 1; }
  }
  xf(e);
  z->self = fs_abs(f); werr = 0; zpos = 0;
  zhash = xm(HB * 2); obuf = xm(OB); zo = obuf;
#ifdef HOST
  hpg = xm(1024); p = 0; zws = (u8)seg_get();
#else
  p = xm(1024 + 255); ztp = (u8)(((u16)p + 255) >> 8) - 5;
  if (!zws) { g = seg_get(); zws = g ? (u8)g : seg_force(); }
  if (!zws) { errs(v[0], 0, "out of memory"); return 1; }
#endif
  crctab();
  zh = fs_open(f, 1);
  if (zh < 0) { errfs(v[0], f); st = 1; goto out; }
  z->cd = str_mem();
  for (; i < n && !intr && !werr; i++) st |= zadd(v[i], 0);
  if (!intr && !werr) {
    drain(1); a = zpos; str_rewind(z->cd);
    while ((g = sfill(z->cd)) != 0) { if (g > 512) g = 512; memcpy(zo, z->cd->buf + z->cd->pos, g); zo += g; z->cd->pos += g; drain(0); }
    b = zpos + (zo - obuf) - a;
    w4(0x06054B50ul); w4(0); w2(z->cnt); w2(z->cnt); w4(b); w4(a); w2(0); drain(1);
  }
  str_close(z->cd);
  if (fs_close((u8)zh)) werr = 1;
  if (werr) errs(v[0], f, "write error (is the disk full?)");
  if (intr || werr) { fs_unlink(f); st = 1; }
  else if (!z->cnt) { fs_unlink(f); errs(v[0], 0, "nothing to do"); st = 12; }
out:
  seg_put(zws); zws = 0; xf(zhash); xf(obuf); xf(p); xf(z->self); xf(z); xf(f);
#ifdef HOST
  xf(hpg);
#endif
  if (!mc_on) chkint();
  return st ? (st & 12 ? 12 : 1) : 0;
}
