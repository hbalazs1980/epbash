/* play: .ay, the music with its own player program. It runs on our Z80 in four segments of its own; every OUT (C),r of it that
   can be reached is replaced by RST 8 and the number of the register, and our code in its page 0 keeps what goes to the AY */
#include "sh.h"
#include "mus.h"
#ifdef HOST
u8 BANKED(ay_open)(u32 size, char *t) { (void)size; (void)t; return 5; }
u8 BANKED(ay_tick)(u8 *r) { (void)r; return 1; }
#else
#include "hal.h"
#define NQ 400
typedef struct {
  u8 seg[4]; u16 svsp; u8 sv0, sv1, sv3;      /* (the places of these are known to aycall) */
  u16 len, n;
  u16 ca; u8 *cb; u16 *q, nq; u8 np;       /* while it is opened: a line of its memory (heap: far_rd uses the page of this bank); the places to look at; the OUTs that were found */
} Ay;
static __at (0xBF80) Ay ay;             /* at the end of the bank (link.py knows it) */
/* this goes to its address 100h. The data: 0 where to go, 2 SP, 4 its segment for the page 2, 5 ours, 6 the registers, 8 the AY (14), 22 R13 was
   written, 23 1: count the interrupts, 24 how many, 25 the enabled interrupts, 26 the chosen register, 27 HL, 29 the return address, 31 given up */
