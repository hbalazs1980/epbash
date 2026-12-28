/* sysinfo: the machine on one screen */
#include "sh.h"
#define ME 26
#define B(f) i16 BANKED(f)(i16 n, char **v)
#ifdef HOST
B(c_sysinfo) { (void)n; (void)v; return 1; }
#else
#include "hal.h"
#include "spin.h"
extern u8 dk[27]; extern char (*dn)[12]; void drives(void); u8 curd(void); extern Fh *fh[12];
static cc hx[] = "0123456789ABCDEF";
static void hex2(u8 b) { outc(hx[b >> 4]); outc(hx[b & 15]); }
static void ver(u8 v) { outc('0' + (v >> 4)); outc('.'); outc('0' + (v & 15)); }
static void head(cc *s) { char t[14]; strcpy(t, s); if (tty(1)) outs("\033[33m"); outpad(t, 13); if (tty(1)) outs("\033[0m"); }
/* where "version " is in a segment (only the first 15 KB of 07h: behind that the SD card adapter has its registers); 0 = nowhere */
static u16 fver(u8 seg) __naked {
  (void)seg;
  __asm
	ld	e, a
	in	a, (0xB1)
	ld	d, a
	di
	ld	a, e
	out	(0xB1), a
	ld	hl, #0x4000
	ld	bc, #0x3FF0
	cp	a, #7
	jr	nz, 1$
	ld	b, #0x3B
1$:	ld	a, #0x72		; r s i o n, the letter e in front
2$:	cpir
	jp	po, 4$
	ld	a, (hl)
	cp	a, #0x73
	jr	nz, 1$
	inc	hl
	ld	a, (hl)
	dec	hl
	cp	a, #0x69
	jr	nz, 1$
	dec	hl
	dec	hl
	ld	a, (hl)
	inc	hl
	inc	hl
	cp	a, #0x65
	jr	nz, 1$
	push	hl
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	ld	a, (hl)
	pop	hl
	cp	a, #0x20
	jr	nz, 1$
	ld	a, d
	out	(0xB1), a
	ei
	ld	de, #0xBFFD		; - 3 - 4000h
	add	hl, de
	ex	de, hl
	ret
4$:	ld	a, d
	out	(0xB1), a
	ei
	ld	de, #0
	ret
  __endasm;
}
static u8 rom(u8 seg, char *t) {        /* t (40 bytes): "NAME 1.2" out of the text of a ROM */
  char b[48]; u16 a = fver(seg); u8 i, k, n = 0;
  if (a < 24) return 0;
  far_rd(seg, a - 20, b, 48);
  for (i = 20; i && b[i - 1] >= ' ' && b[i - 1] < 127; i--) ;
  for (k = i; k < 20; k++) if (b[k] != ' ' || n && t[n - 1] != ' ') t[n++] = b[k];
  if (n && t[n - 1] != ' ') t[n++] = ' ';
  for (k = 28; k < 36 && (isdg(b[k]) || isal(b[k]) || b[k] == '.'); k++) t[n++] = b[k];
  t[n] = 0;
  { char *q; for (q = t; *q; q++) if (!memcmp(q, "BASIC", 5)) { strcpy(b, q); strcpy(t, "IS-"); strcpy(t + 3, b); break; } }
  return 1;
}
static void size(u32 k) { if (k >= 10240) { outn(k >> 10); outs(" MB"); } else { outn(k); outs(" KB"); } }
B(c_sysinfo) {
  u8 m[8], t[6], fl = 0, b[10], c, ev, i, k, col, l; u16 s, u; char x[40], y[40]; cc *q; u32 a, f;
  (void)v;
  if (n > 1) { errs("usage", "sysinfo", 0); return 2; }
  hal_meminfo(m); con_flush(); fr.de = (u16)pb; exos(20); ev = fr.bc >> 8;
  if (tty(1)) outs("\033[36m"); outs("Enterprise 128"); if (tty(1)) outs("\033[0m"); outs(", "); outln(version);
  head("Processor"); s = MHZ10(spinf(ME)); outs("Z80, "); outn(s / 10); outc('.'); outn(s % 10); outs(" MHz\n");
  head("Memory"); outn((u16)m[5] << 4); outs(" KB, "); outn((u16)m[1] << 4); outs(" KB free, the shell uses ");
  for (k = 3, i = 1; i < NBK; i++) if (bankseg[i]) k++; outn((u16)k << 4); outs(" KB, video memory 64 KB\n");
  hal_time(t); u = hal_ticks();
  head("Time"); if (t[4]) { outn(1980 + t[5]); for (i = 4; i > 2; i--) { outc('-'); if (t[i] < 10) outc('0'); outn(t[i]); } } else outs("(no date)"); for (i = 2; i < 3; i--) { outc(i == 2 ? ' ' : ':'); if (t[i] < 10) outc('0'); outn(t[i]); }
  outs(", the shell is running for "); if (u >= 3600) { outn(u / 3600); outs(" h "); } outn(u / 60 % 60); outs(" min\n");
  head("System"); outs("EXOS "); ver(ev); outs(", drive "); outc('@' + curd()); outs(":, channels");
  for (i = 0; i < 255; i++) { fr.a = i; if (exos(9) != 0xFB) { outc(' '); outn(i); } }
  for (k = i = 0; i < 12; i++) if (fh[i]) k++;
  outs(", files open: "); outn(k); nl();
  /* every segment that begins with EXOS_ROM is one that the system starts */
  head("ROM"); y[0] = 0; col = 0;
  for (s = 0; s < 0xF8; s++) {
    far_rd((u8)s, 0, b, 8); b[8] = 0;
    if (memcmp(b, "EXOS_ROM", 8)) continue;
    c = rom((u8)s, x);
    if (!c) { far_rd((u8)s + 1, 0, b, 8); if (memcmp(b, "EXOS_ROM", 8)) c = rom((u8)s + 1, x); }
    if (!c) strcpy(x, "(tells no version)");
    if (c && eq(x, y)) continue;        /* (the same ROM is seen again at the next address) */
    strcpy(y, x); l = strlen(x) + 5;
    if (col && col + l > 62) { nl(); outpad("", 13); col = 0; }
    if (col) outs(", "); hex2((u8)s); outc(' '); outs(x); col += l; con_flush();
  }
  nl();
  drives(); q = "Drives";
  for (i = 1; i < 27; i++) if (dk[i] == 1) { if (!fl++) head(q); outc('@' + i); outs(": "); }
  if (fl) { outs("floppy disk"); nl(); q = ""; }
  for (i = 1; i < 27; i++) {
    if (dk[i] < 2) continue;
    head(q); q = ""; outc('@' + i); outs(": ");
    outpad(dk[i] == 2 ? "RAM disk" : dn[i][0] ? dn[i] : "card or hard disk", -1); outs(", "); con_flush();
    if (fs_df(i, &a, &f)) { outs("not readable"); nl(); continue; }
    size(a >> 10); outs(", "); size(f >> 10); outs(" free\n");
    con_brk(); chkint();
  }
  xf(dn);
  return 0;
}
#endif
