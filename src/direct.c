/* A program from an SD card without the resident part (ret.s) in the memory: at 128 KB, or with BASHRET=0. The loader of the EXOS
   (LOAD) hangs now and then when an interrupt comes, and here nobody could let the interrupts come again (quiet in ret.c), so the
   shell reads the program itself. An ordinary block read does not have that fault. The program finds what LOAD leaves:
   its segments in USR_P0-2 (FFh: none), page 2 = FFh, page 3 = 0, page 0 empty but for the EXOS entry */
#include "sh.h"
#include "hal.h"
#ifndef HOST
void conclose(void);
/* 2000h: stage 1; 60h: stage 2, everything from 100h up is for the program */
static void go(void) __naked {
  __asm
S1	= 0x2000
S2	= 0x60
PATH	= 0x2400			; "LOAD path" with its length before it; the length of the path alone is written over the space
HD	= 0x2500
ST3	= 0xB180			; the last steps: in the free part of the stack of the system
	di
	ld	sp, #0x2400
	ld	hl, #s1
	ld	de, #S1
	ld	bc, #s1e - s1
	ldir
	ld	hl, #_pb
	ld	de, #PATH
	ld	bc, #140
	ldir
	jp	S1
s1:	ld	c, #0x60		; a new application: channels and segments are given back
	rst	#0x30
	.db	0
	ld	sp, #0x2400
	ei
	ld	a, (PATH)
	sub	#5
	ld	(PATH + 5), a
	ld	de, #PATH + 5
	ld	a, #1
	rst	#0x30
	.db	1
	or	a
	jp	nz, S1 + s1f - s1
	ld	bc, (PATH + 138)	; what is before the program in the file
	ld	a, b
	or	c
	jr	z, 2$
	ld	a, #1
	ld	de, #0x2600
	rst	#0x30
	.db	6
	or	a
	jp	nz, S1 + s1f - s1
2$:	ld	a, #1
	ld	bc, #16
	ld	de, #HD
	rst	#0x30
	.db	6
	or	a
	jp	nz, S1 + s1f - s1
	ld	hl, #0xFFFF
	ld	(S1 + s2p - s1), hl
	ld	hl, (HD + 2)
	inc	h			; 100h + length - 1: the last byte
	dec	hl
	ld	a, h
	and	#0xC0
	ld	(HD + 16), a
	in	a, (0xB0)
	ld	(S1 + s2l - s1), a
	jr	z, 1$
	rst	#0x30			; page 1
	.db	24
	or	a
	jr	nz, s1f
	ld	a, c
	out	(0xB1), a
	ld	(S1 + s2p - s1), a
	ld	(S1 + s2l - s1), a
	ld	a, (HD + 16)
	cp	#0x80
	jr	c, 1$
	rst	#0x30			; page 2
	.db	24
	or	a
	jr	nz, s1f
	ld	a, c
	out	(0xB2), a
	ld	(S1 + s2p - s1 + 1), a
	ld	(S1 + s2l - s1), a
1$:	ld	hl, #S1 + s2 - s1
	ld	de, #S2
	ld	bc, #s2e - s2
	ldir
	ld	bc, (HD + 2)
	ld	de, #0x100
	jp	S2
s1f:	ld	a, #0x20		; not so: then as always
	ld	(PATH + 5), a
	ld	de, #PATH
	ld	bc, #0
	rst	#0x30
	.db	26
	ld	hl, #S1 + s2 - s1
	ld	de, #S2
	ld	bc, #s2e - s2
	ldir
	jp	S2 + s2f - s2
s2:	ld	sp, #0x100
	ld	a, #1
	rst	#0x30
	.db	6
	or	a
	jr	nz, s2f
	inc	a
	rst	#0x30
	.db	3
	di
	ld	a, #0xFF
	out	(0xB2), a
	in	a, (0xB0)
	ld	(0xBFFC), a
	ld	hl, (S2 + s2p - s2)
	ld	(0xBFFD), hl
	ld	a, (S2 + s2l - s2)
	out	(0xB1), a
	ld	hl, #S2 + s3 - s2
	ld	de, #ST3
	ld	bc, #s3e - s3
	ldir
	jp	ST3
s3:	ld	sp, #0x100		; not the stack of the system: an interrupt before the program has its own would overwrite it
	xor	a
	out	(0xB3), a
	ld	(0xBFF8), a		; RST_ADDR
	ld	(0xBFF9), a
	ld	h, a			; 0-2Fh and 60h-FFh
	ld	l, a
	ld	b, #0x30
1$:	ld	(hl), a
	inc	hl
	djnz	1$
	ld	l, #0x5C
3$:	ld	(hl), a
	inc	l
	jr	nz, 3$
	inc	h
	ei
	jp	(hl)
s3e:
s2f:	ld	de, #S2 + s2b - s2	; read error: the BASIC
	ld	bc, #0
	rst	#0x30
	.db	26
	ld	c, #0x80
	rst	#0x30
	.db	0
s2b:	.db	5
	.ascii	"BASIC"
s2p:	.dw	0xFFFF
s2l:	.db	0
s2e:
s1e:
  __endasm;
}
/* comes back if the program is not for it */
void BANKED(direct)(cc *path) {
  char *p = fs_abs(path), *q; u8 h[16], i; u16 k = 0, n; Str *s; Ent *e = xm(sizeof(Ent)); u8 ok = 0;
  if ((*p | 32) >= 'e' && strlen(p) < 120 && !fs_stat(p, e) && (s = str_open(p, 0)) != 0) {
    for (;;) {
      for (i = 0; i < 16; i++) h[i] = (u8)sgetc(s);
      n = *(u16 *)(h + 14);
      if (k || h[0] || h[1] != 7 || n < 16 || n > 1024) break;       /* a small extension comes first (EPBA: it guards the start from the BASIC) and tells where the program is */
      for (k = 16; k < n; k++) sgetc(s);
    }
    str_close(s); n = *(u16 *)(h + 2);
    ok = !h[0] && h[1] == 5 && n && n <= 0xBF00 && e->size >= 16UL + k + n;
  }
  if (ok) {
    fs_sync(1); conclose();
    strcpy(pb + 1, "LOAD "); strcpy(pb + 6, p); pb[0] = strlen(pb + 1); *(u16 *)(pb + 138) = k;
    for (q = pb + 6; *q; q++) if (*q == '/') *q = BS;
    go();
  }
  xf(e); xf(p);
}
#endif
