/* the screen: every output of the shell to the console ends here */
#include "sh.h"
#ifndef HOST
#include "hal.h"
u16 plain(cc *p, u16 max);
/* EXOS needs about 2 ms for a character, so the text is drawn straight into the video memory (fast = 1).
   The line parameter table of EXOS (segment FFh, 3910h: 16 bytes for a text line, the video address at +4) tells where
   the lines are; scrolling turns the addresses round, as EXOS does. If the table is not as expected: fast = 0, all through EXOS.
   FNT: a copy of the character set (9 * 128 bytes) behind the code of this bank (tools/link.py keeps the place free) */
#define FNT ((u8 *)0xBB80)
#define LPT 0x3914u
static u8 fast, cy, cx, ci, wrapped, nocur, noscr; static u16 la;       /* la: the address of the line cy */
u8 csi; static u16 cpar[2]; static u8 cpn;
extern u8 con_x;
extern u8 de;                           /* 1: the font, and so the keyboard, is a German one (getfont) */
extern u8 fok;                          /* FNT is filled (the bank may have been loaded again); + 2: # and the pound sign were exchanged since then, + 4: a part of the screen came back from before that */
/* n characters (one per byte) to the Nick address va; m: the colour bits. No line may cross a segment */
static void draw(u16 va, cc *s, u8 n, u8 m) __naked {
  (void)va; (void)s; (void)n; (void)m;
  __asm
	ld	(dsrc+1), de
	pop	de
	pop	bc
	push	de
	push	ix
	ld	a, b
	ld	(dmsk+1), a
	ld	a, c
	srl	a
	srl	a
	ld	(dcnt+1), a		; n / 4 rounds,
	ld	a, c
	neg
	and	#3
	jr	z, dl0			; the first one starts in the middle
	ld	b, a
	ld	a, (dcnt+1)
	inc	a
	ld	(dcnt+1), a
	xor	a
dlm:	add	a, #dl4-dl2
	djnz	dlm
dl0:	ld	(dent+1), a
	in	a, (0xB1)
	push	af
	ld	a, #0xBB
	ld	(dfh+1), a
	ld	c, #0x80		; the planes: 128 bytes each, BB80 is the first
	ld	b, #9
dl1:	push	bc
	push	hl
	ld	a, h
	rlca
	rlca
	or	#0xFC
	out	(0xB1), a
	res	7, h
	set	6, h
	ld	a, c
	ld	(dop1+1), a
	ld	(dop2+1), a
	ld	(dop3+1), a
	ld	(dop4+1), a
dcnt:	ld	a, #0
	.db	0xDD, 0x67		; ld ixh, a
dmsk:	ld	a, #0
	.db	0xDD, 0x6F		; ld ixl, a
	ld	c, l
	ld	b, h
dsrc:	ld	de, #0
dfh:	ld	h, #0
dent:	jr	dl2
dl2:	ld	a, (de)
	inc	de
dop1:	xor	#0x80
	ld	l, a
	ld	a, (hl)
	.db	0xDD, 0xB5		; or ixl
	ld	(bc), a
	inc	bc
dl4:	ld	a, (de)
	inc	de
dop2:	xor	#0x80
	ld	l, a
	ld	a, (hl)
	.db	0xDD, 0xB5
	ld	(bc), a
	inc	bc
	ld	a, (de)
	inc	de
dop3:	xor	#0x80
	ld	l, a
	ld	a, (hl)
	.db	0xDD, 0xB5
	ld	(bc), a
	inc	bc
	ld	a, (de)
	inc	de
dop4:	xor	#0x80
	ld	l, a
	ld	a, (hl)
	.db	0xDD, 0xB5
	ld	(bc), a
	inc	bc
	.db	0xDD, 0x25		; dec ixh
	jr	nz, dl2
	pop	hl
	ld	bc, #80
	add	hl, bc
	pop	bc
	ld	a, c
	xor	#0x80
	ld	c, a
	jr	nz, dl3
	ld	a, (dfh+1)		; (the odd planes start the next page)
	inc	a
	ld	(dfh+1), a
dl3:	djnz	dl1
	pop	af
	out	(0xB1), a
	pop	ix
	ret
_fok:	.db	0
_de:	.db	0
  __endasm;
}
/* the same for 8 characters or more, a third faster: SP reads them two at a time (interrupts are off for one row of points, below 1 ms).
   Four loops: with and without the colour bits (or ixl), and with bit 7 set for the planes at xx80h. One round is four pairs, the first one starts in the middle */
