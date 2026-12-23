; EPBASH start-up, EXOS and FISH (EXDOS file system) calls, code banks
	.module crt
	.globl	_main, _bank_load, _hal_init, l__INITIALIZER, s__INITIALIZER, s__INITIALIZED, s__DATA, l__DATA
	.area	_CODE
B2	= 0xB2
B3	= 0xB3
start:
	ld	sp, #fstk
	im	1
	ld	bc, #0
	rst	#0x30			; EXOS 24: a segment for the data (page 3)
	.db	24
	or	a
	jr	z, 1$
	jp	quit0			; (a shared one is no good either)
1$:	ld	a, c
	ld	(_dseg), a
	out	(B3), a
	ld	hl, #0xC000
	ld	de, #0xC001
	ld	bc, #0x3FFF
	ld	(hl), #0
	ldir
	ld	sp, #0xFFF0
	ld	bc, #l__INITIALIZER
	ld	a, b
	or	c
	jr	z, 2$
	ld	de, #s__INITIALIZED
	ld	hl, #s__INITIALIZER
	ldir
2$:	call	_hal_init		; (exits when we can't run)
	jp	_main
; back to the BASIC
quit:
_hal_exit2::
	ld	sp, #fstk
	ld	a, (_dseg)
	ld	c, a
	rst	#0x30
	.db	25
quit0:	ld	de, #basic
	ld	bc, #0
	rst	#0x30
	.db	26
	ld	c, #0x80
	rst	#0x30
	.db	0
	jr	.
; the memory is given back, then the string in _pb goes to the extensions.
; used for LOAD: nothing comes back when it works
_hal_go::
	ld	sp, #fstk
	ld	a, (_dseg)
	ld	c, a
	rst	#0x30
	.db	25
	ld	de, #_pb
	ld	bc, #0
	rst	#0x30
	.db	26
	jr	_hal_exit2
basic:	.db	5
	.ascii	"BASIC"

; u8 kb_row(u8 v): writes v (its low 4 bits: a row of the keyboard) to port B5 and reads the row, 0 bit = pressed
_kb_row::
	di
	out	(0xB5), a
	in	a, (0xB5)
	ei
	ret
; u8 exos(u8 fn): registers in _fr
_exos::
	ld	(5$), a
	push	ix
	push	iy
	ld	a, (_fr)
	ld	bc, (_fr+2)
	ld	de, (_fr+4)
	rst	#0x30
5$:	.db	0
	ld	(_fr), a
	ld	(_fr+2), bc
	ld	(_fr+4), de
	pop	iy
	pop	ix
	or	a
	ret

; u8 fish(u8 fn): registers in _fr; the result: 0 or the error code
_fish::
	push	ix
	push	iy
	ld	(fsp), sp
	ld	sp, #fstk
	ld	c, a
	in	a, (B2)
	ld	(fp2), a
	ld	a, #0xFF
	out	(B2), a
	ld	iy, (_fiy)
	in	a, (0xB0)
	ld	-0x5D (iy), a
	in	a, (0xB1)
	ld	(fp1), a
	ld	d, a
	ld	a, (_fseg)		; a code bank is read through page 1
	or	a
	jr	nz, 2$
	ld	a, d
2$:	ld	-0x5C (iy), a
	out	(0xB1), a
	ld	-0x5B (iy), #0xFF
	ld	a, (_dseg)
	ld	-0x5A (iy), a
	ld	a, -0x5E (iy)
	out	(B3), a
	ld	a, c
	ld	bc, (_fr+2)
	ld	de, (_fr+4)
	ld	hl, (_fr+6)
	ld	ix, (_fr+8)
	call	0xC010
	jr	nz, 1$
	xor	a
1$:	ld	(_fr), a
	ld	(_fr+2), bc
	ld	(_fr+4), de
	ld	(_fr+6), hl
	ld	a, (_dseg)
	out	(B3), a
	ld	a, (fp1)
	out	(0xB1), a
	ld	a, (fp2)
	out	(B2), a
	ld	sp, (fsp)
	ld	a, (_fr)
	pop	iy
	pop	ix
	ret

; ---- code banks -------------------------------------------------------
; a thunk is: call bsw / .db bank / .dw function
bsw::	ld	(shl), hl
	ld	(sa), a
	pop	hl
	pop	bc
bgo:	ld	(sptr), hl
	ld	hl, (_bsp)
	ld	(hl), c
	inc	hl
	ld	(hl), b
	inc	hl
	ld	a, (_curbank)
	ld	(hl), a
	inc	hl
	ld	(_bsp), hl
	ld	hl, (sptr)
	ld	a, (hl)
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	call	setbank
	ld	hl, #bret
	push	hl
	push	bc
	ld	hl, (shl)
	ld	a, (sa)
	ret
bret:	ld	(shl), hl
	ld	(sa), a
	ld	hl, (_bsp)
	dec	hl
	ld	a, (hl)
	dec	hl
	ld	b, (hl)
	dec	hl
	ld	c, (hl)
	ld	(_bsp), hl
	call	setbank
	push	bc
	ld	hl, (shl)
	ld	a, (sa)
	ret
; i16 bcall_(argc, argv): the function _bc_fn in the bank _bc_bank
_bcall_::
	ld	(shl), hl
	pop	bc
	ld	hl, #_bc_bank
	jr	bgo
_bc_bank:: .db	0
_bc_fn:: .dw	0
; map the bank A (kept: BC, DE)
setbank:
	ld	hl, #_curbank
	cp	(hl)
	ret	z
	ld	(hl), a
	or	a
	ret	z
	ld	hl, #_bankseg
	add	a, l
	ld	l, a
	jr	nc, 1$
	inc	h
1$:	ld	a, (hl)
	or	a
	jr	z, 2$
	out	(B2), a
	ld	a, (_curbank)
	ld	hl, #_bankuse
	add	a, l
	ld	l, a
	jr	nc, 3$
	inc	h
3$:	ld	(hl), #1
	ret
2$:	push	bc
	push	de
	ld	hl, (shl)
	push	hl
	ld	a, (sa)
	push	af
	ld	a, (_curbank)
	call	_bank_load
	pop	af
	ld	(sa), a
	pop	hl
	ld	(shl), hl
	pop	de
	pop	bc
	ld	a, (_curbank)
	ld	hl, #_bankseg
	add	a, l
	ld	l, a
	jr	nc, 4$
	inc	h
4$:	ld	a, (hl)
	out	(B2), a
	ret
_bank_reset::
	ld	hl, #bstk
	ld	(_bsp), hl
	xor	a
	ld	(_curbank), a
	ret

; void far_rd(u8 seg, u16 off, void *buf, u16 n): A, DE, stack
_far_rd::
	pop	hl
	pop	bc
	ld	(shl), hl
	pop	hl			; n
	push	bc			; buf
	ld	b, h
	ld	c, l
	ex	de, hl			; HL = off
	set	7, h
	pop	de
	jr	far1
_far_wr::
	pop	hl
	pop	bc
	ld	(shl), hl
	pop	hl
	push	bc
	ld	b, h
	ld	c, l
	set	7, d
	pop	hl
far1:	ld	(sa), a
	in	a, (B2)
	push	af
	ld	a, (sa)
	out	(B2), a
	ld	a, b
	or	c
	jr	z, 1$
	ldir
1$:	pop	af
	out	(B2), a
	ld	hl, (shl)
	jp	(hl)
; u16 lfscan(cc *p, u16 n): how many characters stand before the LF (n: none)
_lfscan::
	ld	a, d
	or	e
	ret	z
	push	hl
	ld	b, d
	ld	c, e
	ld	a, #10
	cpir
	pop	bc
	ret	nz
	scf
	sbc	hl, bc			; (- 1: the LF itself)
	ex	de, hl
	ret
; u16 plain(cc *p, u16 max): the number of printable characters (32..127) at p, 1..max bytes are looked at
_plain::
	ld	b, e
	ld	c, #0
1$:	ld	a, (hl)
	sub	#32
	cp	#96
	jr	nc, 2$
	inc	hl
	inc	c
	djnz	1$
2$:	ld	e, c
	ld	d, #0
	ret
; char *schr(cc *s, u16 c): strchr
_schr::
1$:	ld	a, (hl)
	cp	e
	jr	z, 2$
	inc	hl
	or	a
	jr	nz, 1$
	ld	l, a
	ld	h, a
2$:	ex	de, hl
	ret
; i16 strcmp(cc *a, cc *b)
_strcmp::
1$:	ld	a, (de)
	ld	c, a
	ld	a, (hl)
	cp	c
	jr	nz, 2$
	inc	hl
	inc	de
	or	a
	jr	nz, 1$
	ld	d, a
	ld	e, a
	ret
2$:	ld	de, #1
	ret	nc
	ld	de, #0xFFFF
	ret
; void hal_wait(void): one interrupt
_hal_wait::
	ei
	halt
	ret

_fr::	.ds	10
_fiy::	.dw	0
_fseg::	.db	0
_dseg::	.db	0
fsp:	.dw	0
fp1:	.db	0
fp2:	.db	0
shl:	.dw	0
sa:	.db	0
sptr:	.dw	0
_curbank:: .db	0
_bsp::	.dw	bstk
_banktab:: .ds	102			; bank: offset (4), size (2); filled by the linker script
_buildid:: .ds	8			; the same 8 bytes end the file
_bankseg:: .ds	17
_bankuse:: .ds	17
_kf::	.ds	48
_mf::	.ds	48
_mg::	.ds	48
_selfk:: .ds	48
_selfm:: .ds	48
_pb::	.ds	140
_pc::	.ds	140
bstk::	.ds	192
bstke::	.ds	400
fstk::
	.area	_THUNK
	.area	_HOME
	.area	_INITIALIZER
	.area	_GSINIT
	.area	_GSFINAL
	.area	_DATA
	.area	_INITIALIZED
	.area	_BSEG
	.area	_BSS
	.area	_HEAP
_heap_beg::