#define ST(l) #l - _stub + 0x100
static void stub(void) __naked {
  __asm
	.ds	32
	ld	a, (0x104)
	out	(0xB2), a
	ld	sp, (0x102)
	ld	hl, #21$ - _stub + 0x100
	push	hl
	ld	hl, (0x100)
	push	hl
	exx
	ld	hl, (0x106)
	ld	b, h
	ld	c, l
	ld	d, h
	ld	e, l
	push	hl
	pop	ix
	push	hl
	pop	iy
	push	hl
	pop	af
	ex	af, af'
	exx
	ld	hl, (0x106)
	ld	b, h
	ld	c, l
	ld	d, h
	ld	e, l
	push	hl
	pop	af
	im	1
	ei
	ret
21$:	di
	ld	a, (0x105)
	out	(0xB2), a
	jp	_ayback
; the interrupt
22$:	push	af
	ld	a, (0x117)
	or	a
	jr	z, 23$
	ld	a, (0x119)
	or	a, #0xAA
	out	(0xB4), a
	ld	a, (0x118)
	inc	a
	ld	(0x118), a
	cp	a, #250
	jr	nc, 24$
	pop	af
	ei
	ret
23$:	pop	af			; it stays asked for: the EXOS gets it after the call
	ret
24$:	ld	a, #1
	ld	(0x11F), a
	jr	21$
; RST 8: OUT (C),r
25$:	ld	(0x11B), hl
	pop	hl
	push	af
	ld	a, (hl)
	inc	hl
	ld	(0x11D), hl
	ld	hl, (0x11B)
	and	a, #0x38
	cp	a, #0x38
	jr	nz, 26$
	pop	af
	push	af
	ld	l, a
	jr	35$
26$:	cp	a, #0x28
	jr	z, 35$
	jr	c, 27$
	ld	l, #0
	jr	35$
27$:	cp	a, #0x18
	jr	nz, 28$
	ld	l, e
	jr	35$
28$:	jr	c, 29$
	ld	l, h
	jr	35$
29$:	cp	a, #0x08
	jr	nz, 30$
	ld	l, c
	jr	35$
30$:	ld	l, d
	jr	nc, 35$
	ld	l, b
35$:	bit	7, b
	jr	z, 39$
	bit	1, c
	jr	nz, 39$
	ld	a, l
	bit	6, b
	jr	z, 36$
	ld	(0x11A), a
	jr	39$
36$:	ld	hl, #0x11A
	ld	h, (hl)
	ex	af, af'
	push	af
	ld	a, h
	cp	a, #14
	jr	nc, 38$
	cp	a, #13
	jr	nz, 37$
	ld	(0x116), a
37$:	add	a, #8
	ld	l, a
	ld	h, #1
	pop	af
	ex	af, af'
	ld	(hl), a
	jr	39$
38$:	pop	af
	ex	af, af'
39$:	pop	af
	ld	hl, (0x11D)
	push	hl
	ld	hl, (0x11B)
	ret
40$:	.dw	22$ - _stub + 0x100
	.dw	25$ - _stub + 0x100
_stubend::
  __endasm;
}
extern const u8 stubend[];
static void aycall(void) __naked {
  __asm
	push	ix
	push	iy
	ld	(_ay + 4), sp
	di
	in	a, (0xB0)
	ld	(_ay + 6), a
	in	a, (0xB1)
	ld	(_ay + 7), a
	in	a, (0xB3)
	ld	(_ay + 8), a
	ld	a, (_ay + 1)
	out	(0xB1), a
	ld	a, (_ay + 3)
	out	(0xB3), a
	ld	a, (_ay)
	out	(0xB0), a
	in	a, (0xB2)
	ld	(0x105), a
	jp	0x120
_ayback:
	im	1
	ld	a, (_ay + 6)
	out	(0xB0), a
	ld	a, (_ay + 7)
	out	(0xB1), a
	ld	a, (_ay + 8)
	out	(0xB3), a
	ld	sp, (_ay + 4)
	pop	iy
	pop	ix
	ei
	ret
  __endasm;
}
static u8 fb(u16 a) { u8 b; far_rd(mx_seg(a >> 14), a & 0x3FFF, &b, 1); return b; }      /* the file */
static u16 fw(u16 a) { return (u16)fb(a) << 8 | fb(a + 1); }
static u16 rel(u16 a) { return a + fw(a); }
static void s0(u8 o, u16 v, u8 n) { far_wr(ay.seg[0], 0x100 + o, &v, n); }
static u8 mb(u16 a) {
  if ((a & 0xFFE0) != ay.ca) { ay.ca = a & 0xFFE0; far_rd(ay.seg[a >> 14], ay.ca & 0x3FFF, ay.cb, 32); }
  return ay.cb[a & 31];
}
static void mput(u16 a, u8 v) { far_wr(ay.seg[a >> 14], a & 0x3FFF, &v, 1); ay.ca = 1; }
static u8 known(u16 a) { u16 i, *p = ay.q; for (i = ay.nq; i; i--) if (*p++ == a) return 1; return 0; }
static void addq(u16 a) { if (ay.nq < NQ && !known(a)) ay.q[ay.nq++] = a; }
static u8 oplen(u8 o) {                 /* an instruction without prefix */
  u8 k = o & 7;
  if (o < 0x40) {
    if ((o & 15) == 1 || o == 0x22 || o == 0x2A || o == 0x32 || o == 0x3A) return 3;
    return k == 6 || o >= 0x10 && !k ? 2 : 1;
  }
  if (o < 0xC0) return 1;
  if (o == 0xC3 || o == 0xCD || k == 2 || k == 4) return 3;
  return k == 6 || o == 0xD3 || o == 0xDB || o == 0xCB || o == 0xCF ? 2 : 1;    /* (CF is ours already) */
}
static void trace(u16 a) {              /* follows the program from a on */
  u8 o, n, f = 1; u16 t;
  for (;; f = 0) {
    if (!f && known(a)) return;
    if (a < 0x200) return;
    o = mb(a);
    if (o == 0xED) {
      n = mb(a + 1);
      if ((n & 0xC7) == 0x41) { mput(a, 0xCF); ay.np = 1; }
      else if (n == 0x45 || n == 0x4D) return;
      a += (n & 0xC7) == 0x43 ? 4 : 2; continue;
    }
    if (o == 0xDD || o == 0xFD) {
      n = mb(a + 1);
      if (n == 0xE9) return;
      if (n == 0x36 || n == 0xCB) a += 4;
      else a += oplen(n) + ((n & 0xC7) == 0x46 && n != 0x76 || n >= 0x70 && n < 0x78 && n != 0x76 || n == 0x34 || n == 0x35 || (n & 0xC7) == 0x86 ? 2 : 1);
      continue;
    }
    n = oplen(o);
    if (o < 0x40 && o >= 0x10 && !(o & 7)) {          /* JR, DJNZ */
      t = a + 2 + (i8)mb(a + 1);
      addq(t); if (o == 0x18) return;
    } else if (n == 3 && o >= 0xC0) {
      t = mb(a + 1) | (u16)mb(a + 2) << 8;
      addq(t); if (o == 0xC3) return;
    } else if (o == 0xC9 || o == 0xE9) return;
    else if (o == 0xD3) { mput(a, 0); mput(a + 1, 0); }       /* OUT (n),A: the beeper, the border */
    a += n;
  }
}
static void traces(u16 a) { u16 i; ay.nq = 0; addq(a); for (i = 0; i < ay.nq; i++) trace(ay.q[i]); }
static void txt_(u16 a, char *t) { u8 i = 0, c; while (i < 32 && (c = fb(a++)) != 0) t[i++] = c < 32 || c > 126 ? ' ' : c; t[i] = 0; }
u8 BANKED(ay_open)(u32 size, char *t) {
  u16 s, d, a, l, o, pt, init, play; u8 i, *b, k, bad = 0; u8 v[8];
  if (size < 60) return 4;
  hal_meminfo(v); if (v[5] < 16) return 2;     /* (under 256 KB) */
  for (i = 0; i < 4; i++) { v[i] = mx_seg(4 + i); if (!v[i]) return 2; }
  memcpy(ay.seg, v, 4);
  s = rel(18) + fb(17) * 4;             /* the song which is the first */
  txt_(rel(12), t + 34); txt_(rel(s), t); d = rel(s + 2);
  ay.len = fw(d + 4); if (!ay.len) ay.len = 9000; ay.n = 0;
  pt = rel(d + 10); a = rel(d + 12);
  init = fw(pt + 2); play = fw(pt + 4); if (!init) init = fw(a);
  if (!play || !fw(a)) return 5;
  b = xm(256); ay.q = xm(NQ * 2); ay.cb = xm(32);
  for (i = 0; i < 4; i++) for (s = 0; s < 16384; s += 256) { if (!s || s == 256) memset(b, i ? 0 : s ? 255 : 0xC9, 256); far_wr(ay.seg[i], s, b, 256); }
  for (; (s = fw(a)) != 0; a += 6) {    /* the blocks of the memory */
    l = fw(a + 2); o = rel(a + 4);
    if (s < 0x200) { bad = 5; break; }
    if (l > 0 - s) l = 0 - s;
    if (o >= (u16)size) continue;
    if (l > (u16)size - o) l = (u16)size - o;
    while (l) {
      d = 256; if (d > l) d = l;
      if (d > 16384 - (o & 0x3FFF)) d = 16384 - (o & 0x3FFF);
      if (d > 16384 - (s & 0x3FFF)) d = 16384 - (s & 0x3FFF);
      far_rd(mx_seg(o >> 14), o & 0x3FFF, b, d); far_wr(ay.seg[s >> 14], s & 0x3FFF, b, d);
      o += d; s += d; l -= d;
    }
  }
  if (!bad) {
    k = (u8)((u16)stubend - (u16)stub);
    memcpy(b, (u8 *)stub, k); far_wr(ay.seg[0], 0x100, b, k);
    memcpy(v, b + k - 4, 4);
    b[0] = 0xC3; b[1] = v[2]; b[2] = v[3]; far_wr(ay.seg[0], 8, b, 3); b[1] = v[0]; b[2] = v[1]; far_wr(ay.seg[0], 0x38, b, 3);
    memset(b, 0, 32); b[7 + 8] = 0x3F; far_wr(ay.seg[0], 0x100, b, 32);
    d = rel(s = rel(18) + fb(17) * 4 + 2);
    s0(4, ay.seg[2], 1); s0(6, (u16)fb(d + 8) << 8 | fb(d + 9), 2); s = fw(pt); s0(2, s, 2);
    s0(25, hal_exosvar(0, 0, 0) & 0x55, 1); s0(23, 1, 1);
    ay.ca = 1; ay.np = 0;
    traces(init); traces(play);
    s0(0, init, 2); aycall();
    far_rd(ay.seg[0], 0x11F, &k, 1); if (k) bad = 5;
    ay.ca = 1; traces(play);            /* (what the program has made itself) */
    s0(0, play, 2);
    for (i = 0; i < 2 && !bad; i++) { aycall(); far_rd(ay.seg[0], 0x11F, &k, 1); if (k) bad = 5; }
    s0(23, 0, 1); if (!ay.np) bad = 5;
  }
  xf(ay.q); xf(ay.cb); xf(b);
  return bad;
}
u8 BANKED(ay_tick)(u8 *r) {
  aycall();
  far_rd(ay.seg[0], 0x108, r, 15);
  s0(22, 0, 1);
  r[1] &= 15; r[3] &= 15; r[5] &= 15; r[6] &= 31; r[8] &= 31; r[9] &= 31; r[10] &= 31;
  if (++ay.n >= ay.len) { ay.n = 0; return 1; }
  return 0;
}
#endif
