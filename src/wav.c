/* play: sound files. .wav, and .epa: our own packed form (tools/hang.py makes it on the PC: from an MP3 too). The Dave gives the
   samples as 6 bits on both sides (the right one is half a step higher: together they are 7 bits). The Z80 has no time for
   anything else, so the interrupts are off, and what is played must be in the memory: a longer file is played in parts */
#include "sh.h"
#ifdef HOST
u8 wav_play(cc *f, u32 size) { (void)f; (void)size; return 4; }
#else
#include "hal.h"
extern u8 fs_seg;
#define MAXS 120
typedef struct {
  u8 *list; u8 n, endh; u16 start;      /* the segments; the end in the last one (its page); where to start in the first */
  u8 k; u16 frac;                       /* how long to wait between two samples */
  u8 st, pred, tab, epa, key, row;      /* .epa: the step (<< 4), the last sample, the page of the tables; the keys at the end */
  u8 o[4], x; u16 inc;                  /* conv: the places of the bytes in a frame, the sign, the next frame */
} Wv;
static __at (0xBF40) Wv wv;             /* before Ay (link.py knows it) */
/* .epa: 4 bits are the change of the sample, its size depends on the step; the big changes make the step bigger (hang.py has the same) */
static const u8 steps[16] = { 2, 3, 4, 6, 8, 11, 15, 20, 27, 36, 48, 64, 85, 113, 150, 200 };
static const i8 adj[8] = { -1, -1, 0, 0, 1, 2, 3, 4 };
static void wloop(void) __naked {
  __asm
	push	ix
	di
	in	a, (0xB1)
	push	af
	ld	a, #0x18		; the volumes are the output now
	out	(0xA7), a
	ld	a, (_wv + 6)
	ld	(5$+1), a
	exx
	ld	de, (_wv + 7)
	exx
	ld	a, (_wv + 11)
	ld	(3$+1), a
	ld	(4$+1), a
	ld	ix, (_wv)
	ld	a, 0 (ix)
	out	(0xB1), a
	ld	a, (_wv + 2)
	dec	a
	ld	a, #0x80
	jr	nz, 10$
	ld	a, (_wv + 3)
10$:	ld	(11$+1), a
	ld	hl, (_wv + 9)
	ld	c, l
	ld	e, h
	ld	hl, (_wv + 4)
	ld	a, #7
	ld	(_wv + 14), a
	out	(0xB5), a
	ld	a, (_wv + 12)
	or	a
	jr	nz, 2$
; bytes: 187 T and the wait
1$:	ld	e, (hl)
	inc	hl
	ld	a, l
	or	a
	call	z, 6$
	call	7$
	jr	1$
; .epa: 235 T
2$:	ld	a, (hl)
	rrca
	rrca
	rrca
	rrca
	and	a, #15
	or	a, c
	ld	c, a
3$:	ld	b, #0
	ld	a, (bc)
	add	a, e
	ld	e, a
	inc	b
	ld	a, (bc)
	ld	c, a
	jr	12$
12$:	call	7$
	ld	a, (hl)
	inc	hl
	and	a, #15
	or	a, c
	ld	c, a
4$:	ld	b, #0
	ld	a, (bc)
	add	a, e
	ld	e, a
	inc	b
	ld	a, (bc)
	ld	c, a
	ld	a, l
	or	a
	call	z, 6$
	call	7$
	jr	2$
; a sample goes out, the keyboard, the wait
7$:	ld	a, e
	rrca
	rrca
	and	a, #0x3F
	out	(0xA8), a
	ld	a, e
	add	a, #2
	rrca
	rrca
	and	a, #0x3F
	out	(0xAC), a
	in	a, (0xB5)
	inc	a
	jr	nz, 8$
	exx
	add	hl, de
	exx
5$:	ld	a, #1
	adc	a, #0
9$:	dec	a
	jr	nz, 9$
	ret
; a new page: the end of the segment? and the other row of the keyboard
6$:	ld	a, h
11$:	cp	a, #0x80
	jr	z, 13$
	and	a, #1
	add	a, a
	add	a, a
	add	a, #3
	ld	(_wv + 14), a
	out	(0xB5), a
	ret
13$:	ld	a, (_wv + 2)
	dec	a
	ld	(_wv + 2), a
	jr	z, 14$
	dec	a
	jr	nz, 15$
	ld	a, (_wv + 3)
	ld	(11$+1), a
15$:	inc	ix
	ld	a, 0 (ix)
	out	(0xB1), a
	ld	h, #0x40
	ret
8$:	dec	a
	ld	(_wv + 13), a
14$:	pop	af			; (the return address of 6$ or 7$)
	ld	(_wv + 4), hl
	ld	h, e
	ld	l, c
	ld	(_wv + 9), hl
	pop	af
	out	(0xB1), a
	ei
	pop	ix
	ret
  __endasm;
}
static void conv(u8 *in, u8 *out, u16 n) __naked {    /* n samples: the mean of four bytes. in is in the page 1, in the segment wv.st */
  (void)in; (void)out; (void)n;
  __asm
	pop	bc
	exx
	pop	de			; n
	exx
	push	bc
	push	ix
	push	hl
	pop	ix
	ld	hl, (_wv + 15)
	ld	a, l
	ld	(1$+2), a
	ld	a, h
	ld	(2$+2), a
	ld	hl, (_wv + 17)
	ld	a, l
	ld	(3$+2), a
	ld	a, h
	ld	(4$+2), a
	ld	a, (_wv + 19)
	ld	c, a
	di
	in	a, (0xB1)
	ld	(6$+1), a
	ld	a, (_wv + 9)
	out	(0xB1), a
1$:	ld	a, 0 (ix)
	xor	a, c
	ld	b, a
2$:	ld	a, 0 (ix)
	xor	a, c
	add	a, b
	rra
	ld	b, a
3$:	ld	a, 0 (ix)
	xor	a, c
	ld	l, a
4$:	ld	a, 0 (ix)
	xor	a, c
	add	a, l
	rra
	add	a, b
	rra
	cp	a, #254
	jr	c, 5$
	ld	a, #253
5$:	ld	(de), a
	inc	de
	push	bc
	ld	bc, (_wv + 20)
	add	ix, bc
	pop	bc
	exx
	dec	de
	ld	a, d
	or	a, e
	exx
	jr	nz, 1$
6$:	ld	a, #0
	out	(0xB1), a
	ei
	pop	ix
	ret
  __endasm;
}
void BANKED(snd_err)(cc *c, cc *f, u8 r) {      /* what play could not do */
  if (r == 1) errfs(c, f);
  else errs(c, f, r == 2 ? "not enough memory" : r == 3 ? "too big" : r == 5 ? "of a kind that can't be played" : "not a music I know");
}
static void clip(u8 s, u16 n) __naked { /* the first n bytes of the segment: at most 253 */
  (void)s; (void)n;
  __asm
	ld	c, a
	di
	in	a, (0xB1)
	push	af
	ld	a, c
	out	(0xB1), a
	ld	hl, #0x4000
1$:	ld	a, (hl)
	cp	a, #254
	jr	c, 2$
	ld	(hl), #253
2$:	inc	hl
	dec	de
	ld	a, d
	or	a, e
	jr	nz, 1$
	pop	af
	out	(0xB1), a
	ei
	ret
  __endasm;
}
extern u8 bankseg[], curbank;
__sfr __at (0xB2) P_B2;
static u8 fast(u8 s) {                  /* the video memory is slow: this bank changes places with the segment s. What is free then (slow() of vid.h) */
  u8 v = bankseg[curbank], *t; u16 a;
  if (v < 0xFC || s >= 0xFC) return s;
  t = xm(256); for (a = 0; a < 16384; a += 256) { far_rd(v, a, t, 256); far_wr(s, a, t, 256); } xf(t);
  bankseg[curbank] = P_B2 = s; return v;
}
static u16 w2(u8 *p) { return p[0] | (u16)p[1] << 8; }
static void quiet(void) __naked {
  __asm
	xor	a, a
	out	(0xA7), a
	out	(0xA8), a
	out	(0xAC), a
	ret
  __endasm;
}
static u8 rowk(void) __naked {          /* the row of the keyboard in which the key was */
  __asm
	di
	ld	a, (_wv + 14)
	out	(0xB5), a
	push	bc
	pop	bc
	in	a, (0xB5)
	ei
	ret
  __endasm;
}
/* 0 it is over (or the key for the next one), 1 file, 2 memory, 4 not known, 5 no such form, 16 stop, 17 the one before */
u8 BANKED(wav_play)(cc *f, u32 size) {
  i16 h = fs_open(f, 0), g; u8 *b = xm(1024), *o = 0, *segs = xm(MAXS), *tb = 0, ns = 0, r = 0, i, j, al = 1, bits, ch, k, s, first = 1, ts = 0;
  u32 left, t; u16 rate, n, m, off, have = 0, pos = 0;
  if (h < 0) { xf(b); xf(segs); return 1; }
  memset(&wv, 0, sizeof(wv)); wv.pred = 128;
  if (fs_read((u8)h, b, 64) < 44) { r = 4; goto end; }
  if (!memcmp(b, "EPA1", 4)) {
    wv.epa = 1; rate = w2(b + 4); left = size - 64; b[63] = 0;
    if (rate < 1000 || rate > 16000) { r = 4; goto end; }
    if (b[16]) { outs((char *)b + 16); nl(); }
    tb = xm(767); i = (u8)((u16)tb >> 8) + 1; wv.tab = i;      /* two pages */
    { i8 *p = (i8 *)((u16)i << 8), *q = p + 256;
      for (i = 0; i < 16; i++) for (j = 0; j < 16; j++) {
        n = ((u16)steps[i] * (2 * (j & 7) + 1) + 4) >> 3; k = n > 255 ? 255 : (u8)n; *p++ = j & 8 ? -k : k;
        g = i + adj[j & 7]; *q++ = (g < 0 ? 0 : g > 15 ? 15 : g) << 4;
      } }
    n = 235;
  } else {
    if (memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) { r = 4; goto end; }
    t = 12; ch = 0;
    for (;;) {                          /* the parts of the file */
      fs_seek((u8)h, t); if (fs_read((u8)h, b, 28) < 8) { r = 4; goto end; }
      left = w2(b + 4) | (u32)w2(b + 6) << 16;
      if (!memcmp(b, "data", 4)) break;
      if (!memcmp(b, "fmt ", 4)) {
        n = w2(b + 8); ch = b[10]; rate = w2(b + 12); if (w2(b + 14)) ch = 0;
        bits = b[22]; if (n != 1 && n != 0xFFFE || bits != 8 && bits != 16) ch = 0;
        if (!ch || ch > 2 || rate < 1000) { r = 5; goto end; }
      }
      t += left + 8 + (left & 1);
    }
    if (!ch) { r = 4; goto end; }
    t += 8; fs_seek((u8)h, t); if (left > size - t) left = size - t;
    al = bits == 16 ? ch * 2 : ch; k = 1; while (rate / k > 16000) k++;
    i = bits == 16; j = (k >> 1) * al;
    wv.o[0] = i; wv.o[1] = ch == 2 ? i + al / 2 : i; wv.o[2] = j + wv.o[0]; wv.o[3] = j + wv.o[1];
    wv.x = i ? 0x80 : 0; wv.inc = (u16)k * al; rate /= k;
    left -= left % wv.inc;
    if (wv.inc > 1) { o = xm(1024); ts = (u8)seg_get(); if (!ts) { r = 2; goto end; } }
    n = 187;
  }
  t = (u32)4000000 * 16 / rate;         /* the length of a sample, in 1/16 T */
  if ((u16)(t >> 4) < n + 16) t = (u32)(n + 16) << 4;
  t -= (u32)n << 4; wv.k = (u8)(t >> 8); wv.frac = (u16)t << 8;
  if (wv.k < 1) wv.k = 1;
  if (wv.epa) fs_seek((u8)h, 0), left += 64;
  while ((left || have) && !r) {                  /* a part: as much as the memory takes */
    if (tty(1)) { outs("reading ..."); con_flush(); }
    wv.start = first && wv.epa ? 0x4040 : 0x4000; first = 0; wv.n = 0; off = 0;
    for (i = 0; (left || have) && !r; i++) {
      if (i >= ns) {
        if (ns == MAXS) break;
        s = (u8)seg_get(); if (!s && ns < 2) s = seg_force();
        if (!s) { if (!ns) r = 2; break; }
        if (!ns) s = fast(s);
        segs[ns++] = s;
      }
      s = segs[i]; wv.n = i + 1;
      if (wv.epa) {
        fs_seg = s; g = fs_read((u8)h, (void *)0x4000, 16384); fs_seg = 0;
        if (g < 0) r = 1; if (g <= 0) { left = 0; if (!g) wv.n = i; break; }
        off = g; left = left > off ? left - off : 0; if (off < 16384) left = 0;
      } else {
        if (wv.inc == 1) {              /* as it is */
          fs_seg = s; g = fs_read((u8)h, (void *)0x4000, 16384); fs_seg = 0;
          if (g < 0) { r = 1; break; }
          off = g; if (off > left) off = (u16)left; left -= off; if ((u16)g < 16384) left = 0;
          if (off) clip(s, off);
        } else for (off = 0; off < 16384; ) {
          if (!have) {                  /* the next 16 KB of the file, in a segment of its own */
            if (!left) break;
            m = 16384 - 16384 % wv.inc; if (m > left) m = (u16)left;
            fs_seg = ts; g = fs_read((u8)h, (void *)0x4000, m); fs_seg = 0;
            if (g < 0) { r = 1; break; }
            if ((u16)g < m) left = 0; else left -= m;
            have = (u16)g / wv.inc; pos = 0x4000; if (!have) break;
          }
          n = 1024; if (n > have) n = have; if (n > 16384 - off) n = 16384 - off;
          wv.st = ts; conv((u8 *)pos, o, n); far_wr(s, off, o, n); off += n; have -= n; pos += n * wv.inc;
          con_brk(); if (intr) { r = 16; break; }
        }
        if (off & 255) { memset(b, 128, 256); far_wr(s, off, b, 256 - (off & 255)); }
        if (!off) wv.n = i;
      }
      if (intr) r = 16;
    }
    if (tty(1)) outs("\r            \r");
    if (r) break;
    if (!wv.n) break;
    con_flush(); wv.endh = 0x40 + (off + 255 >> 8); if (!off) wv.endh = 0x80;
    wv.list = segs; wv.key = 0;
    while (con_poll() >= 0) ; hal_sleep(2);
    wloop();
    quiet();
    if (wv.key) {
      k = ~wv.key; r = wv.row == 7 ? (k & 0x20 ? 17 : k & 4 ? 18 : 16) : 16;
      do { while (rowk() != 0xFF) ; hal_sleep(3); } while (rowk() != 0xFF);
      while (con_poll() >= 0) ;         /* (what they left behind is not for the shell) */
      con_brk();
    }
  }
end:
  fs_close((u8)h); if (ts) seg_put(ts); while (ns) seg_put(segs[--ns]);
  if (o) xf(o); if (tb) xf(tb); xf(b); xf(segs); intr = 0;
  return r;
}
#endif
