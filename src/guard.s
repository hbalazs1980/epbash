; The guard: a system extension (EXOS module type 7) before the program in BASH.COM (from EPBA and EPDIAG, with EXOS 2.0). The EXOS (2.0-2.4) starts a program with jp 0042h at C167: past
; the DI, so an interrupt between C41Ch and C436h (40 us, before our first instruction) hangs it for ever. Here the interrupts are stopped
; (IRQ_ENABLE = 0); the EXOS puts 14h back itself at C2B3h, behind that place (EXOS 2.0 does not: `first` in crt.s). Then the guard takes itself out of the memory again.
	.module guard
	.area _CODE
	.area _DATA
	.area _CODE
g0:	ld	a, c
	cp	#8
	ld	a, #0
	ret	nz
	push	bc
	push	de
	push	hl
	ld	bc, #0x0100
	ld	d, c
	rst	#0x30
	.db	16
; out of the list: page 1 and 3 = our segment, page 2 = FFh. The head is at BFC0h (EXOS 2.0: BFC4h), the old head is right below us
	ld	hl, #0xBFC0
	ld	de, #g0
	ld	b, #2			; 2: EXOS 2.1-2.4, 1: EXOS 2.0
1$:	ld	a, (hl)
	inc	hl
	cp	e
	jr	nz, 2$
	ld	a, (hl)
	or	#0xC0
	cp	d
	jr	z, 3$
2$:	inc	hl
	inc	hl
	inc	hl
	djnz	1$
	jr	9$			; not the first one?
3$:	push	bc
	inc	hl
	ex	de, hl
	dec	hl
	ld	bc, #3
	lddr
; the memory back
	ld	hl, #g1 - g0 + 3
	ld	de, (0x4003)
	add	hl, de
	ld	(0x4003), hl
	pop	bc
; is the segment empty now? Then the EXOS gives it back, with the code that it has for a load that failed
	bit	7, h
	jr	z, 9$
	ld	a, (0x4005)
	and	#2
	jr	nz, 9$
	ld	a, b
	ld	bc, #0xCA26		; from where we were called (EXOS 2.0: CA09h)
	dec	a
	jr	nz, 4$
	ld	c, #0x09
4$:	ld	hl, #8
	add	hl, sp
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ex	de, hl
	or	a
	sbc	hl, bc
	jr	nz, 9$
	ld	hl, #0x8002		; the same place in page 1, + 2
	add	hl, bc
	in	a, (0xB1)
	ld	c, a
	xor	a
	out	(0xB1), a		; is it there? (pop de, ret, push af, ld a,(ix+0))
	ld	a, (hl)
	inc	hl
	ld	b, (hl)
	ld	h, a
	ld	a, c
	out	(0xB1), a
	ld	a, h
	cp	#0xC9
	jr	nz, 9$
	ld	a, b
	cp	#0xF5
	jr	nz, 9$
	xor	a
	ld	(0x4005), a
	ld	a, l
	ex	de, hl
	ld	(hl), #0xCA		; back to the PUSH AF: CA29h (EXOS 2.0: CA0Ch)
	dec	hl
	ld	(hl), a
9$:	pop	hl
	pop	de
	pop	bc
	xor	a
	ret
g1:
