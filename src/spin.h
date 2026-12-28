/* measuring the processor (top, bench, sysinfo) */
#ifndef HOST
extern volatile u8 icnt; void isr(void); void hal_wait(void); extern u8 dseg, bankseg[NBK];
__sfr __at (0xB1) P_1;
/* how often a loop of 51 cycles turns without interrupts, while the Nick makes one picture (its interrupt line, port B4h bit 4) */
static u16 spin0(void) __naked {
  __asm
	ld	hl, #0
	ld	e, #0x10
	di
1$:	in	a, (0xB4)
	and	a, e
	jr	nz, 1$
2$:	in	a, (0xB4)
	and	a, e
	jr	z, 2$
3$:	ld	a, (_icnt)
	in	a, (0xB4)
	inc	hl
	and	a, e
	ld	b, b
	jr	nz, 3$
4$:	ld	a, (_icnt)
	in	a, (0xB4)
	inc	hl
	and	a, e
	ld	b, b
	jr	z, 4$
	ei
	ex	de, hl
	ret
  __endasm;
}
#define SPINSZ 64                       /* (more than its length) */
/* me: this bank. In the video memory (FCh ... FFh) the Nick slows the processor down, then the loop runs from the heap */
static u16 spinf(u8 me) {
  u16 r; u8 *p;
  if (bankseg[me] < 0xFC || dseg >= 0xFC) return spin0();
  p = xm(SPINSZ); memcpy(p, (void *)spin0, SPINSZ); r = ((u16 (*)(void))p)(); xf(p); return r;
}
/* how often the same loop turns until icnt reaches e */
static u16 spin(u8 e) __naked {
  (void)e;
  __asm
	ld	e, a
	ld	hl, #0
1$:	in	a, (0xB4)
	ld	a, (_icnt)
	inc	hl
	sub	a, e
	add	a, a
	jr	c, 1$
	ex	de, hl
	ret
  __endasm;
}
/* what the interrupts leave (0.1 %); full: spin0() of this place. The clock's interrupt is counted by icnt, too, once in a second: so the best of three */
static u16 idlem(u16 full) {
  u16 b = 0, x; u8 i;
  for (i = 0; i < 3; i++) { hal_wait(); x = spin(icnt + 5); if (x > b) b = x; }
  b = (u16)((u32)b * 200 / full); return b > 1000 ? 1000 : b;
}
static void clk(u16 a) { __asm__("di"); far_wr(0xFF, 0x3FED, &a, 2); __asm__("ei"); }      /* USR_ISR of the EXOS */
#define MHZ10(f) ((u16)((u32)(f) * 51 / 2000))
#endif
