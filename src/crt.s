; EPBASH start-up, EXOS and FISH (EXDOS file system) calls, code banks
	.module crt
	.globl	_ta, _keysw, _main, _bank_load, _hal_init, l__INITIALIZER, s__INITIALIZER, s__INITIALIZED, s__DATA, l__DATA
	.area	_CODE
B2	= 0xB2
B3	= 0xB3
	di				; at once: until `first` sets SP, the stack is that of the EXOS, and an interrupt would overwrite it
	jp	first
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
	ld	bc, #0x0100		; not loaded: the interrupts again (run_prog in ret.c)
	ld	d, #0x14
	rst	#0x30
	.db	16
	ld	a, #0x14		; (EXOS 2.0)
	out	(0xB4), a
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

; void vcpy(u16 va, u16 n): n bytes between the Nick address va (seen through page 1) and the segment vcs (at vco, page 2), for
; scr_sav in scrn.c. vcd: 0 = out of the screen, 1 = back to it. Must stay in page 0; the bytes must not cross a segment
_vcpy::
	ld	b, d
	ld	c, e
	in	a, (0xB1)
	push	af
	in	a, (B2)
	push	af
	ld	a, h
	rlca
	rlca
	or	#0xFC
	out	(0xB1), a
	res	7, h
	set	6, h
	ld	a, (_vcs)
	out	(B2), a
	ld	de, (_vco)
	ld	a, (_vcd)
	or	a
	jr	z, 1$
	ex	de, hl
1$:	ldir
	pop	af
	out	(B2), a
	pop	af
	out	(0xB1), a
	ret
_vco::	.dw	0x8000
_vcs::	.db	0
_vcd::	.db	0
_dwr::	.db	1
; where BASH.COM is (hal_init): _selfp points to the part of this text that found it
_selfp:: .dw	0
_selfn:: .ascii	"F:\BIN\BASH.COM"
	.db	0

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
	bit	7, c
	jr	nz, 8$
	ld	a, c			; 6-11: create, rename, delete ..., 16: write
	cp	#16
	jr	z, 8$
	sub	#6
	cp	#6
	jr	nc, 9$
8$:	ld	a, #1
	ld	(_dwr), a		; the disk changes: mc has to read its lists again
9$:	ld	hl, #0xC010		; the FISH, or DISKIO: a floppy without the file system
	bit	7, c
	jr	z, 3$
	res	7, c
	ld	l, #0x0D
3$:	ld	(5$+1), hl
	ld	iy, (_fiy)
	ld	a, -0x5F (iy)		; the ticks until EXDOS stops the motor. Its interrupt would spoil a check of the disk that
	or	a			; is just running (EXDOS then writes over its own code): not now
	jr	z, 6$
	ld	-0x5F (iy), #0x6E
6$:
	in	a, (0xB0)
	ld	-0x5D (iy), a
	ld	-0x3A (iy), a		; disk errors come to erh, not to the user
	ld	-0x39 (iy), #<erh
	ld	-0x38 (iy), #>erh
	xor	a
	ld	(erc), a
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
5$:	call	0xC010
	jr	nz, 1$
	xor	a
1$:	cp	#0xA4			; "aborted": the real error is better
	jr	nz, 4$
	ld	a, (erc)
	or	a
	jr	nz, 4$
	ld	a, #0xA4
4$:	ld	(_fr), a
	ld	(_fr+2), bc
	ld	(_fr+4), de
	ld	(_fr+6), hl
	ld	iy, (_fiy)
	ld	-0x3A (iy), #0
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
	ei				; EXDOS comes back with DI: the clock and the STOP key would stand still until the next EXOS call
	ret

; EXDOS asks here what to do with a disk error (B): 1 = give up; only "insert disk for drive x" (B1h) is left to it
erh:	ld	a, b
	cp	#0xB1
	jr	z, 1$
	ld	(erc), a
	ld	a, #1
	ret
1$:	xor	a
	ret
erc:	.db	0

HEAP0	.equ	0xC7C0			; (sh.h)
HEAP1H	.equ	0xF0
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
_bank_set::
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
; ---- the busiest functions of the core ---------------------------------
	.globl	_vars, _rov, _chtab, _xm_fail, _sb_grow, _vec_grow
