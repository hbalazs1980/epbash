/* the fast picture (used by mc) */
#include "sh.h"
#ifndef HOST
#include "hal.h"
u16 plain(cc *p, u16 max);
/* The fast picture: EXOS needs about 2 ms for a character, so the text is drawn straight into the video memory.
   ra: the Nick addresses of the screen lines (scrolling mixes them).
   FNT: a copy of the character set (9 * 128 bytes) behind the code of this bank (tools/link.py keeps the place free) */
#define FNT ((u8 *)0xBB80)
static u16 *ra; static u8 fast, cy, cx, ci;    /* fast = 0: the slow way through EXOS */
extern u8 fok;                          /* FNT is filled (the bank may have been loaded again) */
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
  __endasm;
}
static void vrun(cc *s, u8 n) {
  u16 a = ra[cy] + cx; u8 m = ci >> 1; m = (m & 1) << 7 | m >> 1;
  cx += n;
  if ((a ^ (a + 640 + n)) & 0xC000) while (n--) draw(a++, s++, 1, m); else draw(a, s, n, m);
}
static void getfont(void) {
  char b[128]; u8 i;
  for (i = 0; i < 9; i++) { u8 *q = FNT + i * 128, k; far_rd(0xFF, 0x3480 + i * 128, b, 128); for (k = 0; k < 128; k++) *q++ = b[k] & 0x7E; }   /* (bits 0 and 7 are the colour) */
  fok = 1;
}
/* text with ESC = y x, ESC I ink, Ctrl-Y (the rest of the line is cleared) */
void BANKED(scr_put)(char *p, u8 n) {
  char *e = p + n;
  if (!fast) { con_write(p, n); return; }
  if (!fok) getfont();
  while (p < e) {
    if (*p == 27) { if (p[1] == '=') { cy = p[2] - 33; cx = p[3] - 33; p += 4; } else { ci = p[2]; p += 3; } }
    else if (*p == 25) { n = cx; while (cx < 80) vrun("                ", cx > 64 ? 80 - cx : 16); cx = n; p++; }
    else { n = plain(p, e - p); if (!n) { *p = '?'; n = 1; } { char *q = p; u8 i = n; do *q++ &= 127; while (--i); } vrun(p, n); p += n; }
  }
}
/* 0: back to EXOS. Else: where are the 24 lines (t)? A letter goes to every line through EXOS and is looked for in the memory */
void BANKED(scr_find)(u16 *t) {
  u8 i, j, k, n, f = 0; char l[80]; u16 b, v; char m[5];
  fast = 0; ci = 1; if (!t) return;
  m[0] = 27; m[1] = '='; m[3] = 33;
  for (i = 0; i < 24; i++) { m[2] = i + 33; m[4] = 'A' + i; con_write(m, 5); }
  getfont(); fr.a = 41; fr.bc = 0x0301; exos(11); b = fr.bc;
  for (j = i = 0; j < 24; j++, b += 720) {
    for (k = 0, v = b; k < 9; k++, v += 80) far_rd(0xFC | v >> 14, v & 0x3FFF, l + k, 1);
    for (n = 0; n < 24; n++) {          /* (mostly the line after the last one) */
      for (k = 0; k < 9; k++) if (l[k] != (char)FNT[k * 128 + 'A' + i]) break;
      if (k == 9) { t[i] = b; f++; }
      if (++i == 24) i = 0;
      if (k == 9) break;
    }
  }
  ra = t; fast = f == 24;
  if (!fast) { con_write("\032", 1); return; }
  memset(l, 0, 80); v = b - 17280u;       /* a blank screen (EXOS needs 0.4 s for this) */
  for (n = 0; n < 216; n++, v += 80) {
    if ((v ^ (v + 79)) & 0xC000) for (k = 0; k < 80; k++) far_wr(0xFC | v + k >> 14, v + k & 0x3FFF, l, 1);
    else far_wr(0xFC | v >> 14, v & 0x3FFF, l, 80);
  }
}
#endif
