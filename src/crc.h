/* the CRC of ZIP (zip.c, zipw.c). Needs zws (the segment), zcrc, ztp (pages 5-8 from it: the table) */
static u8 zcs;                          /* the high byte of the first address: 40h = the begin of the segment */
#ifdef HOST
static void crc_(u16 n) { u8 *p = host_seg(zws) + ((u16)(zcs - 0x40) << 8); u32 *t = (u32 *)pg(5); while (n--) zcrc = t[(u8)zcrc ^ *p++] ^ zcrc >> 8; }
static void crctab(void) { u32 *t = (u32 *)pg(5), c; u16 i; u8 k; for (i = 0; i < 256; i++) { c = i; for (k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xEDB88320ul : c >> 1; t[i] = c; } }
#else
/* zcrc over n bytes of the segment zws */
static void crc_(u16 n) __naked {
  (void)n;
  __asm
	push	ix
	ex	de, hl			; DE = n
	in	a, (0xB1)
	push	af
	ld	a, (_zws)
	out	(0xB1), a
	ld	a, (_ztp)
	add	a, #5
	ld	(1$+1), a
	ld	a, (_zcs)
	ld	h, a
	ld	l, #0
	add	hl, de
	ld	a, l
	ld	(2$+1), a
	ld	a, h
	ld	(3$+1), a
	ld	bc, (_zcrc)
	ld	de, (_zcrc+2)
	ld	ix, (_zcs-1)		; (only the high byte counts)
	.db	0xDD, 0x2E, 0		; ld ixl, 0
	ld	a, l
	or	a
	jr	nz, 1$
	ld	a, (_zcs)
	cp	h
	jr	z, 4$
1$:	ld	h, #0
	ld	a, (ix)
	xor	c
	ld	l, a
	ld	a, (hl)
	xor	b
	ld	c, a
	inc	h
	ld	a, (hl)
	xor	e
	ld	b, a
	inc	h
	ld	a, (hl)
	xor	d
	ld	e, a
	inc	h
	ld	d, (hl)
	inc	ix
	.db	0xDD, 0x7D		; ld a, ixl
2$:	cp	#0
	jr	nz, 1$
	.db	0xDD, 0x7C		; ld a, ixh
3$:	cp	#0
	jr	nz, 1$
4$:	ld	(_zcrc), bc
	ld	(_zcrc+2), de
	pop	af
	out	(0xB1), a
	pop	ix
	ret
  __endasm;
}
static void crctab(void) __naked {
  __asm
	push	ix
	ld	a, (_ztp)
	add	a, #5
	ld	h, a
	ld	l, #0
1$:	ld	c, l			; DEBC = the entry
	ld	b, #0
	ld	d, b
	ld	e, b
	.db	0xDD, 0x2E, 8		; ld ixl, 8
2$:	srl	d
	rr	e
	rr	b
	rr	c
	jr	nc, 3$
	ld	a, d
	xor	#0xED
	ld	d, a
	ld	a, e
	xor	#0xB8
	ld	e, a
	ld	a, b
	xor	#0x83
	ld	b, a
	ld	a, c
	xor	#0x20
	ld	c, a
3$:	.db	0xDD, 0x2D		; dec ixl
	jr	nz, 2$
	ld	(hl), c
	inc	h
	ld	(hl), b
	inc	h
	ld	(hl), e
	inc	h
	ld	(hl), d
	dec	h
	dec	h
	dec	h
	inc	l
	jr	nz, 1$
	pop	ix
	ret
  __endasm;
}
#endif
