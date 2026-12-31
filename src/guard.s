; The guard: a system extension (EXOS module type 7) before the program in BASH.COM (made for EPBA, the same file there). The EXOS (2.0-2.4) starts a program with jp 0042h at C167: past
; the DI, so an interrupt between C41Ch and C436h (40 us, before our first instruction) hangs it for ever. Here the interrupts are stopped
; (IRQ_ENABLE = 0); the EXOS puts 14h back itself at C2B3h, behind that place. Then the guard takes itself out of the memory again.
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
; out of the list: page 1 and 3 = our segment, page 2 = FFh. The head is at BFC0h, the old head is right below us
	ld	hl, (0xBFC0)
	ld	a, h
	or	#0xC0
	ld	h, a
	ld	de, #g0
	or	a
	sbc	hl, de
	jr	nz, 9$			; not the first one?
	ex	de, hl
	dec	hl
	ld	de, #0xBFC2
	ld	bc, #3
	lddr
; the memory back
	ld	hl, #g1 - g0 + 3
	ld	de, (0x4003)
	add	hl, de
	ld	(0x4003), hl
; is the segment empty now? Then the EXOS gives it back, with the code that it has for a load that failed
	bit	7, h
	jr	z, 9$
	ld	a, (0x4005)
	and	#2
	jr	nz, 9$
	ld	hl, #8
	add	hl, sp
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	bc, #0xCA26
	ex	de, hl
	or	a
	sbc	hl, bc
	jr	nz, 9$
	in	a, (0xB1)
	ld	c, a
	xor	a
	out	(0xB1), a		; is it there? (pop de, ret, push af, ld a,(ix+0))
	ld	hl, (0x4A28)
	ld	b, #0xF5
	or	a
	ld	a, h
	sub	b
	ld	a, l
	ld	l, #0
	jr	nz, 1$
	sub	#0xC9
	jr	nz, 1$
	inc	l
1$:	ld	a, c
	out	(0xB1), a
	dec	l
	jr	nz, 9$
	xor	a
	ld	(0x4005), a
	ex	de, hl
	ld	(hl), #0xCA
	dec	hl
	ld	(hl), #0x29
9$:	pop	hl
	pop	de
	pop	bc
	xor	a
	ret
g1:
