/* the text for reading: mced.c and mceds.c have a copy of these functions each, and of the window (w; between the banks it goes through me->w).
   What stands in a bank is only valid while its code runs: after a call of another bank it may have been loaded anew. */
static Win w;
#define dr w.dr_
#define lr w.lr_
#define shm w.shm_
#define lowb me->lowb_
#define HOT ((u16)((Win *)0)->us)
static void fr_(u16 p, u8 *b, u16 n, u8 wr) {   /* physical */
  u16 k; u8 s;
  while (n) {
    s = w.sg[(u8)(p >> 14)]; k = 0x4000 - ((u16)p & 0x3FFF); if (k > n) k = n;
    if (wr) far_wr(s, (u16)p & 0x3FFF, b, k); else far_rd(s, (u16)p & 0x3FFF, b, k);
    p += k; b += k; n -= k;
  }
}
static u16 rd(u16 o, u8 *b, u16 n) {    /* bytes of the text; how many there are */
  u16 k = 0;
  if (o >= w.size) return 0;
  if (w.size - o < n) n = (w.size - o);
  if (o < w.gs) { k = w.gs - o < n ? (w.gs - o) : n; fr_(o, b, k, 0); }
  if (k < n) fr_(o + k + w.gl, b + k, n - k, 0);
  return n;
}
static u8 by(u16 o) { u8 *b = me->ob + 127; if (o >= w.size) return '\n'; rd(o, b, 1); return *b; }
static u16 lfs(u8 *p, u16 n) __naked {   /* how many LFs */
  (void)p; (void)n;
  __asm
	ld	b, d
	ld	c, e
	ld	de, #0
	ld	a, b
	or	c
	ret	z
	ld	a, #10
1$:	cpir
	ret	nz
	inc	de
	jp	pe, 1$
	ret
  __endasm;
}
static u16 blf(u8 *p, u16 n) __naked {   /* p[n-1] backwards: the place behind the last LF, 0: none */
  (void)p; (void)n;
  __asm
	add	hl, de
	dec	hl
	ld	b, d
	ld	c, e
	ld	a, b
	or	c
	jr	z, 1$
	ld	a, #10
	cpdr
	jr	nz, 1$
	ld	d, b
	ld	e, c
	inc	de
	ret
1$:	ld	de, #0
	ret
  __endasm;
}
static u16 count(u16 a, u16 b) {        /* LFs in a..b */
  u16 n = 0, k;
  while (a < b) { k = b - a > TBUF ? TBUF : (b - a); rd(a, me->tb, k); n += lfs(me->tb, k); a += k; }
  return n;
}
static u16 bol(u16 o) {                 /* the beginning of the line */
  u16 k, r, m = 80;
  while (o) { k = o > m ? m : (u16)o; rd(o - k, me->tb, k); r = blf(me->tb, k); if (r) return o - k + r; o -= k; m = TBUF; }
  return 0;
}
static u16 eol(u16 o) {                 /* its LF (or the end) */
  u16 k, r, m = 80;
  while ((k = rd(o, me->tb, m)) != 0) { r = lfscan((cc *)me->tb, k); o += r; if (r < k) return o; m = TBUF; }
  return w.size;
}
static u8 utl(u8 c) { return c < 0xC0 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }       /* the length of a character of UTF-8 */
static u8 cont(u8 c) { return (c & 0xC0) == 0x80; }
static u16 colat(u16 a, u16 o) {        /* the column of o in the line that begins at a */
  u16 x = 0, k; u8 c, *q; u8 ts = me->o.tabsp;
  while (a < o) {
    k = o - a > TBUF ? TBUF : (o - a); rd(a, me->tb, k); a += k;
    for (q = me->tb; k; k--) { c = *q++; if (c == '\t') x += ts - x % ts; else if (c < 32) x += 2; else if (!cont(c)) x++; }
  }
  return x;
}
static u16 atcol(u16 a, u16 col) {      /* the character of the line a at the column col, or the last one before it */
  u16 x = 0, k, y; u8 c, *q; u8 ts = me->o.tabsp;
  while ((k = rd(a, me->tb, 128)) != 0) {
    for (q = me->tb; k; k--, a++) {
      c = *q++; if (c == '\n') return a;
      if (cont(c)) continue;
      y = c == '\t' ? x + ts - x % ts : c < 32 ? x + 2 : x + 1;
      if (y > col) return a;
      x = y;
    }
  }
  return a;
}
