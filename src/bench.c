/* bench: how fast the processor, the memory, the screen and a disk are */
#include "sh.h"
#define ME 36
#define B(f) i16 BANKED(f)(i16 n, char **v)
#ifdef HOST
B(c_bench) { (void)n; (void)v; return 1; }
#else
#include "hal.h"
#include "spin.h"
extern u8 banklk; extern char *sdir;
static u16 full;                        /* turns of spin() in a frame without interrupts */
/* the segment is copied onto itself, 256 bytes at a time, until icnt reaches e: how many times */
static u16 ldirs(u8 seg, u8 e) __naked {
  (void)seg; (void)e;
  __asm
	push	ix
	ld	c, l
	ld	b, a
	in	a, (0xB1)
	push	af
	ld	a, b
	ld	b, c
	di
	out	(0xB1), a
	ei
	push	bc
	pop	ix
	ld	hl, #0x4000
	ld	d, h
	ld	e, l
	exx
	ld	hl, #0
	exx
1$:	ld	bc, #0x100
	ldir
	res	7, h
	set	6, h
	ld	d, h
	exx
	inc	hl
	exx
	ld	a, (_icnt)
	.db	0xDD
	sub	a, h
	add	a, a
	jr	c, 1$
	exx
	push	hl
	exx
	pop	de
	pop	af
	out	(0xB1), a
	pop	ix
	ret
  __endasm;
}
static void head(cc *s) { if (tty(1)) outs("\033[33m"); outs(s); if (tty(1)) outs("\033[0m"); nl(); }
static void val(cc *t, u32 x, u8 f, cc *u) {    /* f: tenths */
  char b[12];
  outpad(t, 32); ltoa10(f ? x / 10 : x, b); outpad(b, -8); if (f) { outc('.'); outc('0' + (u8)(x % 10)); } else outs("  "); outc(' '); outs(u);
}
#define LDSZ 80                         /* (more than the length of ldirs) */
static u16 kbs(u8 seg) {                /* 256 bytes in 10 frames: KB/s = k / 4 * 5, without the interrupts; from the heap, for the bank may be in the video memory */
  u16 k = 0, x, i = idlem(full); u8 *p = xm(LDSZ), j;
  memcpy(p, (void *)ldirs, LDSZ);
  for (j = 0; j < 4; j++) { hal_wait(); x = ((u16 (*)(u8, u8))p)(seg, icnt + 10); if (x > k) k = x; }
  xf(p); return (u16)((u32)k * 1250 / i);
}
static u16 sieve(void) {                /* the primes up to 16384 (the known test of BYTE), ten times */
  u8 *f = xm(8192), j; u16 i, k, p, c = 0;
  for (j = 0; j < 10; j++) {
    con_brk(); if (intr) break;
    c = 0; memset(f, 1, 8191);
    for (i = 0; i < 8191; i++) if (f[i]) { p = i + i + 3; for (k = i + p; k < 8191; k += p) f[k] = 0; c++; }
  }
  xf(f); return c;
}
static void edge(void) { u8 a[6], b[6]; hal_time(a); do { hal_wait(); hal_time(b); con_brk(); } while (a[0] == b[0] && !intr); }
static u16 since(u16 t) {               /* 1/50 s from an edge(), when the clock told t: up to the next one, without what was waited for it */
  u8 a[6], b[6]; u16 k = 0;
  hal_time(a); do { hal_wait(); k++; hal_time(b); } while (a[0] == b[0]);
  return (hal_ticks() - t) * 50 - k;
}
static u16 disk(char *f) {              /* KB/s in tenths */
  i16 h = fs_open(f, 0), r; char *b; u32 l = 0; u16 t0_, t = 0;
  if (h < 0) { errfs("bench", f); return 0; }
  b = xm(4096); fs_read((u8)h, b, 512); fs_seek((u8)h, 0);       /* (the motor runs) */
  edge(); t0_ = hal_ticks();
  do { r = fs_read((u8)h, b, 4096); if (r <= 0) { if (!l) break; fs_seek((u8)h, 0); r = 0; } l += r; con_brk(); t = hal_ticks() - t0_; } while (t < 5 && !intr);
  t0_ = since(t0_);
  fs_close((u8)h); xf(b);
  return t0_ ? (u16)(l * 500 / 1024 / t0_) : 0;
}
B(c_bench) {
  u16 f, x, scr = 0, i; u8 t, s, w = 1; char *p;
  if (n > 2 || n > 1 && v[1][0] == '-') { errs("usage", "bench", "[file]"); return 2; }
  { Ent e; if (n > 1 && fs_stat(v[1], &e)) { errfs("bench", v[1]); return 1; } }
  con_flush(); banklk = ME; clk((u16)isr);
  if (tty(1)) {                         /* 2000 characters: 25 lines, the screen scrolls */
    outs("\033[2J\033[24;1H"); con_flush(); hal_wait(); t = icnt;
    for (i = 0; i < 25; i++) { outs("The quick brown fox jumps over the lazy dog, 0123456789 times on this machine.\n"); con_flush(); }
    scr = (u16)(100000 / (u8)(icnt - t)); outs("\033[2J\033[H");
  }
  head("Processor"); con_flush();
  hal_wait(); f = spinf(ME); full = bankseg[ME] < 0xFC ? f : spin0();
  val("Z80", MHZ10(f), 1, "MHz\n");
  con_flush();
  if (heap_big() > 8300) {
    edge(); f = hal_ticks(); x = sieve(); i = since(f); if (intr) goto out;
    val("Sieve, 10 times, 1899 primes", i / 5, 1, x != 1899 ? "s (WRONG RESULT)\n" : bankseg[ME] < 0xFC ? "s\n" : "s (code in the video memory)\n");
  }
  val("Taken by the interrupts", 1000 - idlem(full), 1, "%\n");
  head("Memory"); con_flush();
  s = bankseg[10] < 0xFC ? bankseg[10] : P_1;
  if (s < 0xFC) { x = kbs(s); val("Copying (LDIR)", x, 0, "KB/s\n"); }
  x = kbs(0xFC); val("Copying in the video memory", x, 0, "KB/s\n");
  if (scr) { head("Screen"); val("Text with scrolling", scr, 0, "characters/s\n"); }
  head("Disk"); con_flush(); clk(0);
  p = n > 1 ? sdup(v[1]) : joinpath(sdir, "bash.man");
  x = disk(p); if (x) { val("Reading", x, 1, "KB/s  "); outln(p); } else w = 0;
  xf(p);
out:
  clk(0); banklk = 0;
  return w ? 0 : 1;
}
#endif