; Var *var_find(cc *name), Func *func_find(Func *list, cc *name): both begin with next, name
_var_find::
	ex	de, hl
	ld	hl, (_vars)
_func_find::
	ld	b, d
	ld	c, e
1$:	ld	a, h
	or	l
	jr	z, 9$
	push	hl
	inc	hl
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	a, (bc)
	ex	de, hl
	cp	(hl)
	jr	nz, 2$
	push	bc
3$:	ld	a, (bc)
	cp	(hl)
	jr	nz, 4$
	inc	bc
	inc	hl
	or	a
	jr	nz, 3$
	pop	bc
	pop	de
	ret
4$:	pop	bc
2$:	pop	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ex	de, hl
	jr	1$
9$:	ex	de, hl
	ret
; void *xm(u16 n): next fit from _rov (first fit for 256 bytes and more). A block: u16 size with this word, bit 0 used, bit 15 permanent
_xm::
	inc	hl
	inc	hl
	inc	hl
	res	0, l
	ld	a, h
	or	a
	jr	z, 11$
	ld	de, #HEAP0		; a big block: search from the start, this keeps the free memory together
	ld	(_rov), de
	jr	10$
11$:	ld	a, l
	cp	#4
	jr	nc, 10$
	ld	l, #4
10$:	ld	b, h
	ld	c, l
	xor	a
	ld	(xpass), a
	ld	hl, (_rov)
1$:	ld	a, h
	cp	#HEAP1H
	jr	nc, 8$
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	dec	hl
	bit	0, e
	jr	z, 2$
	res	0, e
	res	7, d
	add	hl, de
	jr	1$
2$:	push	hl			; free: join what follows
	add	hl, de
	ld	a, h
	cp	#HEAP1H
	jr	nc, 3$
	bit	0, (hl)
	jr	nz, 3$
	ld	a, (hl)
	add	a, e
	ld	e, a
	inc	hl
	ld	a, (hl)
	adc	a, d
	ld	d, a
	pop	hl
	jr	2$
3$:	pop	hl
	ld	(hl), e
	inc	hl
	ld	(hl), d
	dec	hl
	ex	de, hl			; HL size, DE block
	or	a
	sbc	hl, bc
	jr	c, 7$
	ld	a, h
	or	a
	jr	nz, 4$
	ld	a, l
	cp	#4
	jr	c, 5$
4$:	push	de			; the rest stays free
	ex	de, hl
	add	hl, bc
	ld	(_rov), hl
	ld	(hl), e
	inc	hl
	ld	(hl), d
	ld	a, b			; nothing small directly behind a big block: it may grow
	or	a
	jr	z, 12$
	ld	hl, #HEAP0
	ld	(_rov), hl
12$:	pop	hl
	ld	a, c
	or	#1
	ld	(hl), a
	inc	hl
	ld	(hl), b
	inc	hl
	ex	de, hl
	ret
5$:	add	hl, bc			; the whole block
	ld	a, l
	or	#1
	ld	(de), a
	inc	de
	ld	a, h
	ld	(de), a
	dec	de
	add	hl, de
	inc	de
	inc	de
	ld	a, h
	cp	#HEAP1H
	jr	c, 6$
	ld	hl, #HEAP0
6$:	ld	(_rov), hl
	ret
7$:	add	hl, bc			; too small
	add	hl, de
	jr	1$
8$:	ld	hl, #xpass
	ld	a, (hl)
	inc	(hl)
	ld	hl, #HEAP0
	ld	(_rov), hl		; (it may get inside a joined block)
	or	a
	jp	z, 1$
	jp	_xm_fail
xpass:	.db	0
; void xf(void *p)
_xf::
	ld	a, h
	or	l
	ret	z
	dec	hl
	res	7, (hl)
	ld	d, (hl)
	dec	hl
	res	0, (hl)
	ld	e, (hl)
	ex	de, hl			; DE = the block
	ld	hl, (_rov)
	or	a
	sbc	hl, de
	ld	a, h
	or	a
	ret	nz
	ld	(_rov), de		; it is less than 256 bytes before the place of the search: used at once (or the words of a long line leave holes)
	ret