static void draw8(u16 va, cc *s, u8 n, u8 m) __naked {
  (void)va; (void)s; (void)n; (void)m;
  __asm
	ld	(d8s+1), de
	pop	de
	pop	bc
	push	de
	push	ix
	.db	0xDD, 0x68		; ld ixl, b
	in	a, (0xB1)
	push	af
	ld	a, h
	rlca
	rlca
	or	#0xFC
	out	(0xB1), a
	res	7, h
	set	6, h
	ld	(d8d+1), hl
	ld	a, c
	and	#1
	ld	(d8o+1), a
	srl	c			; pairs
	ld	a, c
	add	a, #3
	srl	a
	srl	a
	ld	(d8r+1), a
	xor	a
	sub	c
	and	#3
	ld	c, a			; so many are left out in the first round
	ld	a, b
	or	a
	ld	hl, #d8a
	ld	de, #(d8b - d8a - 6) / 4
	jr	z, 1$
	ld	hl, #d8c
	ld	de, #(d8e - d8c - 6) / 4
1$:	push	bc
	call	3$
	ld	(d8j+1), hl		; the planes at xx80h come first
	pop	bc
	ld	a, b
	or	a
	ld	hl, #d8b
	ld	de, #(d8c - d8b - 6) / 4
	jr	z, 2$
	ld	hl, #d8e
	ld	de, #(d8t - d8e - 6) / 4
2$:	call	3$
	ld	(d8n), hl
	ld	(d8q+1), sp
	ld	a, #0x80
	ld	(d8x+1), a
	ld	a, #0xBB
	ld	(d8f+1), a
	ld	a, #9
	ld	(d8k+1), a
	jr	d8p
3$:	inc	c			; HL + C * DE
4$:	dec	c
	ret	z
	add	hl, de
	jr	4$
d8p:	di
d8s:	ld	sp, #0
d8d:	ld	hl, #0
d8f:	ld	b, #0
d8r:	ld	a, #0
	.db	0xDD, 0x67		; ld ixh, a
d8j:	jp	0
d8a:
	pop	de
	ld	c, e
	set	7, c
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	ld	c, d
	set	7, c
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	set	7, c
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	ld	c, d
	set	7, c
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	set	7, c
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	ld	c, d
	set	7, c
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	set	7, c
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	ld	c, d
	set	7, c
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	.db	0xDD, 0x25
	jp	nz, d8a
	jp	d8t
d8b:
	pop	de
	ld	c, e
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	ld	c, d
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	ld	c, d
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	ld	c, d
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	ld	c, d
	ld	a, (bc)
	ld	(hl), a
	inc	hl
	.db	0xDD, 0x25
	jp	nz, d8b
	jp	d8t
d8c:
	pop	de
	ld	c, e
	set	7, c
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	ld	c, d
	set	7, c
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	set	7, c
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	ld	c, d
	set	7, c
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	set	7, c
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	ld	c, d
	set	7, c
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	set	7, c
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	ld	c, d
	set	7, c
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	.db	0xDD, 0x25
	jp	nz, d8c
	jp	d8t
d8e:
	pop	de
	ld	c, e
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	ld	c, d
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	ld	c, d
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	ld	c, d
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	pop	de
	ld	c, e
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	ld	c, d
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
	inc	hl
	.db	0xDD, 0x25
	jp	nz, d8e
	jp	d8t
d8t:
d8o:	ld	a, #0
	or	a
	jr	z, d8q
	pop	de
	ld	a, e
d8x:	xor	#0x80
	ld	c, a
	ld	a, (bc)
	.db	0xDD, 0xB5
	ld	(hl), a
d8q:	ld	sp, #0
	ei
d8k:	ld	a, #0
	dec	a
	jr	z, 5$
	ld	(d8k+1), a
	ld	hl, (d8d+1)
	ld	de, #80
	add	hl, de
	ld	(d8d+1), hl
	ld	hl, (d8j+1)
	ld	de, (d8n)
	ld	(d8n), hl
	ld	(d8j+1), de
	ld	hl, #d8x+1
	ld	a, (hl)
	xor	#0x80
	ld	(hl), a
	jp	nz, d8p
	ld	hl, #d8f+1		; (the odd planes start the next page)
	inc	(hl)
	jp	d8p
5$:	pop	af
	out	(0xB1), a
	pop	ix
	ret
d8n:	.dw	0
  __endasm;
}
/* zeros from va, inside a segment */
static void zero(u16 va, u16 n) __naked {
  (void)va; (void)n;
  __asm
	ld	b, d
	ld	c, e
	in	a, (0xB1)
	push	af
	ld	a, h
	rlca
	rlca
	or	#0xFC
	out	(0xB1), a
	res	7, h
	set	6, h
	ld	a, c			; n modulo 16 one by one, the rest with PUSH: three times as fast as LDIR
	and	#15
	jr	z, 3$
2$:	ld	(hl), #0
	inc	hl
	dec	a
	jr	nz, 2$
3$:	ld	a, #4
4$:	srl	b
	rr	c
	dec	a
	jr	nz, 4$
	ld	d, b
	ld	e, c
	ex	de, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, de			; the end; backwards from there
5$:	ld	a, b
	or	c
	jr	z, 1$
	ld	de, #8
	ld	a, b
	or	a
	jr	nz, 6$
	ld	a, c
	cp	e
	jr	nc, 6$
	ld	e, a
6$:	ld	a, c
	sub	e
	ld	c, a
	jr	nc, 7$
	dec	b
7$:	ld	a, e			; at most 8 rounds without interrupts
	ld	e, d
	di
	ld	(9$+1), sp
	ld	sp, hl
8$:	push	de
	push	de
	push	de
	push	de
	push	de
	push	de
	push	de
	push	de
	dec	a
	jr	nz, 8$
	ld	hl, #0
	add	hl, sp
9$:	ld	sp, #0
	ei
	jr	5$
1$:	pop	af
	out	(0xB1), a
	ret
  __endasm;
}
static void fill(u16 va, u16 n) {
  u16 k;
  while (n) { k = 0x4000 - (va & 0x3FFF); if (k > n) k = n; zero(va, k); va += k; n -= k; }
}
/* 22 lines of the screen <-> the segment s (for mc: drawing them again takes ten times longer); 0 = done */
void vcpy(u16 va, u16 n); extern u16 vco; extern u8 vcs, vcd;
static u16 lad(u8 y) { far_rd(0xFF, LPT + ((u16)y << 4), &la, 2); return la; }  /* the address of the line y */
/* 22 lines go into the segment s, or (1) back; +2: the lower ones, not the upper ones; +4: all but the first and the last; SAVL(y, n): only n lines from y on */
u8 BANKED(scr_sav)(u8 s, u16 back) {
  u8 y, m = (u8)back >> 3, o = back & 2 ? 2 : (back >> 2 & 1) + (back >> 8); u16 a, n, k;
  if (!m) m = 22;
  if (!fast) return 1;
  vcs = s; vcd = back & 1; vco = 0x8000; if (vcd && fok & 2) fok |= 4;
  for (y = 0; y < m; y++) {
    a = lad(y + o);
    for (n = 720; n; n -= k) { k = 0x4000 - (a & 0x3FFF); if (k > n) k = n; vcpy(a, k); a += k; vco += k; }
  }
  return 0;
}
/* the first line becomes the last one */
static void turn(void) __naked {
  __asm
	in	a, (0xB1)
	push	af
	ld	a, #0xFF
	out	(0xB1), a
	ld	hl, #0x7914
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	push	de
	ld	a, #23
1$:	ld	bc, #16
	add	hl, bc
	ld	d, (hl)
	dec	hl
	ld	e, (hl)
	ld	c, #0xF0
	dec	b
	add	hl, bc
	ld	(hl), e
	inc	hl
	ld	(hl), d
	ld	c, #16
	inc	b
	add	hl, bc
	dec	a
	jr	nz, 1$
	pop	de
	ld	(hl), d
	dec	hl
	ld	(hl), e
	pop	af
	out	(0xB1), a
	ret
  __endasm;
}
static void line(void) { lad(cy); }
/* the lines a..b of the screen move up by one (or down); the line that comes in is empty. Without fast: nothing moves (mcedit draws what it has to anyway) */
u8 BANKED(scr_roll)(u8 a, u8 b, u8 up) {        /* 1: nothing can be moved (that is all it says when a > b) */
  u16 x, y; u8 i = up ? a : b, e = up ? b : a;
  if (!fast) return 1;
  if (a > b) return 0;
#define LP(i) LPT + ((u16)(i) << 4)
  x = lad(i);
  for (; i != e; ) { u8 j = up ? i + 1 : i - 1; y = lad(j); far_wr(0xFF, LP(i), &y, 2); i = j; }
  far_wr(0xFF, LP(e), &x, 2); fill(x, 720); line(); return 0;
}
/* n characters at va become bold: every point gets a second one on its right (bits 6-1; 7 and 0 are the colour) */
static void bold(u16 va, u16 n) __naked {
  (void)va; (void)n;
  __asm
	ld	b, #9
	ld	c, e
	in	a, (0xB1)
	push	af
1$:	push	bc
	push	hl
	ld	a, h
	rlca
	rlca
	or	#0xFC
	out	(0xB1), a
	res	7, h
	set	6, h
	ld	b, c
2$:	ld	a, (hl)
	ld	d, a
	and	#0x7E
	rrca
	and	#0x7E
	or	d
	ld	(hl), a
	inc	hl
	djnz	2$
	pop	hl
	ld	de, #80
	add	hl, de
	pop	bc
	djnz	1$
	pop	af
	out	(0xB1), a
	ret
  __endasm;
}
static void c1(char c) { con_write(&c, 1); }
static void ctl(char b, char c, char d) {       /* an escape sequence for EXOS */
  char t[4]; t[0] = 27; t[1] = b; t[2] = c; t[3] = d;
  con_write(t, b == '=' ? 4 : b == 'I' ? 3 : 2);
}
static void go(u8 y, u8 x) { cy = y > 23 ? 23 : y; cx = x > 79 ? 79 : x; if (fast) line(); else ctl('=', cy + 33, cx + 33); }
static void ink(u8 n) { ci = n; if (!fast) ctl('I', n & 7, 0); }     /* + 40h: bold */
static void down(void) {
  if (cy < 23) { cy++; la = 0; line(); return; }
  if (noscr) return;
  turn(); line(); fill(la, 720);
}
static void hash(u8 p); static u8 pound(void);
static const char ab[] = "aeiooouuuAEIOOOUUU";
static void getfont(void) {
  char b[128]; u8 i;
  for (i = 0; i < 9; i++) { u8 *q = FNT + i * 128, k; far_rd(0xFF, 0x3480 + i * 128, b, 128); for (k = 0; k < 128; k++) *q++ = b[k] & 0x7E; }   /* (bits 0 and 7 are the colour) */
  for (i = 0; i < 18; i++) {            /* the accented letters of Hungarian take the place of the characters 0-17 (only in FNT) */
    static const u8 mark[9] = { 0, 0, 0, 0, 2, 4, 0, 2, 4 }, top[6] = { 0x0C, 0x18, 0x66, 0, 0x36, 0x6C }, cut[9] = { 0, 0, 0, 2, 3, 4, 6, 7, 7 };
    u8 *q = FNT + i, *f = FNT + (u8)ab[i], r, k = i > 8 ? 1 : 0;        /* (a capital loses two of its rows) */
    for (r = 0; r < 9; r++, q += 128) *q = r < 2 ? top[mark[i - (k ? 9 : 0)] + r] : f[(u16)(k ? cut[r] : r) << 7];
  }
  for (i = 0; i < 8; i++) {             /* 18-25: the frames of mcedit: | - and the corners */
    static const u8 fg[] = { 0x10, 0x10, 0, 0, 0, 0x1E, 0, 0x70, 0x10, 0x1E, 0x10, 0x70, 0x10, 0x1E, 0x10, 0x70 }; u8 *q = FNT + 18 + i, r;       /* above the middle, in it; below: the corners below have nothing */
    static const u8 dn[] = { 0x10, 0, 0x10, 0x10, 0, 0, 0x10, 0x10 };
    for (r = 0; r < 9; r++, q += 128) *q = r < 4 ? fg[i * 2] : r > 4 ? dn[i] : i == 1 ? 0x7E : i ? fg[i * 2 + 1] : 0x10;
  }
  de = FNT[128 + '@'] != 0x66;
  for (i = 0; i < 9; i++) {             /* on a German machine (BRD ROM) the font has umlauts and the like in the place of these: here they are what a shell needs; # is a pound sign on every machine (hash()) */
    static const u8 code[] = "@[\\]`{|}~", g[63] = {
    0x3C, 0x66, 0x6E, 0x6E, 0x6E, 0x60, 0x3E,
    0x7E, 0x70, 0x70, 0x70, 0x70, 0x70, 0x7E,
    0x00, 0x60, 0x30, 0x18, 0x0C, 0x06, 0x00,
    0x7E, 0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x7E,
    0x38, 0x18, 0x30, 0x00, 0x00, 0x00, 0x00,
    0x0C, 0x18, 0x18, 0x30, 0x18, 0x18, 0x0C,
    0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18,
    0x30, 0x18, 0x18, 0x0C, 0x18, 0x18, 0x30,
    0x06, 0x3C, 0x60, 0x00, 0x00, 0x00, 0x00 };
    u8 *q = FNT + code[i], r; cc *f = (cc *)g + i * 7;
    if (FNT[1024 + '|'] && i && i < 8) continue;        /* (mc has its lines in the place of these now) */
    for (r = 0; r < 9; r++, q += 128) *q = r < 7 ? *f++ : 0;
  }
  fok = 1; hash(pound());
}
/* POUND=1: the character 23h looks as in the ROM, a pound sign; else it is a #. CTRL+3 changes it (con_key) */
static const u8 hg[18] = { 0x36, 0x36, 0x7E, 0x36, 0x7E, 0x36, 0x36, 0, 0, 0x1C, 0x36, 0x30, 0x78, 0x30, 0x30, 0x7E, 0, 0 };
static u8 pound(void) { return *vgets("POUND") == '1' ? 9 : 0; }
static void hash(u8 p) { u8 i, *q = FNT + '#'; cc *g = (cc *)hg + p; for (i = 0; i < 9; i++, q += 128) *q = *g++; }
static void vr(u16 a, u8 *b) { far_rd(0xFC | a >> 14, a & 0x3FFF, b, 1); }
static void vw(u16 a, u8 *b) { far_wr(0xFC | a >> 14, a & 0x3FFF, b, 1); }
/* the character at a: 0 if it is the sign g; w: becomes that; bit 1: bold */
static u8 sign(u16 a, u8 g, u8 w) {
  cc *q = (cc *)hg + g; u8 i, b, t;
  for (i = 0; i < 9; i++, a += 80) {
    t = *q++; if (w & 2) t |= t >> 1; t &= 0x7E;
    vr(a, &b);
    if (w & 1) { b = b & 0x81 | t; vw(a, &b); } else if ((b & 0x7E) != t) return 1;
  }
  return 0;
}
/* those that are on the screen already */
static void hswap(u8 p) {
  u8 y, x, k; u16 a;
  for (y = 0; y < 24; y++) for (a = lad(y), x = 80; x; x--, a++) for (k = 0; k < 4; k += 2) if (!sign(a, 9 - p, k)) { sign(a, p, k | 1); break; }
  line();
}
/* before a key is waited for: POUND may have changed */
static void hsync(void) {
  u8 p;
  if (!fast || !fok) return;
  p = pound(); if (FNT['#'] == hg[p] && !(fok & 4)) return;
  hash(p); fok = 3; hswap(p);
}
void BANKED(fontc)(u8 c, u8 *b) { u8 i, *q = FNT + c; if (!fok) getfont(); for (i = 0; i < 9; i++, q += 128) *b++ = *q; }     /* the 9 rows of a character; b: not in a bank */
i16 BANKED(pkey)(i16 c) { if (!fok) getfont(); return !de ? c : c == 'y' ? 'z' : c == 'z' ? 'y' : c; }     /* the key by its place: on a German keyboard Y and Z are the other way round */
static void run(cc *s, u8 n) {          /* printable characters */
  u8 k, m; u16 a;
  if (!fast) { con_write(s, n); a = cx + n; while (a >= 80) { a -= 80; if (cy < 23) cy++; } cx = (u8)a; wrapped = !cx; return; }
  if (!fok) getfont();
  m = ci >> 1 & 3; m = (m & 1) << 7 | m >> 1;
  while (n) {
    k = 80 - cx; if (k > n) k = n;
    n -= k; a = la + cx; cx += k;
    if ((a ^ (a + 640 + k)) & 0xC000) while (k--) { draw(a, s++, 1, m); if (ci & 0x40) bold(a, 1); a++; } else { if (k > 7) draw8(a, s, k, m); else draw(a, s, k, m); if (ci & 0x40) bold(a, k); s += k; }
    wrapped = 0;
    if (cx == 80) { cx = 0; wrapped = 1; down(); }
  }
}
/* 80h-99h (accented letters, frames) become 0-19h, where FNT has them, up to a sign that cannot be drawn; how many signs */
static u8 frm(char *p, u16 n) __naked {
  (void)p; (void)n;
  __asm
	ld	b, e
	ld	c, e
1$:	ld	a, (hl)
	cp	#32
	jr	c, 3$
	cp	#128
	jr	c, 2$
	cp	#154
	jr	nc, 3$
	and	#31
	ld	(hl), a
2$:	inc	hl
	djnz	1$
3$:	ld	a, c
	sub	b
	ret
  __endasm;
}
static void unf(char *p, u16 n) __naked {       /* and back */
  (void)p; (void)n;
  __asm
	ld	b, e
1$:	ld	a, (hl)
	cp	#32
	jr	nc, 2$
	or	#128
	ld	(hl), a
2$:	inc	hl
	djnz	1$
	ret
  __endasm;
}
static void acc(u8 g) { char c = fast ? g : g > 17 ? "|-++++++"[g - 18] : ab[g]; run(&c, 1); }        /* an accented letter */
static void eol(void) { u8 i; u16 a = la + cx; if (!fast) { c1(25); return; } if (!cx) { fill(a, 720); return; } for (i = 0; i < 9; i++, a += 80) fill(a, 80 - cx); }
static void cls(void) {
  u16 a, m = 0xFFFF; u8 i;
  wrapped = 0; cy = cx = 0;
  if (!fast) { c1(26); return; }
  for (i = 0; i < 24; i++) { cy = i; line(); if (la < m) m = la; }
  fill(m, 17280); cy = 0; line();
}
/* the codes of EXOS, for mc and edit: ESC = y x, ESC I ink, ESC C 8 colours, ESC K character 9 bytes, ESC s S o O, ^Y, ^Z */
void BANKED(scr_put)(char *p, u8 n) {
  char *e = p + n; u8 k;
  while (p < e) {
    if (*p == 27) {
      switch (p[1]) {
      case '=': go(p[2] - 33, p[3] - 33); p += 4; break;
      case 'I': ink(p[2]); p += 3; break;
      case 'C': con_write(p, 10); p += 10; break;
      case 'K': con_write(p, 12); p += 12; fok = 0; break;
      case 's': case 'S': noscr = p[1] == 's'; goto two;
      case 'o': case 'O': nocur = p[1] == 'o';
      two: if (!fast) con_write(p, 2);
      default: p += 2;
      }
    }
    else if (*p == 25) { eol(); p++; }
    else if (*p == 26) { cls(); p++; }
    else {
      k = fast ? frm(p, e - p) : (u8)plain(p, e - p);
      if (!k) { if ((u8)*p >= 128 && (u8)*p < 154) { acc(*p++ & 31); continue; } *p = '?'; k = 1; }
      run(p, k); if (fast) unf(p, k); p += k;
    }
  }
}
static void csi_(char c) {              /* a part of the ANSI escape sequences */
  u8 a, b, i;
  if (csi == 1) {
    if (c == '[') { csi = 2; cpar[0] = cpar[1] = 0; cpn = 0; } else csi = 0;
    return;
  }
  if (isdg(c)) { cpar[cpn] = cpar[cpn] * 10 + (c - '0'); return; }
  a = (u8)cpar[0]; b = (u8)cpar[1];
  if (c == ';' || c == 'm') {
    if (c == ';' && !cpn) { cpn = 1; return; }
    csi = c == 'm' ? 0 : 2;
    for (i = 0; i <= cpn; i++) {
      a = (u8)cpar[i];
      if (a == 0 || a == 37 || a == 39) ink(1);
      else if (a == 32) ink(3);
      else if (a == 34 || a == 36) ink(5);
      else if (a == 31 || a == 33 || a == 35 || a == 7) ink(7);
    }
    cpar[1] = 0;
    return;
  }
  csi = wrapped = 0;
  i = a ? a : 1;
  switch (c) {
  case 'J': cls(); break;
  case 'K': eol(); break;
  case 'H': go(i - 1, b ? b - 1 : 0); break;
  case 'A': go(cy > i ? cy - i : 0, cx); break;
  case 'B': go(cy + i, cx); break;
  case 'C': go(cy, cx + i); break;
  case 'D': go(cy, cx > i ? cx - i : 0); break;
  }
}
void BANKED(scr_out)(char *p, u8 n) {   /* the text of the commands */
  static u8 ul; static const u8 ac[] = { 0xA1, 0xA9, 0xAD, 0xB3, 0xB6, 0x91, 0xBA, 0xBC, 0xB1 };
  char *e = p + n; char c; u8 k, i;
  while (p < e) {
    if (!csi && !ul && (k = plain(p, e - p)) != 0) { run(p, k); p += k; continue; }
    c = *p++;
    if (ul) {                           /* UTF-8: the second byte */
      k = c; i = ul; ul = 0;
      if (i == 0xE2) { ul = 1; continue; }
      if (i == 1) { c = k > 0x97 && k < 0xA0 ? '"' : '-'; run(&c, 1); continue; }
      if (i == 0xC3) { if (!(k & 32)) { k |= 32; i = 9; } else i = 0; } else if (!(k & 1)) { k++; i = 9; } else i = 0;
      { u8 j; for (j = 0; j < 9; j++) if (ac[j] == k) break; if (j < 9) { acc(i + j); continue; } }
      c = '?'; run(&c, 1); continue;
    }
    if ((u8)c == 0xC3 || (u8)c == 0xC5 || (u8)c == 0xE2) { ul = c; continue; }
    if (csi) { csi_(c); continue; }
    switch (c) {
    case 27: csi = 1; continue;
    case '\n':
      if (!wrapped) { cx = 0; if (fast) down(); else { c1(13); c1(10); if (cy < 23) cy++; } }
      wrapped = 0; continue;
    case '\r': if (!wrapped) go(cy, 0); continue;
    case '\t': k = 8 - (cx & 7); p--; *p = ' '; while (k--) run(p, 1); p++; continue;
    case 8: if (cx) go(cy, cx - 1); continue;
    case 12: cls(); continue;
    }
    c &= 127; if (c >= 32) run(&c, 1);  /* (there are only 128 characters) */
  }
  con_x = cx;
}
/* the cursor: the character in inverse green, only while we wait for a key */
void saver(cc *v); static void cur(u8 on);
/* ---- the external joysticks, as keys: the directions are the arrows (they repeat), the button is ENTER when it is let go; button + up, down:
   a page (SHIFT+up, down), left ESC, right TAB; the button held down: the menu (SHIFT+F1); the second and the third button ESC and TAB. JOY=0 turns it off.
   Here because this bank is always loaded when somebody waits for a key; what it remembers is in the core (crt.s) */
