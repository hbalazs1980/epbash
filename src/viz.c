/* play, V: what is played, on a graphic screen of its own. 1: a bar for every pitch, 2: the notes run up. Below both of them the picture is mirrored in water.
   The screen is 42 bytes wide: a byte is 4 pixels of 4 colours (the three channels of the music are the colours 1-3) = two semitones.
   There is little time in a frame beside the music: only what changes is written, and the colours of the heights are in the line table */
#include "sh.h"
#ifndef HOST
#include "hal.h"
extern u8 fs_seg;
#include "vid.h"
extern const u16 nt[4][96];
#define W 42
#define TXT 0x600                       /* the places in the video segment: two line tables, two texts, the field */
#define TX2 0x800
#define NW 9                            /* the rows of the notes that are seen in the water */
#define FLD 0xB00
#define LT2 0x1600
#define NR 64                           /* the rows of the running notes */
#define FIRST 7                         /* the first line of the field in the table */
typedef struct { u8 tg, h, c, pk, ho; } Lane;     /* a bar: where it goes (| channel << 6), height, channel, peak, how long that stays */
typedef struct {
  u8 view, n, tick, r, lt, rnd;         /* n: how many bytes wait in pl; r: the next row of the notes; lt: the table in use */
  u8 *pp;
  u8 un[3], sem[3], old[3]; u16 per[3];
  Lane b[W];
  u16 ra, rd; u8 rn;                    /* for rows() */
  u16 rt[32];                           /* the addresses of the rows of the bars, from the bottom */
  u8 pl[192];
  u8 a[3], nc, na;                      /* the volumes, the channel and the volume of the noise */
  char tm[6];                           /* the time that is on the screen */
} Vz;
static __at (0xBE00) Vz vz;             /* behind the code, as mu in play.c */
u8 seg_slow(u8 s) { return slow(s); }
static void flushp(void) __naked {      /* the bytes in pl go to the video memory */
  __asm
	ld	a, (_vz + 1)
	or	a
	ret	z
	ld	b, a
	xor	a
	ld	(_vz + 1), a
	ld	hl, #_vz + 302
	ld	(_vz + 6), hl
	ld	a, (_vs)
	di
	ld	c, a
	in	a, (0xB1)
	push	af
	ld	a, c
	out	(0xB1), a
1$:	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	a, (hl)
	inc	hl
	ld	(de), a
	djnz	1$
	pop	af
	out	(0xB1), a
	ei
	ret
  __endasm;
}
static void rows(void) __naked {        /* rn lines of the table from ra on show the rows of the field from rd on */
  __asm
	ld	a, (_vz + 237)
	or	a
	ret	z
	ld	b, a
	ld	hl, (_vz + 233)
	ld	de, (_vz + 235)
	ld	a, (_vs)
	di
	ld	c, a
	in	a, (0xB1)
	push	af
	ld	a, c
	out	(0xB1), a
1$:	ld	(hl), e
	inc	hl
	ld	(hl), d
	ld	a, #15
	add	a, l
	ld	l, a
	jr	nc, 2$
	inc	h
2$:	ld	a, #42
	add	a, e
	ld	e, a
	jr	nc, 3$
	inc	d
3$:	djnz	1$
	pop	af
	out	(0xB1), a
	ei
	ret
  __endasm;
}
static void poke(u16 a, u8 v) {
  u8 *p = vz.pp;
  *(u16 *)p = a | 0x4000; p[2] = v; vz.pp = p + 3;
  if (++vz.n == 64) flushp();
}
static u8 rgb(u8 r, u8 g, u8 b) {
  return (r & 4) >> 2 | (r & 2) << 2 | (r & 1) << 6 | (g & 4) >> 1 | (g & 2) << 3 | (g & 1) << 7 | (b & 2) << 1 | (b & 1) << 5;
}
static u16 vad;                         /* the address of the segment for the Nick */
static void lin(u8 lines, u8 mode, u16 a) {     /* a line of the table; its colours are in lp already */
  lp[0] = -lines; lp[1] = mode; lp[2] = 10; lp[3] = 52; *(u16 *)(lp + 4) = vad | a; lput();
}
static void gap(u8 n) { lpb(n, 0x12, 63, 0); }
static void text(u16 a, u8 x, cc *s) {
  u8 i, *b = xm(9);
  for (; *s && x < W; s++, x++) {
    for (i = 0; i < 9; i++) far_rd(0xFF, 0x3480 + i * 128 + (u8)*s, b + i, 1);
    for (i = 0; i < 9; i++) poke(a + i * W + x, b[i] & 0x7E);
  }
  xf(b); flushp();
}
static void hue(u8 k) {                 /* the colours of the bars at the height k */
  lp[9] = k < 16 ? rgb(k >> 1, 6, 0) : rgb(7, 6 - ((k - 15) * 3 >> 3), 0);
  lp[10] = k < 19 ? rgb(0, 1 + (k * 3 >> 3), 3) : rgb((k - 18) >> 1, 7, 3);
  lp[11] = rgb(4 + (k >> 3), k < 14 ? 0 : (k - 13) >> 2, 3 - (k / 10));
}
static void water(void) {               /* 21 lines: the same rows upside down, lower and darker */
  u8 i, j;
  gap(1);
  for (i = 0; i < NW; i++) {
    memset(lp, 0, 16); 
    if (vz.view == 1) hue(i * 3 + 1); else { lp[9] = rgb(1, 7, 1); lp[10] = rgb(1, 4, 3); lp[11] = rgb(7, 3, 1); }
    for (j = 9; j < 12; j++) lp[j] <<= 3;     /* half as bright */
    lp[8] = i ? rgb(0, i > 5, 1) : rgb(0, 2, 2);
    lin(i < 3 ? 3 : 2, 0x2E, FLD + (vz.view == 1 ? 31 - i * 3 : NR - 1 - i) * W);
  }
}
static void build(void) {               /* the table of the view, in the memory of the one that isn't shown */
  u8 i, k;
  vz.lt = !vz.lt; la = vz.lt ? LT2 : 0;
  sync(238, 0);
  memset(lp, 0, 16); lp[8] = 0; lp[9] = rgb(7, 6, 2); lin(9, 0x1E, TXT); gap(3);
  for (i = 0; i < (vz.view == 1 ? 32 : NR); i++) {
    memset(lp, 0, 16);
    if (vz.view == 1) {
      k = 31 - i;                       /* the height */
      hue(k);
      lin(5, 0x2E, FLD + i * W); gap(1);
    } else {
      k = i > 40 ? 7 : 2 + (i >> 3);    /* they fade on their way */
      lp[9] = rgb(k >> 2, k, k >> 2); lp[10] = rgb(k >> 2, k * 5 >> 3, k >> 1); lp[11] = rgb(k, k >> 1, k >> 2);
      lin(3, 0x2E, FLD + i * W);
    }
  }
  water();
  gap(3);
  memset(lp, 0, 16); lp[9] = rgb(3, 5, 3); lin(9, 0x1E, TX2);
}
void viz_head(cc *t, cc *a) {           /* the title and the author, when a tune begins */
  u8 k = strlen(t), n; char *b;
  if (!vz.view) return;
  b = xm(100); memset(b, ' ', W); b[W] = 0; text(TXT, 0, b);
  strcpy(b, t); if (*a) { strcpy(b + k, " - "); strcpy(b + k + 3, a); }
  n = strlen(b); if (n > W) { b[W] = 0; n = W; }
  text(TXT, (W - n) >> 1, b); xf(b);
}
void viz_time(u16 sec) {
  char b[6]; u8 m = sec / 60, s = sec % 60;
  if (!vz.view) return;
  b[0] = m > 9 ? '0' + m / 10 % 10 : ' '; b[1] = '0' + m % 10; b[2] = ':'; b[3] = '0' + s / 10; b[4] = '0' + s % 10; b[5] = 0;
  for (m = 0; m < 5; m++) if (b[m] != vz.tm[m]) { vz.tm[m] = s = b[m]; b[0] = s; b[1] = 0; text(TX2, m, b); break; }   /* one in a frame */
}
void viz_init(void) { vz.view = 0; nv = 0; fe = 0; fnt = 0; }
void viz_off(void) { if (vz.view) { normal(); vfree(); xf(lp); vz.view = 0; } }
/* the next view: text, bars, notes. 0: the text again (or no memory for the picture) */
u8 viz_next(cc *t, cc *a, u16 sec) {
  u8 v = vz.view + 1, i;
  if (v == 3) { viz_off(); return 0; }
  if (v == 1) {
    nv = 0; if (vget(1)) { vfree(); return 0; }
    lp = xm(16); vad = (u16)(vs[0] & 3) << 14; vz.lt = 1;
  }
  vz.view = v; vz.n = 0; vz.pp = vz.pl; vz.r = vz.tick = 0; vz.rnd = 77; memset(vz.tm, 0, 5); memset(vz.a, 0, 5);
  for (i = 0; i < 32; i++) vz.rt[i] = 0x4000 + FLD + (31 - i) * W;
  memset(vz.b, 0, sizeof(vz.b)); memset(vz.old, 0, 3); memset(vz.per, 0, 6);
  if (v == 1) {
    u8 *z = xm(256); u16 k; memset(z, 0, 256); for (k = 0; k < 0x1600; k += 256) far_wr(vs[0], k, z, 256); xf(z);
  } else { u8 *z = xm(W); memset(z, 0, W); for (i = 0; i < NR; i++) far_wr(vs[0], FLD + i * W, z, W); xf(z); }
  build();
  la -= 16; far_rd(vs[0], la, lp, 2); lp[1] |= 1; far_wr(vs[0], la, lp, 2);
  hal_wait(); P_BORDER = 0; lptset(vad | (vz.lt ? LT2 : 0));
  if (v == 1) text(TX2, 7, "V view  SPACE pause  < > tune  ESC");
  viz_head(t, a); viz_time(sec);
  return v;
}
static void lift(u8 l, u8 h, u8 c) {      /* the bar l should be h high */
  if (l < W && h < 32) { u8 *p = &vz.b[l].tg; if (h > (*p & 63)) *p = c << 6 | h; }
}
static const u8 led[4] = { 0, 0xE0, 0x0E, 0xEE };
static u8 rn(void) { vz.rnd = vz.rnd * 5 + 53; return vz.rnd >> 3; }
static void bars(u8 *amp, u8 nc, u8 na) {
  u8 i, l, k;
  for (i = 0; i < W; i++) vz.b[i].tg = 0;
  for (i = 1; i < 4; i++) if ((k = amp[i - 1]) != 0) {  /* a square wave has the 3rd and 5th harmonics too */
    l = vz.sem[i - 1] >> 1; k = k * 2 + 1;
    lift(l, k, i); lift(l - 1, k - 9, i); lift(l + 1, k - 9, i); lift(l + 10, k - 7, i); lift(l + 14, k - 12, i);
  }
  if (na) for (i = 0; i < 4; i++) lift(26 + (rn() & 15), na + (rn() & 7), nc);
}
static void draw(void) __naked {        /* moves every bar and peak: a step up of 9 rows at most, or one down. In C this took longer than a frame */
  __asm
	push	ix
	ld	a, (_vs)
	di
	ld	c, a
	in	a, (0xB1)
	push	af
	ld	a, c
	out	(0xB1), a
	ld	ix, #_vz + 23
	ld	b, #0
1$:	ld	a, 0 (ix)
	or	a, 1 (ix)
	or	a, 3 (ix)
	jp	z, 9$
	ld	a, 0 (ix)
	and	a, #63
	ld	e, 1 (ix)
	cp	a, e
	jr	z, 6$
	jr	c, 5$
	sub	a, e			; up
	cp	a, #10
	jr	c, 2$
	ld	a, #9
2$:	add	a, e
	ld	c, a
	ld	a, 0 (ix)
	rlca
	rlca
	and	a, #3
	cp	a, 2 (ix)
	jr	z, 3$
	ld	2 (ix), a		; another channel: all of it gets the new colour
	ld	e, #0
3$:	call	20$
	ld	1 (ix), c
	call	10$
	ld	a, c
	push	bc
	sub	a, e
	ld	b, a
	ld	a, d
	ld	de, #-42
4$:	ld	(hl), a
	add	hl, de
	djnz	4$
	pop	bc
	ld	a, c
	cp	a, 3 (ix)
	jr	c, 9$
	ld	3 (ix), a
	ld	4 (ix), #15
	jr	9$
5$:	ld	a, e			; down
	dec	e
	ld	1 (ix), e
	cp	a, 3 (ix)
	jr	z, 6$
	call	10$
	ld	(hl), #0
6$:	ld	a, 1 (ix)		; the peak stays for a while, then it falls too
	cp	a, 3 (ix)
	jr	nc, 9$
	ld	a, 4 (ix)
	or	a, a
	jr	z, 7$
	dec	4 (ix)
	jr	9$
7$:	ld	e, 3 (ix)
	dec	e
	call	10$
	ld	(hl), #0
	ld	3 (ix), e
	ld	a, 1 (ix)
	cp	a, e
	jr	nc, 9$
	ld	a, 2 (ix)
	call	20$
	dec	e
	call	10$
	ld	(hl), d
9$:	ld	de, #5
	add	ix, de
	inc	b
	ld	a, b
	cp	a, #42
	jp	c, 1$
	pop	af
	out	(0xB1), a
	ei
	pop	ix
	ret
10$:	ld	a, e			; HL: the byte of the bar B in the row E
	add	a, a
	ld	hl, #_vz + 238
	add	a, l
	ld	l, a
	jr	nc, 11$
	inc	h
11$:	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	add	a, b
	ld	l, a
	ret	nc
	inc	h
	ret
20$:	ld	hl, #_led		; D: the byte for the channel A
	add	a, l
	ld	l, a
	jr	nc, 21$
	inc	h
21$:	ld	d, (hl)
	ret
  __endasm;
}
static void notes(u8 *amp, u8 nc, u8 na) {
  u8 i, *b, s, m, k; u16 a, d;
  b = xm(W); memset(b, 0, W);
  for (i = 1; i < 4; i++) {
    k = amp[i - 1];
    if (k > 1 && k <= vz.old[i - 1] + 3) {      /* (a gap in the line where a new note is struck) */
      s = vz.sem[i - 1] * 2; if (s) s--;                /* four pixels, a bit wider than the key */
      m = 0; if (i & 1) m = 0xF0; if (i & 2) m |= 0x0F;
      k = 0xFF >> (s & 3) & 0x0F; k |= k << 4; b[s >> 2] = b[s >> 2] & ~k | m & k;
      if ((s >>= 2) < W - 1) { s++; k = ~k; b[s] = b[s] & ~k | m & k; }
      k = amp[i - 1];
    }
    vz.old[i - 1] = k;
  }
  if (na > 3) for (m = 0, i = nc & 1 ? 0x80 : 0, i |= nc & 2 ? 8 : 0; m < 4; m++) b[5 + (rn() & 31)] |= i >> (rn() & 3);
  far_wr(vs[0], FLD + vz.r * W, b, W); xf(b);
  if (++vz.r == NR) vz.r = 0;
  vz.ra = 0x4000 + (vz.lt ? LT2 : 0) + FIRST * 16 + 4;
  k = NR - vz.r; vz.rd = vad | FLD + vz.r * W; vz.rn = k; rows();
  vz.ra += (u16)k << 4; vz.rd = vad | FLD; vz.rn = vz.r; rows();
  a = (vz.lt ? LT2 : 0) + (FIRST + NR + 1) * 16 + 4; k = vz.r;    /* in the water: the newest one first */
  for (i = 0; i < NW; i++, a += 16) { k = k ? k - 1 : NR - 1; d = vad | FLD + k * W; poke(a, (u8)d); poke(a + 1, d >> 8); }
  flushp();
}
static const u8 vl[15] = { 1, 2, 3, 4, 5, 6, 9, 12, 18, 24, 30, 38, 46, 56, 63 };
static u8 loud(u8 v) { u8 i = 0; if (!v) return 0; while (vl[i] < v) i++; return i + 1; }
/* a frame: the registers of the Dave and the volumes of the channels */
void viz(u8 *dv, u8 *lev) {
  u8 i, *a = vz.a, s, m, e; u16 p;
  if (!vz.view) return;
  if (++vz.tick & 1) {                  /* (in two parts: the music needs the most of a frame) */
    if (vz.view == 1) draw(); else notes(vz.a, vz.nc, vz.na);
    return;
  }
  for (i = 0; i < 3; i++) {
    a[i] = i + 1 == dv[6] ? 0 : loud(lev[i]); s = 255;    /* (that one plays the noise) */
    if (a[i]) {
      p = *(u16 *)(dv + i * 2) & 0xFFF;
      if (p != vz.per[i]) {             /* the semitone (the Dave divides 125 kHz, the AY 110 kHz) */
        vz.per[i] = p; p -= p >> 3; p += p >> 5;        /* (and the half of a semitone) */
        for (s = 0, e = 83; s < e; ) { m = (s + e) >> 1; if (nt[2][m] <= p) e = m; else s = m + 1; }
        vz.sem[i] = s;
      }
      s = vz.sem[i];
    }
  }
  e = loud(dv[11] > dv[15] ? dv[11] : dv[15]);
  vz.nc = dv[6]; vz.na = e; flushp();
  if (vz.view == 1) bars(a, dv[6], e);
}
#endif