; i16 sgetc(Str *s): the next byte of a stream, -1 at the end. Str: type +2, wr +4, buf +7, pos +9, len +11
	.globl	_sfill, _sfull, _sputc_, _fd
_sgetc::
	push	hl
	ld	de, #9
	add	hl, de
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	a, c
	sub	e
	ld	a, b
	sbc	a, d
	jr	nc, 2$
	dec	hl
	dec	hl
	inc	bc
	ld	(hl), b
	dec	hl
	ld	(hl), c
	dec	bc
	dec	hl
	ld	d, (hl)
	dec	hl
	ld	e, (hl)
	ex	de, hl
	add	hl, bc
	ld	e, (hl)
	ld	d, #0
	pop	hl
	ret
2$:	pop	hl
	push	hl
	call	_sfill
	pop	hl
	ld	a, d
	or	e
	jr	nz, _sgetc
	dec	de
	ret
; void outc(char c), void sputc(Str *s, char c): a file or a pipe gets the byte here (the 256 bytes of the buffer are never full between two calls)
_outc::
	ld	hl, (_fd+2)
	ld	b, a
	ld	a, h
	or	l
	ret	z
	jr	sput1
_sputc::
	pop	de
	dec	sp
	pop	bc			; B = c
	push	de
sput1:	inc	hl
	inc	hl
	ld	a, (hl)
	cp	#2
	jr	c, 1$
	cp	#4
	ret	nc
	inc	hl
	inc	hl
	ld	a, (hl)
	or	a
	ret	z
	inc	hl
	inc	hl
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	c, (hl)
	inc	(hl)
	ld	a, b
	ld	b, #0
	ex	de, hl
	add	hl, bc			; (Z stays)
	ld	(hl), a
	ret	nz
	ex	de, hl
	inc	hl
	ld	(hl), #1
	ld	de, #-10
	add	hl, de
	jp	_sfull
1$:	dec	hl
	dec	hl
	push	bc
	inc	sp
	call	_sputc_
	ret
; u16 eqlen(cc *a, cc *b, u16 n): how many bytes are the same
_eqlen::
	pop	af
	pop	bc
	push	af
	push	hl
1$:	ld	a, b
	or	c
	jr	z, 2$
	ld	a, (de)
	cp	(hl)
	jr	nz, 2$
	inc	de
	inc	hl
	dec	bc
	jr	1$
2$:	pop	de
	or	a
	sbc	hl, de
	ex	de, hl
	ret
; void sb_c(Sb *b, char c)
_sb_c::
	pop	de
	dec	sp
	pop	bc			; B = c
	push	de
1$:	push	hl
	push	bc
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	or	a
	sbc	hl, bc
	ld	a, h
	or	a
	jr	nz, 2$
	ld	a, l
	cp	#2
	jr	c, 3$
2$:	ex	de, hl
	add	hl, bc
	pop	af
	ld	(hl), a
	pop	hl
	jr	incn
3$:	pop	bc
	pop	hl
	push	hl
	push	bc
	call	_sb_grow
	pop	bc
	pop	hl
	jr	1$
incn:	inc	hl			; one more in n (Sb, Vec)
	inc	hl
	inc	(hl)
	ret	nz
	inc	hl
	inc	(hl)
	ret
; void vec_add(Vec *v, char *s)
_vec_add::
	push	hl
	push	de
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	or	a
	sbc	hl, bc
	ld	a, h
	or	a
	jr	nz, 2$
	ld	a, l
	cp	#2
	jr	c, 3$
2$:	ex	de, hl
	add	hl, bc
	add	hl, bc
	pop	de
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	xor	a
	ld	(hl), a
	inc	hl
	ld	(hl), a
	pop	hl
	jr	incn
3$:	pop	de
	pop	hl
	push	hl
	push	de
	call	_vec_grow
	pop	de
	pop	hl
	jr	_vec_add
; u8 isid(u8 c): letter, digit or _
_isid::
	cp	#0x30
	jr	c, 9$
	cp	#0x3A
	jr	c, 1$
	cp	#0x5F
	jr	z, 1$
	and	#0xDF
	sub	#0x41
	cp	#26
	jr	nc, 9$
1$:	ld	a, #1
	ret
9$:	xor	a
	ret
