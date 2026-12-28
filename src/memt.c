/* memtest: the RAM. The free segments get patterns that depend on the address; the others are tested byte by byte without changing them
   (a byte is wrong for some cycles only, without interrupts), so the whole memory of the machine is seen while the shell is running */
#include "sh.h"
#define ME 18
#define B(f) i16 BANKED(f)(i16 n, char **v)
#ifdef HOST
B(c_memtest) { (void)n; (void)v; return 1; }
#else
#include "hal.h"
extern u8 dseg, banklk, bankseg[NBK], fs_seg, hseg; extern Str *strs;
__sfr __at (0xB0) P_0; __sfr __at (0xB1) P_1;
/* The three loops see the segment in page 1, 256 bytes at a time. Result: DE = 0, or the address of the wrong byte, HL = its wrong bits */
static u32 keep(u8 seg) __naked {       /* (runs from the heap, too: only relative jumps) */
  (void)seg;
  __asm
	ld	e, a
	in	a, (0xB1)
	ld	d, a
	ld	hl, #0x4000
1$:	ld	a, e
	di
	out	(0xB1), a
2$:	ld	a, (hl)
	ld	c, a
	cpl
	ld	(hl), a
	cp	a, (hl)
	jr	nz, 3$
	ld	a, c
	ld	(hl), a
	cp	a, (hl)
	jr	nz, 3$
	inc	l
	jr	nz, 2$
	ld	a, d
	out	(0xB1), a
	ei
	inc	h
	bit	7, h
	jr	z, 1$
	ld	de, #0
	ld	h, d
	ld	l, d
	ret
3$:	xor	a, (hl)
	ld	b, a
	ld	(hl), c
	ld	a, d
	out	(0xB1), a
	ei
	ex	de, hl
	ld	h, #0
	ld	l, b
	ret
  __endasm;
}
#define KEEPSZ 80
static void fill(u8 seg, u8 x) __naked {        /* byte = high ^ low part of the address ^ x */
  (void)seg; (void)x;
  __asm
	ld	b, l
	ld	e, a
	in	a, (0xB1)
	ld	d, a
	ld	hl, #0x4000
1$:	ld	a, h
	xor	a, b
	ld	c, a
	ld	a, e
	di
	out	(0xB1), a
2$:	ld	a, c
	xor	a, l
	ld	(hl), a
	inc	l
	ld	a, c
	xor	a, l
	ld	(hl), a
	inc	l
	ld	a, c
	xor	a, l
	ld	(hl), a
	inc	l
	ld	a, c
	xor	a, l
	ld	(hl), a
	inc	l
	jr	nz, 2$
	ld	a, d
	out	(0xB1), a
	ei
	inc	h
	bit	7, h
	jr	z, 1$
	ret
  __endasm;
}
static u32 look(u8 seg, u8 x) __naked { /* is it still there? */
  (void)seg; (void)x;
  __asm
	ld	b, l
	ld	e, a
	in	a, (0xB1)
	ld	d, a
	ld	hl, #0x4000
1$:	ld	a, h
	xor	a, b
	ld	c, a
	ld	a, e
	di
	out	(0xB1), a
2$:	ld	a, c
	xor	a, l
	xor	a, (hl)
	jr	nz, 3$
	inc	l
	ld	a, c
	xor	a, l
	xor	a, (hl)
	jr	nz, 3$
	inc	l
	jr	nz, 2$
	ld	a, d
	out	(0xB1), a
	ei
	inc	h
	bit	7, h
	jr	z, 1$
	ld	de, #0
	ld	h, d
	ld	l, d
	ret
3$:	ld	b, a
	ld	a, d
	out	(0xB1), a
	ei
	ex	de, hl
	ld	h, #0
	ld	l, b
	ret
  __endasm;
}
static cc hx[] = "0123456789ABCDEF";
static void hex2(u8 b) { outc(hx[b >> 4]); outc(hx[b & 15]); }
static u16 bad; static u8 tt, *g, nf, nu;
static void used(u8 s) { u8 k; if (!s) return; for (k = 0; k < nf + nu; k++) if (g[k] == s) return; if (k < 255) { g[k] = s; nu++; } }
static u8 said(u8 seg, u32 r) {         /* 1: a fault */
  if (!r) return 0;
  if (tt) outs("\r\033[K"); bad++;
  outs(tt ? "\033[31mFAULT\033[0m  segment " : "FAULT  segment "); hex2(seg); outs(", offset "); hex2((u8)(r >> 8) & 0x3F); hex2((u8)r); outs(", wrong bits "); hex2((u8)(r >> 16)); outs("h\n");
  return 1;
}
static void step(cc *s, u8 i, u8 m) { con_brk(); if (!tt) return; outs("\r"); outs(s); outn(i); outc('/'); outn(m); outs("\033[K"); con_flush(); }
B(c_memtest) {
  u8 *p, i, s, x; i16 c, it = 1; u16 u0 = hal_ticks(); u8 m[8];
  if (n > 1) {
    if (n != 3 || !eq(v[1], "-n") || !isnum(v[2]) || (it = (i16)atol_(v[2])) < 1) { errs("usage", "memtest", "[-n times]"); return 2; }
  }
  banklk = ME; tt = tty(1); bad = nf = nu = 0; hal_meminfo(m);
  g = xm(256); p = xm(KEEPSZ); memcpy(p, (void *)keep, KEEPSZ);
  while (nf < m[1] && !exos(24)) g[nf++] = (u8)fr.bc;    /* everything that is free (it is given back below; a part of the video memory may be free, too) */
  used(P_0); used(P_1); used(dseg); used(fs_seg); used(hseg); for (i = 0xFC; i; i++) used(i);
  for (i = 1; i < NBK; i++) used(bankseg[i]);
  { Str *q; for (q = strs; q; q = q->next) { used(q->sg); for (i = 0; i < q->nseg; i++) used(q->segs[i]); } }
  strcpy(pb, "\005BASHR"); fr.bc = 0; fr.de = (u16)pb; if (!exos(26) && !(u8)fr.bc) used(fr.bc >> 8);      /* (the part that brings the shell back) */
  outs("Memory: "); outn((u16)m[5] << 4); outs(" KB, free: "); outn((u16)nf << 4); outs(" KB\n"); con_flush();
  for (c = 0; c < it && !intr; c++) {
    if (it > 1) { if (tt) outs("\r\033[K"); outs("Pass "); outn(c + 1); nl(); }
    for (i = 0; i < nu && !intr; i++) {
      step("In use, not changed: ", i + 1, nu); s = g[nf + i];
      if (s == bankseg[ME]) said(s, ((u32 (*)(u8))p)(s)); else said(s, keep(s));
    }
    for (x = 0; x < 2 && !intr; x++) {
      for (i = 0; i < nf && !intr; i++) { step(x ? "Free, writing the inverse: " : "Free, writing the pattern: ", i + 1, nf); fill(g[i], g[i] * 7 ^ (x ? 0xFF : 0)); }
      for (i = 0; i < nf && !intr; i++) { step(x ? "Free, reading the inverse: " : "Free, reading the pattern: ", i + 1, nf); s = g[i]; said(s, look(s, s * 7 ^ (x ? 0xFF : 0))); }
    }
  }
  for (i = 0; i < nf; i++) seg_put(g[i]);
  if (tt) outs("\r\033[K");
  xf(p); xf(g); banklk = 0;
  if (intr) { outs("Stopped.\n"); return 130; }
  outn((u16)(nu + nf) << 4); outs(" of "); outn((u16)m[5] << 4); outs(" KB tested in "); outn(hal_ticks() - u0); outs(" s, ");
  if (bad) { outn(bad); outs(bad == 1 ? " fault\n" : " faults\n"); return 1; }
  outs("no fault\n"); return 0;
}
#endif