extern u8 jst, jn, jmn; extern u16 jfr;  /* jst: right left down up, 3 buttons (1 = pressed), 80h: the button was part of a pair */
/* v goes to port B5 (its low 4 bits: a row); the joystick lines of the row, 0 = pressed */
static u8 jrow(u8 v) __naked {
  (void)v;
  __asm
	di
	out	(0xB5), a
	in	a, (0xB6)
	ei
	ret
  __endasm;
}
static u8 krow(u8 v) __naked {          /* the keys of the row, 0 = pressed */
  (void)v;
  __asm
	di
	out	(0xB5), a
	in	a, (0xB5)
	ei
	ret
  __endasm;
}
static u8 jdir(u8 m) { return m & 8 ? 0xB0 : m & 4 ? 0xB4 : m & 2 ? 0xB8 : m & 1 ? 0xBC : 0; }
static u8 joy(void) {                   /* once in a frame; the key or 0 */
  u8 b5, r, m = 0, x, o = jst, d;
  far_rd(0xFF, 0x3FFF, &b5, 1);         /* what EXOS keeps on the port */
  for (r = 0; r < 10; r++) { x = ~jrow((b5 & 0xF0) | r); d = r < 5 ? r : r - 5; if (!d) m |= (x & 7) << 4; else if (x & 1) m |= 1 << (d - 1); }
  jrow(b5);
  if ((m & 3) == 3 || (m & 12) == 12) m = 0;      /* no joystick does that: a mouse */
  if (m && !o && *vgets("JOY") == '0') m = 0;
  d = jdir(m);
  if (m && o & 0x80) m |= 0x80;         /* the rest of a pair, till everything is let go */
  jst = m;
  if (m & 0x10) {                       /* the button is down */
    if (!(o & 0x10)) { jn = 0; return 0; }
    if (m & ~o & 15) { jst = m | 0x80; jn = 0; }
    else if (m & 0x80) { if (!(m & 12) || ++jn < 20) return 0; jn = 15; }
    else { if (++jn < 40) return 0; jst = m | 0x80; return 0xF9; }
    return m & 8 ? 0xB1 : m & 4 ? 0xB5 : m & 2 ? 27 : 9;
  }
  if ((m | o) & 0x80) return 0;
  if (o & 0x10) { jn = 0; return 13; }
  if (m & ~o & 0x20) return 27;
  if (m & ~o & 0x40) return 9;
  if (d != jdir(o)) { jn = 0; return d; }
  if (d && ++jn == 18) { jn = 16; return d; }
  return 0;
}
u8 BANKED(scr_cur)(u8 on) {             /* 0, 1: the cursor; 2: a frame of waiting for a key, 3: only a look at the joystick: the key or 0; 4: is it CTRL+3 */
  cc *v; i16 n; u8 b, k;
  if (on == 4) {                        /* 3 was pressed: with CTRL it changes # and the pound sign */
    far_rd(0xFF, 0x3FFF, &b, 1); k = krow((b & 0xF0) | 1); jrow(b); if (k & 0x80) return 0;
    cur(0); var_set("POUND", pound() ? "0" : "1"); return 1;
  }
  if (on > 1) {
    if (on == 2 && ++jfr == 3000) {     /* SAVER = after so many minutes the screen saver comes */
      jfr = 0; jmn++; v = vgets("SAVER"); n = (i16)atol_(v);
      if (n > 0 && jmn >= n) { cur(0); saver(v); cur(1); jmn = 0; }
    }
    return joy();
  }
  if (on) { jfr = 0; jmn = 0; hsync(); }
  cur(on); return 0;
}
static void cur(u8 on) {
  static u8 sv[9]; u8 i, b; u16 a = la + cx;
  if (!fast || nocur) return;
  for (i = 0; i < 9; i++, a += 80) {
    if (on) { vr(a, sv + i); b = ~sv[i] & 0x7E | 0x80; } else b = sv[i];
    vw(a, &b);
  }
}
/* EXOS has its own table of the lines (behind its bitmap and its 24 * 80 characters: 24 words, the place of the line in the characters)
   and its cursor (line, column from 1); both are made right before EXOS prints something. w: 0 at the start, 1 before, 2 after that */