; u8 isws(u8 c)
_isws::
	cp	#0x20
	jr	z, 1$
	cp	#9
	jr	z, 1$
	cp	#10
	jr	z, 1$
	cp	#13
	jr	z, 1$
	xor	a
	ret
1$:	ld	a, #1
	ret
; u16 span(cc *s, u16 m): characters before the first one with a bit of m in _chtab
_span::
	ld	b, e
	push	hl
1$:	ld	a, (hl)
	or	a
	jr	z, 3$
	jp	m, 2$
	add	a, #<_chtab
	ld	e, a
	ld	a, #>_chtab
	adc	a, #0
	ld	d, a
	ld	a, (de)
	and	b
	jr	nz, 3$
2$:	inc	hl
	jr	1$
3$:	pop	de
	or	a
	sbc	hl, de
	ex	de, hl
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
_icnt::	.db	0			; interrupts, counted while USR_ISR of the EXOS (BFEDh) points to _isr
_isr::	push	hl
	ld	hl, #_icnt
	inc	(hl)
	pop	hl
	ret

_jst::	.db	0			; joystick: what was pressed, frames, minutes (joy in scrn.c)
_jn::	.db	0
_jfr::	.dw	0
_jmn::	.db	0
_de::	.db	0			; a German keyboard and font (getfont)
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
_banktab:: .ds	324			; bank: offset (4), size (2); filled by the linker script
_buildid:: .ds	8			; the same 8 bytes end the file
_bankseg:: .ds	54
_bankuse:: .ds	54
_kf::	.ds	48
_mf::	.ds	48
_mg::	.ds	48
_selfk:: .ds	48
_selfm:: .ds	48
_pb::	.ds	140
_pc::	.ds	140
bstk::	.ds	192
bstke::
; the start; it lies in the lowest part of the stack for the EXDOS calls, which comes into use later
first:	di				; The EXOS starts a loaded program with the interrupts on while its mark "80h: on the stack of the system" is still set
	xor	a			; (32 79 BF at 15Dh of its ROM, 2.1 to 2.4): an interrupt in the last part of that time leaves the mark there, then
	out	(B2), a			; every EXOS call fails or the machine hangs. So we wipe it: where it is, that ROM tells
	ld	a, (0x815D)
	ld	hl, (0x815E)
	sub	#0x32
	ld	b, a
	ld	a, #0xFF
	out	(B2), a
	ld	a, h
	sub	#0xBF
	or	b
	jr	nz, 3$
	ld	(hl), a
3$:	ld	sp, #fstk
	im	1
	ei
	ld	bc, #0			; ret.s stops the interrupts while the EXOS loads us (IRQ_ENABLE = 0): they come again
	rst	#0x30
	.db	16
	ld	a, d
	or	a
	jr	nz, 4$
	ld	bc, #0x0100
	ld	d, #0x14
	rst	#0x30
	.db	16
	ld	a, #0x3C		; EXOS 2.0 does not write the port itself
	out	(0xB4), a
	ld	a, #0x14
	out	(0xB4), a
4$:	ld	bc, #0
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
	ld	hl, #_ta		; What a resident part has typed for us (":eptest" of EPSUITE's installer, see once() in start.c) has to be read now, before the
	ld	b, #32			; stack goes to page 3: its hook of the EXOS entry (hookin in ret.s) puts its own segment there. It answers for channel 42,
5$:	push	bc			; which is not open yet, so without it there is only an error
	push	hl
	ld	a, #42
	rst	#0x30
	.db	9
	or	a
	or	c
	jr	nz, 6$
	ld	a, #42
	rst	#0x30
	.db	5
	ld	a, b
	ld	hl, #_keysw
	inc	(hl)
	pop	hl
	ld	(hl), a
	inc	hl
	pop	bc
	djnz	5$
6$:	ld	sp, #0xFFF0
	ld	bc, #l__INITIALIZER
	ld	a, b
	or	c
	jr	z, 2$
	ld	de, #s__INITIALIZED
	ld	hl, #s__INITIALIZER
	ldir
2$:	ld	hl, #_main		; (behind _hal_init, which exits when we can't run)
	push	hl
	jp	_hal_init
	.ds	400 - (. - bstke)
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