u16 vb;                          /* the Nick address of the bitmap */
#define TAB (vb + 19200)
#define CUR (vb + 19317)
static void wr2(u16 a, u16 v) { far_wr(0xFC | a >> 14, a & 0x3FFF, &v, 2); }
static u16 rd2(u16 a) { u16 v; far_rd(0xFC | a >> 14, a & 0x3FFF, &v, 2); return v; }
void BANKED(scr_sync)(u8 w) {
  u8 i, r[4];
  if (!fast && w) { if (w == 2) goto pos; return; }
  if (w == 1) {
    { u8 y = cy; for (i = 0; i < 24; i++) { cy = i; line(); wr2(TAB + i * 2, (la - vb) / 9); } cy = y; }
    line(); wr2(CUR, cy + 1 | (cx + 1) << 8); ctl('=', cy + 33, cx + 33); ctl('I', ci, 0);
    return;
  }
  if (w == 2) {
    pos: con_getpos(&cy, &cx); if (cx > 79) cx = 0;
    con_x = cx; wrapped = 0; if (fast) line();
    return;
  }
  cy = cx = fok = 0; ci = 1; fast = 1;
  fr.a = 41; fr.bc = 0x0301; exos(11); vb = fr.bc;
  for (i = 0; i < 24; i++) {
    far_rd(0xFF, LPT - 4 + ((u16)i << 4), r, 4); cy = i; line(); la -= vb;
    if (r[0] != 0xF7 || la >= 17280u || la % 720 || rd2(TAB + i * 2) != la / 9) fast = 0;
  }
  cy = 0; line();
  if (rd2(CUR) != 0x0101) fast = 0;
  if (fast) ctl('o', 0, 0);
}
#endif
