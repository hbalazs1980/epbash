; The runtime library of the compiled BASIC programs (basc): stands at 0100h of every program, the code made by the compiler
; follows it. tools/mkrt.py puts it into a bank and its addresses into build/rt.inc.
;
; A number: 6 bytes. +0: 0 = a whole number in +1, +2; otherwise 40h + exponent (1 ... 126, bit 7 = negative) and ten BCD
; digits in +1 ... +5, the last byte has the first digit. FFh = nothing has been put into the variable.
; In the registers: A = that first byte, HL = the whole number or the address of the 6 bytes. A whole number that fits into
; 16 bits is always kept as such.
; A text: HL -> length, characters; the byte before a text variable is its longest length; length 255 = not initialised
; Results of the expressions are in the arena: from base, arp is its end; it grows towards the stack
	.module basrt
	.area	_DATA
	.area	_CODE
RV	= 0xFC00		; the variables of this library; the variables of the program are below
FA	= RV			; sign, exponent (40h + e, 0: the number is 0), 8 bytes of digits, the last one has the first digits
FB	= RV+10
FC	= RV+20
FD	= RV+30
nb	= RV+40			; bytes of digits in use for * and /: 5 or 7
arp	= RV+41
base	= RV+43
frame	= RV+45
chn	= RV+47			; the channel of PRINT
hsp	= RV+48			; WHEN: the handlers (hstk)
exty	= RV+50
exln	= RV+52
exad	= RV+54			; the address in the line table
stsp	= RV+56			; the stack at the beginning of the line (programs with a handler)
datp	= RV+58
rnds	= RV+60			; 4 bytes
angl	= RV+64			; PLOT: the direction (a number)
opdg	= RV+70			; OPTION ANGLE DEGREES
mtab	= RV+72			; 4 * 9: the multiples 1, 2, 4, 8
pro	= RV+108		; 18
prl	= RV+126		; 18
quo	= RV+144		; 10
tmp	= RV+154
tmp2	= RV+156
tmp3	= RV+158
cnt	= RV+160
usin	= RV+162		; PRINT USING: the text, the place in it
usat	= RV+164
usn	= RV+165
inc_	= RV+166		; INPUT: the channel, the place in lbuf
inat	= RV+167
bufp	= RV+168
nb1	= RV+175		; nb + 1
misf	= RV+174		; INPUT IF MISSING
allo	= RV+170		; ALLOCATE: the next free byte, the end
alle	= RV+172
usfm	= RV+176		; PRINT USING: the text
wcur	= RV+178		; the running handler: its entry in hstk, 1 ... 9, 0 = none
usng	= RV+179		; PRINT USING: the sign of the number
hstk	= RV-128		; 9 entries of WHEN, 14 bytes each: the handler, the stack, frame, base, the place behind END WHEN, exad of
				; the error, the state (0 waits, 1 its handler runs, 2 left with EXIT HANDLER), the handler that ran before
nbuf	= RV+256		; length, characters
lbuf	= RV+320		; 256
xbuf	= RV+576		; 256: names for EXOS
obuf	= RV+832		; 190: what goes to the channel chn next, see flsh
ocnt	= RV+161

start:	jp	init
p_code:	.dw	0
p_vbot:	.dw	0
p_end:	.dw	0
p_ltab:	.dw	0		; the lines: address, number; the end: the end of the code, FFFFh
p_data:	.dw	0
p_stab:	.dw	0		; the text variables: address, longest length
p_flag:	.db	0		; 1: there is a handler

;======== whole numbers and decimal ones ===============================

; load a number from the variable whose address is in the code before the call (LD HL,(v+1) / LD A,(v) / OR A / CALL NZ,ldf).
; Keeps BC, DE
ldf::	pop	hl
	push	hl
	push	de
	push	bc
	ld	de, #-6
	add	hl, de
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ex	de, hl
	ld	a, (hl)
	inc	a
	jr	z, 1$
	call	ldn
	pop	bc
	pop	de
	ret
1$:	pop	hl			; (the kept DE and BC may look like the address of a line)
	pop	hl
	jp	enoini
; the number at HL
ldn::	ld	a, (hl)
	or	a
	jr	nz, 1$
	inc	hl
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	xor	a
	ret
1$:	cp	#0xFF
	jp	z, enoini
	ld	de, (arp)		; a copy, the variable may change before it is used
	push	de
	ld	bc, #6
	ldir
	ld	(arp), de
	pop	hl
	ret
; a number in the code: CALL nlit / 6 bytes
nlit::	pop	hl
	push	de
	ld	d, h
	ld	e, l
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	ex	(sp), hl
	ex	de, hl			; (DE is kept)
	push	bc
	push	de
	call	ldn
	pop	de
	pop	bc
	ret
; the rest of the store of a decimal number: LD (v),A / LD (v+1),HL / OR A / CALL NZ,stf
stf::	pop	de
	push	de
	push	hl
	ld	hl, #-6
	add	hl, de
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	pop	hl
	jr	stn1
; store A, HL at the address DE
stn::	ld	(de), a
	inc	de
	or	a
	jr	nz, stn1
	ex	de, hl
	ld	(hl), e
	inc	hl
	ld	(hl), d
	ret
stn1:	inc	hl
	ldi
	ldi
	ldi
	ldi
	ldi
	ret

; A, HL -> FA / FB
unpa:	ld	de, #FA
	jr	unp
unpb:	ld	de, #FB
unp:	or	a
	jr	z, itof
	and	#0x80
	ld	(de), a
	inc	de
	ld	a, (hl)
	and	#0x7F
	ld	(de), a
	inc	de
	xor	a
	ld	(de), a
	inc	de
	ld	(de), a
	inc	de
	ld	(de), a
	inc	de
	inc	hl
	ldi
	ldi
	ldi
	ldi
	ldi
	ret
; the whole number HL
itof:	ld	a, h
	and	#0x80
	ld	(de), a
	jr	z, 1$
	xor	a
	sub	l
	ld	l, a
	sbc	a, a
	sub	h
	ld	h, a
; the same without a sign (HL up to 65535; the sign is at DE-1)
1$:	inc	de
itofu:	push	hl
	ld	hl, #8
	add	hl, de
	push	hl
	pop	ix			; the first digits
	xor	a
	ld	-1 (ix), a
	ld	-2 (ix), a
	ld	-3 (ix), a
	ld	-4 (ix), a
	ld	-5 (ix), a
	ld	-6 (ix), a
	ld	-7 (ix), a
	pop	hl
	or	h
	jr	nz, 3$
	or	l
	jr	z, 9$			; 0: exponent 0, no digits
	cp	#100
	jr	nc, 3$
	ld	b, #0xFF		; below 100
2$:	inc	b
	sub	#10
	jr	nc, 2$
	add	a, #10
	ld	c, a
	ld	a, b
	or	a
	jr	z, 21$
	ld	b, #0x41
	add	a, a
	add	a, a
	add	a, a
	add	a, a
	or	c
	jr	8$
21$:	ld	b, #0x40
	ld	a, c
	add	a, a
	add	a, a
	add	a, a
	add	a, a
8$:	ld	-8 (ix), b
	jr	10$
9$:	ld	-8 (ix), a
10$:	ld	0 (ix), a
	ret
3$:	ld	de, #-10000
	call	dig
	ld	c, a
	ld	de, #-1000
	call	dig
	add	a, a
	add	a, a
	add	a, a
	add	a, a
	ld	b, a
	ld	de, #-100
	call	dig
	or	b
	ld	b, a
	ld	de, #-10
	call	dig
	add	a, a
	add	a, a
	add	a, a
	add	a, a
	or	l
	ld	l, a			; C B L = 0abcde
	ld	h, b
	ld	b, #0x45
4$:	ld	a, c
	and	#0xF0
	jr	nz, 5$
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	dec	b
	jr	4$
5$:	ld	-8 (ix), b
	ld	0 (ix), c
	ld	-1 (ix), h
	ld	-2 (ix), l
	ret
dig:	ld	a, #0xFF
1$:	inc	a
	add	hl, de
	jr	c, 1$
	sbc	hl, de
	ret

; FA -> A, HL: rounded to ten digits
pack:	ld	hl, #FA+4
	ld	a, (hl)
	add	a, #0x50
	daa
	jr	nc, 2$
	ld	b, #5
1$:	inc	hl
	ld	a, (hl)
	add	a, #1
	daa
	ld	(hl), a
	jr	nc, 2$
	djnz	1$
	ld	(hl), #0x10
	ld	hl, #FA+1
	inc	(hl)
2$:	ld	a, (FA+1)
	or	a
	jp	z, zero
	cp	#127
	jp	nc, eovfl
	sub	#0x40
	jp	c, flt
	cp	#5
	jr	nc, flt
	ld	hl, (FA+5)
	ld	c, a
	ld	a, h
	or	l
	jr	nz, flt
	ld	a, c
	ld	de, (FA+7)
	or	a
	jr	nz, 3$
	or	d			; one digit
	or	e
	jr	nz, flt
	ld	a, (FA+9)
	ld	c, a
	and	#15
	jr	nz, flt
	ld	a, c
	rrca
	rrca
	rrca
	rrca
	ld	l, a
	jr	pint
3$:	ld	b, a			; more: B + 1 digits of C D E
	inc	b
	ld	a, (FA+9)
	ld	c, a
	ld	hl, #0
4$:	push	bc
	ld	b, h
	ld	c, l
	add	hl, hl
	add	hl, hl
	add	hl, bc
	add	hl, hl
	pop	bc
	jr	c, flt
	ld	a, c
	rrca
	rrca
	rrca
	rrca
	and	#15
	add	a, l
	ld	l, a
	ld	a, #0
	adc	a, h
	ld	h, a
	jr	c, flt
	ex	de, hl
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	ex	de, hl
	djnz	4$
	ld	a, c
	or	d
	or	e
	jr	nz, flt
	ld	a, h
	add	a, a
	jr	c, pmin
pint:	ld	a, (FA)			; positive or up to -32767
	or	a
	ret	z
	xor	a
	sub	l
	ld	l, a
	sbc	a, a
	sub	h
	ld	h, a
	xor	a
	ret
pmin:	or	l			; -32768 only
	jr	nz, flt
	ld	a, h
	cp	#0x80
	jr	nz, flt
	ld	a, (FA)
	or	a
	jr	z, flt
	xor	a
	ret
zero:	ld	h, a
	ld	l, a
	ret
flt:	ld	hl, #FA+1
	ld	a, (FA)
	or	(hl)
	ld	l, #<(FA+5)
	ld	de, (arp)
	push	de
	ld	(de), a
	inc	de
	ldi
	ldi
	ldi
	ldi
	ldi
	ld	(arp), de
	pop	hl
	ret

; FA = FA +- FB. FB is spoilt
fsub:	ld	a, (FB)
	xor	#0x80
	ld	(FB), a
fadd:	ld	a, (FB+1)
	or	a
	ret	z
	ld	c, a
	ld	a, (FA+1)
	or	a
	jr	nz, 1$
	ld	hl, #FB
	ld	de, #FA
	ld	bc, #10
	ldir
	ret
1$:	sub	c
	jr	nc, 3$
	ld	hl, #FA			; the greater one has to be in FA
	ld	de, #FB
	ld	b, #10
2$:	ld	a, (de)
	ld	c, (hl)
	ld	(hl), a
	ld	a, c
	ld	(de), a
	inc	l
	inc	e
	djnz	2$
	ld	a, (FB+1)
	ld	c, a
	ld	a, (FA+1)
	sub	c
3$:	cp	#16
	ret	nc
	srl	a
	ld	c, a
	jr	nc, 5$
	ld	hl, #FB+9		; one digit to the right
	xor	a
	ld	b, #8
4$:	rrd
	dec	l
	djnz	4$
5$:	ld	a, #<(FB+2)
	add	a, c
	ld	l, a
	ld	h, #>FB
	ld	a, #8
	sub	c
	ld	b, a
	ld	de, #FA+2
	ld	a, (FA)
	ld	c, a
	ld	a, (FB)
	xor	c
	jr	nz, 10$
6$:	ld	a, (de)			; the same sign: the sum (the carry is clear)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	djnz	6$
	ret	nc
	ld	h, d
	ld	l, e
7$:	ld	a, l
	cp	#<(FA+10)
	jr	z, 8$
	ld	a, (hl)
	add	a, #1
	daa
	ld	(hl), a
	inc	l
	jr	c, 7$
	ret
8$:	ld	l, #<(FA+9)
	ld	a, #1
	ld	b, #8
9$:	rrd
	dec	l
	djnz	9$
	inc	(hl)			; (FA+1)
	ret
10$:	or	a			; the difference
11$:	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	djnz	11$
	jr	nc, fnorm
12$:	ld	a, e
	cp	#<(FA+10)
	jr	z, 13$
	ld	a, (de)
	sub	#1
	daa
	ld	(de), a
	inc	e
	jr	c, 12$
	jr	fnorm
13$:	ld	hl, #FA+2		; below 0: the same exponent, FB was the greater one
	ld	b, #8
	or	a
14$:	ld	a, #0
	sbc	a, (hl)
	daa
	ld	(hl), a
	inc	l
	djnz	14$
	ld	a, (FA)
	xor	#0x80
	ld	(FA), a
; the first digit of FA must not be 0
fnorm:	ld	hl, #FA+9
	ld	b, #8
	xor	a
1$:	or	(hl)
	jr	nz, fnor2
	dec	l
	djnz	1$
fzero:	xor	a			; it is 0
	ld	(FA), a
	ld	(FA+1), a
	ret
fnor2:	ld	c, b			; C bytes are in use, the last one at HL
	ld	a, #8
	sub	c
	jr	z, 4$
	push	af
	ld	b, #0
	ld	de, #FA+9
	lddr
	ex	de, hl
	pop	af
	ld	b, a
3$:	ld	(hl), #0
	dec	l
	djnz	3$
	add	a, a
	ld	c, a
	ld	a, (FA+1)
	sub	c
	jr	c, fzero
	jr	z, fzero
	ld	(FA+1), a
4$:	ld	a, (FA+9)
	and	#0xF0
	ret	nz
	ld	hl, #FA+2
	ld	b, #8
5$:	rld
	inc	l
	djnz	5$
	ld	hl, #FA+1
	dec	(hl)
	ret	nz
	jr	fzero

; the library changes itself here: the loops over the digits are written out for eight bytes, the jump at their beginning leaves out what is not
; needed for nb = A
setnb:	push	hl
	ld	hl, #nb
	cp	(hl)
	jr	z, 1$
	ld	(hl), a
	push	af
	inc	a
	ld	(nb1), a
	ld	(ddig1+1), a
	ld	h, a
	ld	a, #8
	sub	h
	add	a, a
	ld	h, a
	add	a, a
	add	a, h			; 6 bytes for each
	ld	(mkt1+1), a
	ld	(madd2+1), a
	ld	(dsub3+1), a
	ld	a, (nb1)		; the last byte
	add	a, #<(pro-1)
	ld	(dsub1+1), a
	add	a, #<(mtab+27-pro)
	ld	(ddig2+1), a
	sub	#9
	ld	(ddig3+1), a
	sub	#9
	ld	(ddig4+1), a
	sub	#9
	ld	(ddig5+1), a
	pop	af
1$:	pop	hl
	ret
; the multiples 1, 2, 4, 8 of the digits of FB: nb + 1 bytes each
mktab:	ld	a, (nb)
	ld	c, a
	ld	b, #0
	ld	a, #<(FB+10)
	sub	c
	ld	l, a
	ld	h, #>FB
	ld	de, #mtab
	ldir
	xor	a
	ld	(de), a
	ld	l, #<mtab
	ld	e, #<(mtab+9)
	call	mkt
	ld	l, #<(mtab+9)
	ld	e, #<(mtab+18)
	call	mkt
	ld	l, #<(mtab+18)
	ld	e, #<(mtab+27)
mkt:	or	a
mkt1:	jr	mkt2
mkt2:
	ld	a, (hl)
	adc	a, a
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (hl)
	adc	a, a
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (hl)
	adc	a, a
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (hl)
	adc	a, a
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (hl)
	adc	a, a
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (hl)
	adc	a, a
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (hl)
	adc	a, a
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (hl)
	adc	a, a
	daa
	ld	(de), a
	inc	l
	inc	e
	ret

; FA = FA * FB
fmul5:	ld	a, #5
	call	setnb
fmul:	ld	a, (FB+1)
	or	a
	jp	z, fzero
	ld	e, a
	ld	a, (FA+1)
	or	a
	ret	z
	ld	l, a
	ld	h, #0
	ld	d, h
	add	hl, de
	ld	de, #-0x40
	add	hl, de
	ld	(tmp), hl		; the exponent
	ld	a, (FA)
	ld	hl, #FB
	xor	(hl)
	ld	(FA), a
	ld	a, (nb)			; the shorter one is taken digit by digit: FA
	ld	b, a
	ld	a, #<(FA+10)
	sub	b
	ld	l, a
	add	a, #10
	ld	e, a
	ld	d, h
11$:	ld	a, (de)
	or	a
	jr	nz, 14$			; FA is not the longer one
	or	(hl)
	jr	nz, 13$
	inc	l
	inc	e
	djnz	11$
13$:	ld	hl, #FA+3
	ld	de, #FB+3
	ld	b, #7
12$:	ld	c, (hl)
	ld	a, (de)
	ld	(hl), a
	ld	a, c
	ld	(de), a
	inc	l
	inc	e
	djnz	12$
14$:	call	mktab
	ld	a, (nb)
	ld	b, a
	inc	b
	xor	a
	ld	hl, #pro
	ld	de, #prl
1$:	ld	(hl), a
	inc	l
	ld	(hl), a
	inc	l
	ld	(de), a
	inc	e
	ld	(de), a
	inc	e
	djnz	1$
	ld	a, (nb)
	ld	b, a
	ld	a, #<(FA+10)
	sub	b
	ld	l, a
	ld	e, #<prl
2$:	ld	a, (hl)
	or	a
	jr	z, 3$
	push	bc
	push	hl
	and	#15
	call	nz, madd
	pop	hl
	ld	a, (hl)
	and	#0xF0
	jr	z, 21$
	push	hl
	rrca
	rrca
	rrca
	rrca
	ld	b, a
	ld	a, e
	add	a, #<(pro-prl)
	ld	e, a
	ld	a, b
	call	madd
	ld	a, e
	add	a, #<(prl-pro)
	ld	e, a
	pop	hl
21$:	pop	bc
3$:	inc	l
	inc	e
	djnz	2$
	ld	a, (nb)			; the odd digits one place down, then both together
	add	a, a
	ld	b, a
	ld	c, a
	add	a, #<prl
	ld	l, a
	xor	a
	rrd				; (the overflow byte)
	dec	l
4$:	rrd
	dec	l
	djnz	4$
	ld	hl, #prl
	ld	de, #pro
	ld	b, c
	or	a
5$:	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	djnz	5$
	ex	de, hl			; the upper 8 bytes
	dec	hl
	ld	de, #FA+9
	ld	bc, #8
	lddr
	ld	hl, (tmp)		; the first digit is always 0
	inc	hl
	inc	hl
	ld	a, h
	or	a
	jr	nz, 7$
	ld	a, l
	cp	#129
	jr	nc, 6$
	cp	#3
	jp	c, fzero
	ld	(FA+1), a
	jp	fnorm
6$:	jp	eovfl
7$:	add	a, a
	jr	nc, 6$
	jp	fzero
; DE += A * the digits of FB. DE is kept
madd:	ld	h, d
	rrca
	ld	b, a
	ld	l, #<mtab
	call	c, madd1
	rrc	b
	ld	l, #<(mtab+9)
	call	c, madd1
	rrc	b
	ld	l, #<(mtab+18)
	call	c, madd1
	rrc	b
	ret	nc
	ld	l, #<(mtab+27)
madd1:	ld	c, e
	or	a
madd2:	jr	madd3
madd3:
	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	e, c
	ret

; FA = FA / FB
fdiv5:	ld	a, #5
	call	setnb
fdiv:	ld	a, (FB+1)
	or	a
	jp	z, ediv0
	ld	e, a
	ld	a, (FA+1)
	or	a
	ret	z
	ld	l, a
	ld	h, #0
	ld	d, h
	or	a
	sbc	hl, de
	ld	de, #0x40
	add	hl, de
	ld	(tmp), hl
	ld	a, (FA)
	ld	hl, #FB
	xor	(hl)
	ld	(FA), a
	call	mktab
	ld	a, (nb)			; the remainder
	ld	c, a
	ld	b, #0
	ld	a, #<(FA+10)
	sub	c
	ld	l, a
	ld	h, #>FA
	ld	de, #pro
	ldir
	xor	a
	ld	(de), a
	ld	hl, #FA+2
	ld	b, #8
1$:	ld	(hl), a
	inc	l
	djnz	1$
	ld	a, (nb1)
	ld	b, a			; pairs of digits
	ld	hl, #FA+9
2$:	push	bc
	push	hl
	call	ddig
	add	a, a
	add	a, a
	add	a, a
	add	a, a
	pop	hl
	ld	(hl), a
	push	hl
	call	ddig
	pop	hl
	or	(hl)
	ld	(hl), a
	dec	l
	pop	bc
	djnz	2$
	ld	hl, (tmp)
	ld	a, h
	or	a
	jr	nz, 4$
	ld	a, l
	cp	#129
	jr	nc, 3$
	or	a
	jp	z, fzero
	ld	(FA+1), a
	jp	fnorm
3$:	jp	eovfl
4$:	add	a, a
	jr	nc, 3$
	jp	fzero
; one digit of the quotient
ddig:	ld	c, #0
	ld	h, #>mtab
	ld	d, h
ddig2:	ld	l, #0
	call	dsub
ddig3:	ld	l, #0
	call	dsub
ddig4:	ld	l, #0
	call	dsub
ddig5:	ld	l, #0
	call	dsub
ddig1:	ld	b, #0			; the next place
	ld	l, #<pro
	xor	a
1$:	rld
	inc	l
	djnz	1$
	ld	a, c
	ret
; C = 2 C, + 1 if the multiple at HL (its last byte) can be taken away from the remainder
dsub:
dsub1:	ld	e, #0
	ld	a, (de)
	cp	(hl)
	jp	c, dsub9
	jr	nz, 2$
	ld	b, l			; the first bytes are the same
1$:	ld	a, e
	cp	#<pro
	jr	z, 3$			; (all of them: the difference is 0)
	dec	e
	dec	l
	ld	a, (de)
	cp	(hl)
	jr	z, 1$
	jp	c, dsub9
3$:	ld	l, b
2$:	ld	a, (nb1)
	dec	a
	ld	b, a
	ld	a, l
	sub	b
	ld	l, a
	ld	e, #<pro
	or	a
dsub3:	jr	dsub4
dsub4:
	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	l
	inc	e
	scf
	rl	c
	ret
dsub9:	sla	c
	ret

; ---- the operators: B, DE = the left one, A, HL = the right one
un2:	push	bc			; both into FA and FB
	push	de
	call	unpb
	pop	hl
	pop	af
	jp	unpa
naddk::	ex	de, hl			; A, HL + the whole number DE
	ld	b, a
	xor	a
nadd::	ld	c, a
	or	b
	jr	nz, 1$
	adc	hl, de
	ret	po			; (A = 0)
	or	a
	sbc	hl, de
	xor	a
	ld	c, a
1$:	ld	a, c
	call	un2
	call	fadd
	jp	pack
nsubk::	ex	de, hl
	ld	b, a
	xor	a
nsub::	ld	c, a
	or	b
	jr	nz, 1$
	ex	de, hl
	sbc	hl, de
	ret	po
	add	hl, de
	ex	de, hl
	xor	a
	ld	c, a
1$:	ld	a, c
	call	un2
	call	fsub
	jp	pack
nneg::	or	a
	jr	nz, 1$
	sub	l
	ld	l, a
	ld	a, #0
	sbc	a, h
	ld	h, a
	cp	#0x80
	ld	a, #0
	ret	nz
	ld	a, l
	or	a
	ld	a, #0
	ret	nz
	call	unpa			; -(-32768)
	xor	a
	ld	(FA), a
	jp	pack
1$:	xor	#0x80			; (the 6 bytes are a copy)
	ld	(hl), a
	ret
nmulk::	ex	de, hl
	ld	b, a
	xor	a
nmul::	ld	c, a
	or	b
	jr	nz, 9$
	push	de
	push	hl
	ld	a, d
	xor	h
	push	af			; the sign
	call	habs
	ex	de, hl
	call	habs
	ld	a, h			; the smaller one goes to BC
	cp	d
	jr	c, 1$
	ex	de, hl
1$:	ld	b, h
	ld	c, l
	ld	hl, #0
	jr	3$
2$:	sla	e
	rl	d
	jr	c, 8$
3$:	srl	b
	rr	c
	jr	nc, 4$
	add	hl, de
	jr	c, 8$
4$:	ld	a, b
	or	c
	jr	nz, 2$
	bit	7, h
	jr	nz, 8$
	pop	af
	pop	de
	pop	de
	add	a, a
	ld	a, #0
	ret	nc
	sub	l
	ld	l, a
	ld	a, #0
	sbc	a, h
	ld	h, a
	xor	a
	ret
8$:	pop	af
	pop	hl
	pop	de
	xor	a
	ld	b, a
	ld	c, a
9$:	ld	a, c
	call	un2
	call	fmul5
	jp	pack
habs:	bit	7, h
	ret	z
hneg:	xor	a
	sub	l
	ld	l, a
	sbc	a, a
	sub	h
	ld	h, a
	ret
ndivk::	ex	de, hl
	ld	b, a
	xor	a
ndiv::	ld	c, a
	or	b
	jr	nz, 9$
	ld	a, h
	or	l
	jp	z, ediv0
	push	de
	push	hl
	ld	a, d
	xor	h
	push	af
	call	habs
	ex	de, hl
	call	habs
	call	udiv			; HL / DE: HL, the remainder DE
	ld	a, d
	or	e
	jr	nz, 8$
	bit	7, h
	jr	nz, 8$
	pop	af
	pop	de
	pop	de
	add	a, a
	ld	a, #0
	ret	nc
	call	hneg
	xor	a
	ret
8$:	pop	af
	pop	hl
	pop	de
	xor	a
	ld	b, a
	ld	c, a
9$:	ld	a, c
	call	un2
	call	fdiv5
	jp	pack
; HL / DE -> HL, the remainder in DE (without signs, below 32769)
udiv:	ld	a, h
	or	a
	jr	nz, 1$
	ld	c, l			; one byte is shorter
	ld	b, #8
	ld	h, a
	ld	l, a
2$:	sla	c
	adc	hl, hl
	sbc	hl, de
	jr	nc, 3$
	add	hl, de
	jr	4$
3$:	inc	c
4$:	djnz	2$
	ex	de, hl
	ld	l, c
	ld	h, #0
	ret
1$:	ld	c, l
	ld	hl, #0
	ld	b, #16
5$:	sla	c
	rla
	adc	hl, hl
	sbc	hl, de
	jr	nc, 6$
	add	hl, de
	jr	7$
6$:	inc	c
7$:	djnz	5$
	ex	de, hl
	ld	h, a
	ld	l, c
	ret
; compares: Z: equal, C: the left one is less; keeps nothing
ncmpk::	ex	de, hl
	ld	b, a
	xor	a
ncmp::	ld	c, a
	or	b
	jr	nz, 1$
	ex	de, hl
	sbc	hl, de
	ret	z			; (no carry)
	ld	a, h
	jp	po, 11$
	cpl
11$:	add	a, a			; carry = less
	ld	a, #1
	inc	a			; not Z, the carry stays
	ret
1$:	ld	a, c
	call	un2
	call	fsub
fsgn:
	ld	a, (FA+1)
	or	a
	ret	z
	ld	a, (FA)
	add	a, a
	ld	a, #1
	inc	a
	ret
; Z: the number is 0 (false)
ntest::	or	h
	or	l
	ret
; flags of a comparison -> -1 or 0
beq::	jr	z, btrue
bfals::	ld	hl, #0
	xor	a
	ret
btrue::	ld	hl, #-1
	xor	a
	ret
bne::	jr	nz, btrue
	jr	bfals
blt::	jr	c, btrue
	jr	bfals
bge::	jr	nc, btrue
	jr	bfals
bgt::	jr	c, bfals
	jr	z, bfals
	jr	btrue
ble::	jr	c, btrue
	jr	z, btrue
	jr	bfals
nnot::	or	h
	or	l
	jr	z, btrue
	jr	bfals
; bit operations
nband::	call	toi2
	ld	a, h
	and	d
	ld	h, a
	ld	a, l
	and	e
	ld	l, a
	xor	a
	ret
nbor::	call	toi2
	ld	a, h
	or	d
	ld	h, a
	ld	a, l
	or	e
	ld	l, a
	xor	a
	ret
nbnot::	call	toint
	ld	a, l
	cpl
	ld	l, a
	ld	a, h
	cpl
	ld	h, a
	xor	a
	ret
toi2:	call	toint
	ld	a, b
	ex	de, hl
	push	de
	call	toint
	pop	de
	ret
; A, HL -> HL without the fraction; 32768 ... 65535 are taken, too (addresses). Keeps BC, DE
toint::	or	a
	ret	z
	push	bc
	push	de
	call	unpa
	ld	a, (FA+1)
	sub	#0x40
	ld	hl, #0
	jr	c, 9$
	cp	#5
	jp	nc, eunexp
	ld	b, a
	inc	b
	ld	de, (FA+7)
	ld	a, (FA+9)
	ld	c, a
1$:	push	bc
	ld	b, h
	ld	c, l
	add	hl, hl
	add	hl, hl
	add	hl, bc
	add	hl, hl
	pop	bc
	jp	c, eunexp
	ld	a, c
	rrca
	rrca
	rrca
	rrca
	and	#15
	add	a, l
	ld	l, a
	ld	a, #0
	adc	a, h
	ld	h, a
	jp	c, eunexp
	ex	de, hl
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	add	hl, hl
	rl	c
	ex	de, hl
	djnz	1$
	ld	a, (FA)
	or	a
	jr	z, 9$
	bit	7, h
	jp	nz, eunexp
	call	hneg
9$:	pop	de
	pop	bc
	xor	a
	ret
; ---- functions of numbers
nsgn::	ld	c, a
	or	h
	or	l
	ret	z
	ld	a, c
	or	a
	jr	nz, 1$
	ld	a, h
1$:	add	a, a
	jp	c, btrue
	ld	hl, #1
	xor	a
	ret
nabs::	or	a
	jr	nz, 1$
	bit	7, h
	ret	z
	jp	nneg
1$:	res	7, (hl)
	and	#0x7F
	ret
nip::	or	a
	ret	z
	call	unpa
	call	fip
	jp	pack
nfp::	or	a
	jp	z, bfals
	push	af
	push	hl
	call	nip
	pop	de
	pop	bc
	jp	nsub
nint::	or	a
	ret	z
	call	unpa
	call	ffloor
	jp	pack
nceil::	or	a
	ret	z
	call	unpa
	call	fneg
	call	ffloor
	jp	fnegp
; FA without the fraction: A = 0 when there was none
fip:	ld	a, (FA+1)
	sub	#0x40
	jr	nc, 1$
	ld	a, (FA+1)
	or	a
	ret	z
	call	fzero
	inc	a
	ret
1$:	cp	#15
	jr	c, 2$
	xor	a
	ret
2$:	inc	a			; the digits that stay
	ld	c, a
	srl	a
	ld	b, a
	ld	a, #<(FA+9)
	sub	b
	ld	l, a
	ld	h, #>FA
	ld	b, #0			; what was there
	bit	0, c
	jr	z, 3$
	ld	a, (hl)
	ld	c, a
	and	#15
	ld	b, a
	ld	a, c
	and	#0xF0
	ld	(hl), a
	dec	l
3$:	ld	a, l
	cp	#<(FA+1)
	jr	z, 4$
	ld	a, (hl)
	or	b
	ld	b, a
	ld	(hl), #0
	dec	l
	jr	3$
4$:	ld	a, b
	or	a
	ret
ffloor:	ld	a, (FA)
	push	af
	call	fip
	or	a
	pop	bc
	ret	z
	bit	7, b
	ret	z
	ld	hl, #kone
	call	ldcb
	ld	a, #0x80
	ld	(FB), a
	jp	fadd
; a constant (sign and exponent, 7 bytes of digits) at HL -> FB
ldcb::	ld	de, #FB
ldc:	ld	a, (hl)
	and	#0x80
	ld	(de), a
	inc	de
	ld	a, (hl)
	and	#0x7F
	ld	(de), a
	inc	de
	xor	a
	ld	(de), a
	inc	de
	inc	hl
	ld	bc, #7
	ldir
	ret
kone:	.db	0x40, 0, 0, 0, 0, 0, 0, 0x10
khalf:	.db	0x3F, 0, 0, 0, 0, 0, 0, 0x50
; two arguments: the first one has been pushed (PUSH HL, PUSH AF), the second one is in A, HL. -> B, DE the first one
arg2:	pop	ix
	pop	iy			; (the caller of the function)
	pop	bc
	pop	de
	push	iy
	jp	(ix)
nmin::	call	arg2
	call	nmm
	jr	nc, mmr
	jr	mml
nmax::	call	arg2
	call	nmm
	jr	c, mmr
mml:	pop	hl			; the right one is dropped
	pop	hl
	pop	hl
	pop	af
	ret
mmr:	pop	af
	pop	hl
	pop	de
	pop	de
	ret
nmm:	pop	ix
	push	bc
	push	de
	push	hl
	push	af
	push	ix
	jp	ncmp
; mmr/mml: the stack: A, HL of the right one, HL, A of the left one
nmod::	call	arg2
	ld	c, a
	or	b
	jr	nz, 1$
	or	h
	or	l
	jp	z, emod
	push	hl
	push	de
	call	habs
	ex	de, hl
	call	habs
	call	udiv
	ex	de, hl			; the remainder, with the sign of the left one
	pop	de
	bit	7, d
	call	nz, hneg
	pop	de
	ld	a, h			; and another sign than the right one: + the right one
	or	l
	jp	z, bfals
	ld	a, h
	xor	d
	add	a, a
	ld	a, #0
	ret	nc
	add	hl, de
	ret
1$:	push	hl			; a - b * INT(a / b)
	ld	a, c
	push	af
	push	de
	push	bc
	ld	a, c
	or	h
	or	l
	jp	z, emod
	ld	a, c
	call	ndiv
	call	nint
	jr	modr
nrem::	call	arg2
	push	hl
	push	af
	push	de
	push	bc
	ld	c, a
	or	h
	or	l
	jp	z, emod
	ld	a, c
	call	ndiv
	call	nip
modr:	ex	de, hl
	ld	b, a
	pop	hl			; a
	ld	(tmp2), hl
	pop	hl
	ld	(tmp3), hl
	pop	af			; b
	pop	hl
	call	nmul
	ld	bc, (tmp2)
	ld	de, (tmp3)
	jp	nsub
; ROUND(x, n), TRUNCATE(x, n)
ntrun::	call	arg2
	call	rarg
	push	bc
	call	fip
	jr	rend
nround::
	call	arg2
	call	rarg
	push	bc
	ld	hl, #khalf
	call	ldcb
	call	fadd
	call	ffloor
rend:	pop	bc
	ld	a, (FA+1)
	or	a
	jr	z, 1$
	sub	c
	ld	(FA+1), a
1$:	jp	pack
rarg:	call	toint
	ld	c, l
	ex	de, hl
	ld	a, b
	push	bc
	call	unpa
	pop	bc
	ld	a, (FA+1)
	or	a
	ret	z
	add	a, c
	ld	(FA+1), a
	cp	#0x4A			; all the ten digits are before the point: nothing to do
	ret	c
	cp	#0xC0
	jr	nc, 2$			; (far below)
	pop	hl
	ld	a, (FA+1)
	sub	c
	ld	(FA+1), a
	jp	pack
2$:	jp	fzero

; ---- square root: digit by digit (5 x - (05 + 15 + 25 ...))
nsqr::	call	unpa
	call	fsqr
	jp	pack
fsqr:	ld	a, (FA+1)
	or	a
	ret	z
	ld	b, a
	ld	a, (FA)
	or	a
	jp	nz, esqr
	ld	hl, #pro		; the remainder: 9 bytes, the last one is the first two digits
	ld	(hl), a
	inc	hl
	ex	de, hl
	ld	hl, #FA+2
	push	bc
	ld	bc, #8
	ldir
	pop	bc
	ld	a, b
	rra
	push	af			; (even: one more digit)
	ld	c, #1
	jr	c, 1$			; (40h + e is odd: e is odd)
	inc	c
1$:	ld	hl, #pro+8
	xor	a
	ld	b, #9
2$:	rrd
	dec	hl
	djnz	2$
	dec	c
	jr	nz, 1$
	pop	af
	ld	a, (FA+1)
	add	a, #0x40		; (0x40 + e) -> 0x40 + e / 2, down
	rra
	ld	(FA+1), a
	ld	hl, #pro		; * 5
	ld	de, #prl
	ld	bc, #9
	ldir
	call	3$
	call	3$
	ld	hl, #prl
	ld	de, #pro
	ld	b, #9
	or	a
21$:	ld	a, (de)
	adc	a, (hl)
	daa
	ld	(de), a
	inc	hl
	inc	de
	djnz	21$
	jr	4$
3$:	ld	hl, #pro
	ld	b, #9
	or	a
31$:	ld	a, (hl)
	adc	a, a
	daa
	ld	(hl), a
	inc	hl
	djnz	31$
	ret
4$:	ld	hl, #prl
	ld	b, #9
	xor	a
41$:	ld	(hl), a
	inc	hl
	djnz	41$
	ld	c, #1			; the digit in work: its number
5$:	ld	a, c			; the 5 behind it
	inc	a
	call	dpos
	ld	a, (hl)
	or	#0x55
	and	e
	ld	d, a
	ld	a, e
	cpl
	and	(hl)
	or	d
	ld	(hl), a
	ld	a, #1
	ld	(cnt), a
6$:	push	bc
	ld	hl, #prl+8
	ld	de, #pro+8
	ld	b, #9
61$:	ld	a, (de)
	cp	(hl)
	jr	nz, 62$
	dec	hl
	dec	de
	djnz	61$
	or	a
62$:	jr	c, 7$
	ld	hl, #prl
	ld	de, #pro
	ld	b, #9
	or	a
63$:	ld	a, (de)
	sbc	a, (hl)
	daa
	ld	(de), a
	inc	hl
	inc	de
	djnz	63$
	pop	bc
	ld	a, c
	call	dpos
	ld	a, #0x11
	and	e
	add	a, (hl)
	ld	(hl), a
	jr	6$
7$:	pop	bc
	ld	a, c
	inc	a
	call	dpos
	ld	a, e
	cpl
	and	(hl)
	ld	(hl), a
	ld	hl, #pro
	ld	b, #9
	xor	a
71$:	rld
	inc	hl
	djnz	71$
	inc	c
	ld	a, c
	cp	#16
	jr	nz, 5$
	ld	hl, #prl		; the digits 1 ... 15
	ld	b, #9
	xor	a
8$:	rld
	inc	hl
	djnz	8$
	ld	hl, #prl+1
	ld	de, #FA+2
	ld	bc, #8
	ldir
	ret
; the digit A (0 = the first one) of prl: HL, the mask E
dpos:	ld	e, #0xF0
	srl	a
	jr	nc, 1$
	ld	e, #0x0F
1$:	neg
	add	a, #<(prl+8)
	ld	l, a
	ld	h, #>prl
	ret

; ---- series: FA = ((c0 * FC + c1) * FC + ...), HL = the coefficients, B of them
poly:	push	bc
	ld	de, #FA
	call	ldc
	pop	bc
1$:	dec	b
	ret	z
	push	bc
	push	hl
	call	mulc
	pop	hl
	call	ldcb
	push	hl
	call	fadd
	pop	hl
	pop	bc
	jr	1$
mulc:	ld	hl, #FC
mulm:	ld	de, #FB
	call	cp10
	jp	fmul
cpac:	ld	hl, #FA			; FC = FA
	ld	de, #FC
cp10:	ld	bc, #10
	ldir
	ret
cpad:	ld	hl, #FA
	ld	de, #FD
	jr	cp10
; FA with a constant
kmul:	call	ldcb
	jp	fmul
kadd:	call	ldcb
	jp	fadd
ksub:	call	ldcb
	jp	fsub
kdiv:	call	ldcb
	jp	fdiv
prec:	ld	a, #7
	jp	setnb
; FA = FB / FA
rdiv:	ld	hl, #FA
	ld	de, #FB
	ld	b, #10
1$:	ld	a, (de)
	ld	c, (hl)
	ld	(hl), a
	ld	a, c
	ld	(de), a
	inc	l
	inc	e
	djnz	1$
	jp	fdiv
finv:	ld	hl, #kone
	call	ldcb
	jr	rdiv

nexp::	call	unpa
	call	fexp
	jp	pack
fexp:	call	prec
	ld	a, (FA+1)
	or	a
	jp	z, fone
	cp	#0x43
	jr	c, 0$
	ld	a, (FA)
	or	a
	jp	z, eovfl
	jp	fzero
0$:	call	cpad			; x
	ld	hl, #kil10
	call	kmul
	call	ffloor
	call	f2i			; HL = the power of 10
	push	hl
	ld	hl, #kln10
	call	kmul
	call	rsubd			; x - n ln 10
	pop	hl
	ld	c, #0
1$:	ld	a, (FA+1)		; down to 0.35: - ln 2
	cp	#0x40
	jr	nc, 2$
	cp	#0x3F
	jr	c, 3$
	ld	a, (FA+9)
	cp	#0x35
	jr	c, 3$
2$:	ld	a, (FA)
	or	a
	jr	nz, 3$
	push	hl
	push	bc
	ld	hl, #kln2
	call	ksub
	pop	bc
	pop	hl
	inc	c
	jr	1$
3$:	push	hl
	push	bc
	call	cpac
	ld	hl, #texp
	ld	b, #12
	call	poly
	pop	bc
4$:	dec	c
	jp	m, 5$
	push	bc
	ld	hl, #FA
	ld	de, #FB
	call	cp10
	call	fadd
	pop	bc
	jr	4$
5$:	pop	de			; * 10 ^ n
	ld	a, d
	inc	a
	jr	z, 6$
	dec	a
	jp	nz, eovfl
6$:	ld	a, (FA+1)
	ld	l, a
	ld	h, #0
	add	hl, de
	ld	a, h
	or	a
	jp	m, fzero
	ld	a, l
	cp	#127
	jp	nc, eovfl
	or	a
	jp	z, fzero
	ld	(FA+1), a
	ret
fone:	ld	hl, #kone
	ld	de, #FA
	jp	ldc
; FA (without a fraction, small) -> HL, FA stays
f2i:	ld	hl, #FA
	ld	de, #FC
	call	cp10
	ld	hl, (arp)
	push	hl
	call	pack
	pop	de
	ld	(arp), de
	call	toint
	push	hl
	ld	hl, #FC
	ld	de, #FA
	call	cp10
	pop	hl
	ret
rsubd:	ld	hl, #FD			; FA = FD - FA
	ld	de, #FB
	call	cp10
	call	fsub
	ld	a, (FA)
	xor	#0x80
	ld	(FA), a
	ret

nlog::	call	unpa
	call	flog
	jp	pack
nlog10::
	call	unpa
	call	flog
	ld	hl, #kil10
	jr	klp
nlog2::	call	unpa
	call	flog
	ld	hl, #kil2
klp:	call	kmul
	jp	pack
flog:	call	prec
	ld	a, (FA+1)
	or	a
	jp	z, elog
	ld	c, a
	ld	a, (FA)
	or	a
	jp	nz, elog
	ld	a, c
	cp	#0x3F			; 0.7071 ... 1: as it is
	jr	nz, 1$
	ld	a, (FA+9)
	cp	#0x71
	jr	c, 1$
	ld	hl, #0
	ld	c, l
	jr	4$
1$:	ld	l, c			; e
	ld	h, #0
	ld	de, #-0x40
	add	hl, de
	ld	a, #0x40
	ld	(FA+1), a
	ld	c, #0
2$:	ld	a, (FA+9)		; down to 1.41: / 2
	cp	#0x14
	jr	c, 4$
	push	hl
	push	bc
	ld	hl, #khalf
	call	kmul
	pop	bc
	pop	hl
	inc	c
	ld	a, (FA+1)
	cp	#0x40
	jr	z, 2$
4$:	push	hl
	push	bc
	call	cpad
	ld	hl, #kone		; z = (x - 1) / (x + 1)
	call	kadd
	call	cpac
	ld	hl, #FD
	ld	de, #FA
	call	cp10
	ld	hl, #kone
	call	ksub
	ld	hl, #FC
	ld	de, #FB
	call	cp10
	call	fdiv
	call	cpad
	call	sqrc
	ld	hl, #tlog
	ld	b, #8
	call	poly
	call	muld
	ld	hl, #FA
	ld	de, #FB
	call	cp10
	call	fadd
	call	cpad
	pop	bc
	ld	l, c
	ld	h, #0
	ld	de, #FA
	call	itof
	ld	hl, #kln2
	call	kmul
	call	addd
	call	cpad
	pop	hl
	ld	de, #FA
	call	itof
	ld	hl, #kln10
	call	kmul
addd:	ld	hl, #FD
	ld	de, #FB
	call	cp10
	jp	fadd
muld:	ld	hl, #FD
	jp	mulm
; FC = FA * FA
sqrc:	ld	hl, #FA
	call	mulm
	jp	cpac

; ---- x ^ y
npow::	ld	c, a
	or	a
	jr	nz, 5$
	bit	7, h			; a whole exponent
	jr	z, 1$
	push	bc
	push	de
	call	hneg
	xor	a
	pop	de
	pop	bc
	ld	c, a
	call	npow
	call	unpa
	call	prec
	call	finv
	jp	pack
1$:	ld	a, h
	or	a
	jr	nz, 5$
	ld	a, l
	or	a
	jr	nz, 2$
	inc	l
	xor	a
	ret
2$:	push	hl
	ld	a, b
	ex	de, hl
	call	unpa
	call	prec
	call	cpac			; the squares
	pop	bc
3$:	srl	c			; until the first 1
	jr	c, 4$
	push	bc
	ld	hl, #FC
	ld	de, #FA
	call	cp10
	call	sqrc
	pop	bc
	jr	3$
4$:	push	bc
	call	cpad
	pop	bc
41$:	ld	a, c
	or	a
	jr	z, 45$
	push	bc
	ld	hl, #FC
	ld	de, #FA
	call	cp10
	call	sqrc
	pop	bc
	srl	c
	jr	nc, 41$
	push	bc
	call	muld
	call	cpad
	pop	bc
	jr	41$
45$:	ld	hl, #FD
	ld	de, #FA
	call	cp10
	jp	pack
5$:	push	hl			; exp(y * ln x)
	push	bc
	ld	a, b
	ex	de, hl
	call	unpa
	ld	a, (FA+1)
	or	a
	jr	z, 9$
	ld	a, (FA)
	or	a
	jp	nz, epow
	call	flog
	pop	bc
	pop	hl
	ld	a, c
	call	unpb
	call	fmul
	call	fexp
	jp	pack
9$:	pop	bc
	pop	hl
	xor	a
	ld	l, a
	ld	h, a
	ret

; ---- angles
nsin::	call	ftrig
	jr	ncos1
ncos::	call	ftrig
	inc	a
	bit	0, a
ncos1:	push	af
	jr	z, 1$
	call	fcos
	jr	3$
1$:	call	fsin
3$:	pop	af
	bit	1, a
	jp	z, pack
fnegp:	call	fneg
	jp	pack
fneg:	ld	a, (FA)
	xor	#0x80
	ld	(FA), a
	ret
nsec::	call	ncos
	jr	nrec
ncsc::	call	nsin
	jr	nrec
ncot::	call	ntan
nrec:	ld	b, #0
	ld	de, #1
	jp	ndiv
ntan::	call	ftrig
	push	af
	call	fsin
	ld	hl, #FA
	ld	de, #lbuf		; (FD holds r)
	call	cp10
	call	fcos
	pop	af
	push	af
	bit	0, a
	jr	nz, 1$
	ld	hl, #lbuf
	ld	de, #FB
	call	cp10
	call	rdiv
	jr	2$
1$:	ld	hl, #lbuf
	ld	de, #FB
	call	cp10
	call	fdiv
	call	fneg
2$:	pop	af
	jp	pack
; the angle A, HL: FD = r (-45 ... 45 degrees), FC = r * r, A = the quadrant, Z: an even one
ftrig:	call	unpa
	call	prec
	call	todeg
	call	cpad
	ld	hl, #ki2pi
	call	kmul
	ld	hl, #khalf
	call	kadd
	call	ffloor
	ld	a, (FA+1)
	cp	#0x44
	jp	nc, eunexp
	call	f2i
	push	hl
	ld	hl, #FA
	ld	de, #lbuf
	call	cp10
	ld	hl, #kp1		; - n * pi / 2 in two parts
	call	kmul
	call	rsubd
	call	cpad
	ld	hl, #lbuf
	ld	de, #FA
	call	cp10
	ld	hl, #kp2
	call	kmul
	call	rsubd
	call	cpad
	call	sqrc
	pop	hl
	ld	a, l
	and	#3
	bit	0, a
	ret
; degrees -> radians when they are in use
todeg:	ld	a, (opdg)
	or	a
	ret	z
	ld	hl, #krad
	jp	kmul
frdeg:	ld	a, (opdg)
	or	a
	ret	z
	ld	hl, #kdeg
	jp	kmul
fsin:	ld	hl, #tsin
	ld	b, #7
	call	poly
	jp	muld
fcos:	ld	hl, #tcos
	ld	b, #8
	jp	poly
natn::	call	unpa
	call	prec
	call	fatn
rang:	call	frdeg
	jp	pack
fatn:	ld	a, (FA)
	push	af
	xor	a
	ld	(FA), a
	ld	a, (FA+1)
	cp	#0x40			; above 1: pi / 2 - atn(1 / x)
	jr	c, 1$
	call	finv
	call	fatn1
	ld	hl, #kpi2
	call	ldcb
	call	fsub
	call	fneg
	jr	fatn9
1$:	call	fatn1
fatn9:	pop	af
	or	a
	ret	z
	jp	fneg
fatn1:	ld	c, #0			; above 0.268: pi / 6 + ...
	ld	a, (FA+1)
	cp	#0x3F
	jr	c, 2$
	jr	nz, 11$
	ld	a, (FA+9)
	cp	#0x27
	jr	c, 2$
11$:	call	cpad
	ld	hl, #ksq3
	call	kadd
	call	cpac
	ld	hl, #FD
	ld	de, #FA
	call	cp10
	ld	hl, #ksq3
	call	kmul
	ld	hl, #kone
	call	ksub
	ld	hl, #FC
	ld	de, #FB
	call	cp10
	call	fdiv
	ld	c, #1
2$:	push	bc
	call	cpad
	call	sqrc
	ld	hl, #tatn
	ld	b, #11
	call	poly
	call	muld
	pop	bc
	dec	c
	ret	nz
	ld	hl, #kpi6
	jp	kadd
nasin::	call	fasin
	jp	rang
nacos::	call	fasin
	ld	hl, #kpi2
	call	ksub
	call	fneg
	jp	rang
fasin:	call	unpa
	call	prec
	call	cpad
	ld	hl, #kone		; 1 - x * x = (1 - x) * (1 + x)
	call	kadd
	call	cpac
	ld	hl, #FD
	ld	de, #FA
	call	cp10
	ld	hl, #kone
	call	ksub
	call	fneg
	call	mulc
	ld	a, (FA)
	or	a
	jp	nz, easin
	call	fsqr
	ld	a, (FA+1)
	or	a
	jr	z, 1$
	ld	hl, #FD
	ld	de, #FB
	call	cp10
	call	rdiv
	jp	fatn
1$:	ld	hl, #kpi2
	ld	de, #FA
	call	ldc
	ld	a, (FD)
	ld	(FA), a
	ret
; ANGLE(x, y)
nangle::
	call	arg2
	push	bc
	push	de
	ld	c, a
	or	h
	or	l
	ld	a, c
	jr	nz, nang2
	pop	de			; y = 0: 0 or pi
	pop	bc
	ld	a, b
	or	a
	ld	a, (de)
	jr	nz, 1$
	ld	a, d
1$:	add	a, a
	jp	nc, bfals
npi1:	ld	hl, #kpi2
	ld	de, #FA
	call	ldc
	ld	hl, #kpi2
	call	kadd
	jp	rang
nang2:	pop	de
	pop	bc
	push	bc
	push	de
	push	hl
	push	af
	call	un2			; FA = x, FB = y
	call	prec
	call	fdiv			; pi / 2 - atn(x / y), below: -pi / 2 ...
	call	fatn
	call	fneg
	pop	bc
	pop	hl
	ld	a, b
	or	a
	ld	a, (hl)
	jr	nz, 3$
	ld	a, h
3$:	pop	de
	pop	de
	add	a, a
	ld	hl, #kpi2
	jr	c, 4$
	call	kadd
	jp	rang
4$:	call	ksub
	jp	rang
nrad::	call	unpa
	call	prec
	ld	hl, #krad
	jp	klp
ndeg::	call	unpa
	call	prec
	ld	hl, #kdeg
	jp	klp
nsinh::	call	fhyp
	call	fsub
	jr	nhalf
ncosh::	call	fhyp
	call	fadd
nhalf:	ld	hl, #khalf
	jp	klp
ntanh::	call	fhyp
	call	fsub
	ld	hl, #FA
	ld	de, #lbuf
	call	cp10
	ld	hl, #FC
	ld	de, #FA
	call	cp10
	ld	hl, #FD
	ld	de, #FB
	call	cp10
	call	fadd
	ld	hl, #lbuf
	ld	de, #FB
	call	cp10
	call	rdiv
	jp	pack
; FA = exp(x), FB = exp(-x); also in FC and FD
fhyp:	call	unpa
	call	fexp
	call	cpad
	call	finv
	call	cpad2
	ret
cpad2:	ld	hl, #FD			; FA = exp(-x), FD = exp(x)
	ld	de, #FC
	call	cp10
	call	cpad
	ld	hl, #FC
	ld	de, #FA
	call	cp10
	ld	hl, #FD
	ld	de, #FB
	jp	cp10
kln2:	.db	0x3F, 0x95, 0x59, 0x05, 0x18, 0x47, 0x31, 0x69
kln10:	.db	0x40, 0x40, 0x99, 0x92, 0x50, 0x58, 0x02, 0x23
kil10:	.db	0x3F, 0x25, 0x03, 0x19, 0x48, 0x94, 0x42, 0x43
kil2:	.db	0x40, 0x90, 0x88, 0x40, 0x50, 0x69, 0x42, 0x14
kp1:	.db	0x40, 0x00, 0x00, 0x00, 0x60, 0x79, 0x70, 0x15
kp2:	.db	0x39, 0x23, 0x19, 0x66, 0x89, 0x94, 0x67, 0x32
ki2pi:	.db	0x3F, 0x58, 0x67, 0x23, 0x77, 0x19, 0x66, 0x63
kpi2:	.db	0x40, 0x49, 0x79, 0x26, 0x63, 0x79, 0x70, 0x15
kpi6:	.db	0x3F, 0x30, 0x98, 0x55, 0x77, 0x98, 0x35, 0x52
ksq3:	.db	0x40, 0x89, 0x56, 0x07, 0x08, 0x05, 0x32, 0x17
kt15:	.db	0x3F, 0x12, 0x31, 0x24, 0x19, 0x49, 0x79, 0x26
ksq2:	.db	0x40, 0x31, 0x37, 0x62, 0x35, 0x21, 0x14, 0x14
ksqh:	.db	0x3F, 0x55, 0x86, 0x11, 0x78, 0x06, 0x71, 0x70
krad:	.db	0x3E, 0x43, 0x99, 0x51, 0x92, 0x32, 0x45, 0x17
kdeg:	.db	0x41, 0x82, 0x30, 0x51, 0x79, 0x57, 0x29, 0x57
ktwo:	.db	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20
kfive:	.db	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x50
texp:	.db	0x38, 0x42, 0x54, 0x38, 0x08, 0x21, 0x05, 0x25
	.db	0x39, 0x86, 0x39, 0x22, 0x19, 0x73, 0x55, 0x27
	.db	0x3A, 0x86, 0x39, 0x22, 0x19, 0x73, 0x55, 0x27
	.db	0x3B, 0x87, 0x15, 0x30, 0x87, 0x15, 0x80, 0x24
	.db	0x3C, 0x70, 0x12, 0x84, 0x69, 0x12, 0x84, 0x19
	.db	0x3D, 0x89, 0x88, 0x88, 0x88, 0x88, 0x88, 0x13
	.db	0x3D, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x83
	.db	0x3E, 0x67, 0x66, 0x66, 0x66, 0x66, 0x66, 0x41
	.db	0x3F, 0x67, 0x66, 0x66, 0x66, 0x66, 0x66, 0x16
	.db	0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x50
	.db	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10
	.db	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10
tsin:	.db	0x36, 0x22, 0x68, 0x83, 0x43, 0x90, 0x05, 0x16
	.db	0xB8, 0x42, 0x54, 0x38, 0x08, 0x21, 0x05, 0x25
	.db	0x3A, 0x86, 0x39, 0x22, 0x19, 0x73, 0x55, 0x27
	.db	0xBC, 0x70, 0x12, 0x84, 0x69, 0x12, 0x84, 0x19
	.db	0x3D, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x83
	.db	0xBF, 0x67, 0x66, 0x66, 0x66, 0x66, 0x66, 0x16
	.db	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10
tcos:	.db	0xB5, 0x30, 0x77, 0x59, 0x45, 0x07, 0x47, 0x11
	.db	0x37, 0x68, 0x78, 0x98, 0x56, 0x67, 0x87, 0x20
	.db	0xB9, 0x86, 0x39, 0x22, 0x19, 0x73, 0x55, 0x27
	.db	0x3B, 0x87, 0x15, 0x30, 0x87, 0x15, 0x80, 0x24
	.db	0xBD, 0x89, 0x88, 0x88, 0x88, 0x88, 0x88, 0x13
	.db	0x3E, 0x67, 0x66, 0x66, 0x66, 0x66, 0x66, 0x41
	.db	0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x50
	.db	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10
tatn:	.db	0x3E, 0x48, 0x90, 0x61, 0x47, 0x90, 0x61, 0x47
	.db	0xBE, 0x68, 0x73, 0x94, 0x78, 0x15, 0x63, 0x52
	.db	0x3E, 0x65, 0x17, 0x41, 0x29, 0x35, 0x82, 0x58
	.db	0xBE, 0x67, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66
	.db	0x3E, 0x77, 0x30, 0x92, 0x76, 0x30, 0x92, 0x76
	.db	0xBE, 0x91, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
	.db	0x3F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11
	.db	0xBF, 0x14, 0x57, 0x28, 0x14, 0x57, 0x28, 0x14
	.db	0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20
	.db	0xBF, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33
	.db	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10
tlog:	.db	0x3E, 0x67, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66
	.db	0x3E, 0x77, 0x30, 0x92, 0x76, 0x30, 0x92, 0x76
	.db	0x3E, 0x91, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
	.db	0x3F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11
	.db	0x3F, 0x14, 0x57, 0x28, 0x14, 0x57, 0x28, 0x14
	.db	0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20
	.db	0x3F, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33
	.db	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10

;======== numbers as text, texts ======================================
; A, HL -> nbuf+1: length, characters. HL = nbuf+1
ntos:	ld	de, #nbuf+2
	or	a
	jp	nz, 20$
	bit	7, h
	jr	z, 1$
	ld	a, #'-'
	ld	(de), a
	inc	de
	call	hneg
1$:	ld	a, e
	ld	(tmp), a
	ld	bc, #-10000
	call	10$
	ld	bc, #-1000
	call	10$
	ld	bc, #-100
	call	10$
	ld	bc, #-10
	call	10$
	ld	a, l
	add	a, #'0'
	ld	(de), a
	inc	de
99$:	ld	hl, #nbuf+2
	ld	a, e
	sub	l
	dec	hl
	ld	(hl), a
	ret
10$:	ld	a, #'0'-1
11$:	inc	a
	add	hl, bc
	jr	c, 11$
	sbc	hl, bc
	cp	#'0'
	jr	nz, 12$
	ld	a, (tmp)		; no 0 at the beginning
	cp	e
	ret	z
	ld	a, #'0'
12$:	ld	(de), a
	inc	de
	ret
20$:	ld	c, a
	add	a, a
	jr	nc, 21$
	ld	a, #'-'
	ld	(de), a
	inc	de
21$:	ld	a, c
	and	#0x7F
	sub	#0x40
	push	af			; the exponent
	push	de
	ld	de, #5
	add	hl, de
	ld	de, #quo		; the digits
	ld	b, e
	ld	b, #5
22$:	ld	a, (hl)
	rrca
	rrca
	rrca
	rrca
	and	#15
	add	a, #'0'
	ld	(de), a
	inc	de
	ld	a, (hl)
	and	#15
	add	a, #'0'
	ld	(de), a
	inc	de
	dec	hl
	djnz	22$
	ld	b, #11			; B = digits without the zeros of the end
23$:	dec	b
	dec	de
	ld	a, (de)
	cp	#'0'
	jr	z, 23$
	pop	de
	pop	af
	ld	c, a
	ld	hl, #quo
	or	a
	jp	m, 30$
	cp	#10
	jr	nc, 40$
	inc	c			; C digits before the point
24$:	ld	a, b
	or	a
	jr	z, 25$
	ld	a, (hl)
	inc	hl
	ld	(de), a
	inc	de
	dec	b
	jr	26$
25$:	ld	a, #'0'
	ld	(de), a
	inc	de
26$:	dec	c
	jr	nz, 24$
	ld	a, b
	or	a
	jr	z, 99$
27$:	ld	a, #'.'
	ld	(de), a
	inc	de
28$:	ld	a, (hl)
	inc	hl
	ld	(de), a
	inc	de
	djnz	28$
	jp	99$
30$:	ld	a, b			; n - 1 - e <= 10: .000ddd
	dec	a
	sub	c
	cp	#11
	jr	nc, 40$
	ld	a, #'.'
	ld	(de), a
	inc	de
31$:	inc	c
	jr	z, 28$
	ld	a, #'0'
	ld	(de), a
	inc	de
	jr	31$
40$:	ld	a, (hl)			; d.dddE+-xx
	inc	hl
	ld	(de), a
	inc	de
	dec	b
	jr	z, 42$
	ld	a, #'.'
	ld	(de), a
	inc	de
41$:	ld	a, (hl)
	inc	hl
	ld	(de), a
	inc	de
	djnz	41$
42$:	ld	a, #'E'
	ld	(de), a
	inc	de
	ld	a, c
	or	a
	jp	p, 43$
	neg
	ld	c, a
	ld	a, #'-'
	ld	(de), a
	inc	de
	ld	a, c
43$:	ld	b, #'0'-1
44$:	inc	b
	sub	#10
	jr	nc, 44$
	add	a, #'0'+10
	ex	de, hl
	ld	(hl), b
	inc	hl
	ld	(hl), a
	inc	hl
	ex	de, hl
	jp	99$

; B characters at HL -> A, HL = the number; DE = the first character that does not belong to it, B characters are left.
; Carry: there is no number
ston:	call	skips
	xor	a
	ld	(tmp), a		; 1 = negative
	ld	(tmp+1), a		; digits seen (bit 0), point seen (bit 1)
	ld	a, b
	or	a
	jr	z, 1$
	ld	a, (hl)
	cp	#'+'
	jr	z, 2$
	cp	#'-'
	jr	nz, 1$
	ld	a, #0x80
	ld	(tmp), a
2$:	inc	hl
	dec	b
1$:	ex	de, hl			; DE = the text
	push	bc
	ld	hl, #FA+1
	ld	b, #9
	xor	a
3$:	ld	(hl), a
	inc	hl
	djnz	3$
	pop	bc
	ld	c, #0			; exponent + 1 of the first digit
	ld	hl, #0			; H = digits stored
4$:	ld	a, b
	or	a
	jr	z, 10$
	ld	a, (de)
	cp	#'.'
	jr	nz, 5$
	ld	a, (tmp+1)
	bit	1, a
	jr	nz, 10$
	or	#2
	ld	(tmp+1), a
	jr	8$
5$:	sub	#'0'
	jr	c, 10$
	cp	#10
	jr	nc, 10$
	ld	l, a
	ld	a, (tmp+1)
	or	#1
	ld	(tmp+1), a
	bit	1, a			; before the point: 10 times more
	ld	a, l
	jr	nz, 6$
	or	h
	jr	z, 8$			; (zeros at the beginning)
	inc	c
	ld	a, l
	jr	7$
6$:	or	h
	jr	nz, 61$
	dec	c			; .000
	jr	8$
61$:	ld	a, l
7$:	call	31$
8$:	inc	de
	dec	b
	jr	4$
; the digit A into FA, H = its number
31$:	ld	l, a
	ld	a, h
	cp	#16
	ret	nc
	push	bc
	push	hl
	ld	c, l
	srl	a
	push	af
	ld	b, a
	ld	a, #<(FA+9)
	sub	b
	ld	l, a
	ld	h, #>FA
	pop	af
	ld	a, c
	jr	c, 32$
	add	a, a
	add	a, a
	add	a, a
	add	a, a
32$:	or	(hl)
	ld	(hl), a
	pop	hl
	pop	bc
	inc	h
	ret
10$:	ld	a, (tmp+1)
	rra
	ccf
	jr	nc, 11$
	ld	hl, #0
	ld	a, #0
	ret
11$:	ld	a, h
	ld	(tmp2), a		; digits stored
	ld	a, c
	ld	(cnt), a
	xor	a
	ld	(tmp3), a		; the value behind E
	or	b
	jr	z, 20$
	ld	a, (de)
	and	#0xDF
	cp	#'E'
	jr	nz, 20$
	push	de
	push	bc
	inc	de
	dec	b
	jr	z, 19$
	ld	c, #0
	ld	a, (de)
	cp	#'-'
	jr	nz, 12$
	inc	c
	jr	13$
12$:	cp	#'+'
	jr	nz, 14$
13$:	inc	de
	dec	b
	jr	z, 19$
14$:	ld	a, (de)
	sub	#'0'
	cp	#10
	jr	nc, 19$			; not an exponent
	ld	l, #0
15$:	ld	h, a
	ld	a, l
	cp	#12
	jr	c, 16$
	ld	a, #11
16$:	ld	l, a
	add	a, a
	add	a, a
	add	a, l
	add	a, a
	add	a, h
	ld	l, a
	inc	de
	dec	b
	jr	z, 17$
	ld	a, (de)
	sub	#'0'
	cp	#10
	jr	c, 15$
17$:	ld	a, l
	dec	c
	jr	nz, 18$
	neg
18$:	ld	(tmp3), a
	pop	hl
	pop	hl
	jr	20$
19$:	pop	bc
	pop	de
20$:	push	de
	push	bc
	ld	a, (tmp2)
	or	a
	jr	z, 21$
	ld	a, (cnt)
	ld	l, a
	rla
	sbc	a, a
	ld	h, a
	ld	a, (tmp3)
	ld	e, a
	rla
	sbc	a, a
	ld	d, a
	add	hl, de
	ld	de, #0x3F
	add	hl, de
	ld	a, h
	or	a
	jp	m, 21$
	jp	nz, eovcon
	ld	a, l
	or	a
	jr	z, 21$
	cp	#127
	jp	nc, eovcon
	ld	(FA+1), a
	ld	a, (tmp)
	ld	(FA), a
	jr	22$
21$:	call	fzero
22$:	call	pack
	pop	bc
	pop	de
	or	a
	ret
skips:	ld	a, b
	or	a
	ret	z
	ld	a, (hl)
	cp	#' '
	ret	nz
	inc	hl
	dec	b
	jr	skips

; ---- texts. HL = the text
; a text in the code: CALL slit / length, characters
slit::	pop	hl
	ld	e, (hl)
	ld	d, #0
	push	hl
	add	hl, de
	inc	hl
	ex	(sp), hl
	ret
; room for A characters in the arena: HL = the text (the length is there), DE = its first character. Keeps BC
sal:	ld	hl, (arp)
	push	hl
	ld	(hl), a
	inc	hl
	push	hl
	ld	e, a
	ld	d, #0
	add	hl, de
	ld	(arp), hl
	ex	de, hl
	ld	hl, #-300
	add	hl, sp
	or	a
	sbc	hl, de
	jp	c, emem
	pop	de
	pop	hl
	ret
chks::	ld	a, (hl)
	inc	a
	ret	nz
	jp	enoini
; a copy in the arena
sdup::	call	chks
	ld	a, (hl)
	ex	de, hl
	push	de
	call	sal
	pop	bc
	push	hl
	ld	h, b
	ld	l, c
	ld	c, (hl)
	ld	b, #0
	inc	hl
	ld	a, c
	or	a
	jr	z, 1$
	ldir
1$:	pop	hl
	ret
; the variable DE = HL
sstore::
	ld	a, (de)
	cp	(hl)
	jr	c, 1$
	inc	de
	ld	c, (hl)
	ld	b, #0
	inc	bc
	ldir
	ret
1$:	call	chks
	ld	hl, #1106
	jp	err
; DE & HL
scat::	call	chks
	ex	de, hl
	call	chks
	ld	a, (de)
	add	a, (hl)
	jp	c, eovstr
	cp	#255
	jp	nc, eovstr
	push	de
	push	hl
	call	sal
	pop	bc
	push	hl
	ld	h, b
	ld	l, c
	call	sapp
	pop	bc
	pop	hl
	push	bc
	call	sapp
	pop	hl
	ret
sapp:	ld	c, (hl)
	ld	b, #0
	inc	hl
	ld	a, c
	or	a
	ret	z
	ldir
	ret
; compare DE with HL: flags as after ncmp
; the IS-BASIC holds the longer text for the greater one, whatever is in it; equal lengths: letter by letter
scmp::	call	chks
	ex	de, hl
	call	chks			; HL = the left one
	ld	b, (hl)
	ld	a, (de)
	ld	c, a
	ld	a, b
	cp	c
	ret	nz
	or	a
	ret	z
1$:	inc	hl
	inc	de
	ld	a, (de)
	cp	(hl)
	jr	nz, 2$
	djnz	1$
	ret
2$:	ccf				; (right < left: carry)
	ret
; pieces: the text has been pushed. (n), (n:), (:n), (n:m)
sslf::	ld	de, #255		; from A, HL to the end
	push	de
	call	tosm
	pop	de
	jr	sslx
sslt::	call	tosm			; from 1 to A, HL
	ex	de, hl
	ld	hl, #1
	jr	sslx
ssl1::	call	tosm
	ld	d, h
	ld	e, l
	jr	sslx
ssln::	pop	ix			; text, HL, AF of the first number; the second one
	push	ix
	call	tosm
	pop	ix
	pop	bc
	pop	de
	push	ix
	push	hl
	ex	de, hl
	ld	a, b
	call	tosm
	pop	de
sslx:	pop	ix			; HL ... DE of the text
	ld	b, h
	ld	c, l
	pop	hl
	call	chks
	bit	7, d
	jr	nz, 8$
	ld	a, d
	or	a
	jr	nz, 1$
	ld	a, e
	cp	(hl)
	jr	c, 2$
1$:	ld	e, (hl)
2$:	bit	7, b
	jr	nz, 3$
	ld	a, b
	or	a
	jr	nz, 8$
	or	c
	jr	nz, 4$
3$:	ld	bc, #1
4$:	ld	a, e
	sub	c
	jr	c, 8$
	inc	a
	add	hl, bc
	push	hl
	call	sal
	pop	bc
	push	hl
	ld	a, (hl)
	ld	h, b
	ld	l, c
	ld	c, a
	ld	b, #0
	ldir
	pop	hl
	jp	(ix)
8$:	ld	hl, #sempty
	jp	(ix)
sempty:	.db	0
tosm:	jp	toint

schr::	call	toint
	ld	a, h
	or	a
	jp	nz, echr
	ld	a, l
sch1:	push	af
	ld	a, #1
	call	sal
	pop	af
	ld	(de), a
	ret
sord::	call	chks
	ld	a, (hl)
	or	a
	jp	z, eord
	inc	hl
	ld	l, (hl)
nbyte:	ld	h, #0
	xor	a
	ret
slen::	call	chks
	ld	l, (hl)
	jr	nbyte
nval::	call	chks
	ld	b, (hl)
	inc	hl
	call	ston
	ret	nc
	jp	bfals
sstr::	call	ntos
	jp	sdup
; a copy with every character changed by the routine IX
supp::	call	sdup
	ld	b, #'a'
	jr	scase
slow::	call	sdup
	ld	b, #'A'
scase:	ld	c, (hl)
	inc	c
	push	hl
1$:	dec	c
	jr	z, 2$
	inc	hl
	ld	a, (hl)
	sub	b
	cp	#26
	jr	nc, 1$
	ld	a, (hl)
	xor	#0x20
	ld	(hl), a
	jr	1$
2$:	pop	hl
	ret
sltr::	call	chks
	ld	c, (hl)
	ld	b, #0
	push	hl
	add	hl, bc
	ex	de, hl			; (the last character)
	pop	hl
1$:	ld	a, c
	or	a
	jr	z, 2$
	inc	hl
	ld	a, (hl)
	cp	#' '
	jr	nz, 3$
	dec	c
	jr	1$
2$:	ld	hl, #sempty
	ret
3$:	push	hl			; C characters from here
	ld	a, c
	call	sal
	pop	bc
	push	hl
	ld	a, (hl)
	ld	h, b
	ld	l, c
	ld	c, a
	ld	b, #0
	ldir
	pop	hl
	ret
srtr::	call	sdup
	push	hl
	ld	c, (hl)
	ld	b, #0
	add	hl, bc
1$:	ld	a, c
	or	a
	jr	z, 2$
	ld	a, (hl)
	cp	#' '
	jr	nz, 2$
	dec	hl
	dec	c
	jr	1$
2$:	pop	hl
	ld	(hl), c
	ret
; POS(a$, b$), POS(a$, b$, n)
spos::	pop	de
	push	hl
	push	de
	ld	hl, #1
	xor	a
spos3::	call	toint
	ex	de, hl			; DE = the start
	pop	ix
	pop	hl
	pop	bc
	push	ix
	call	chks
	ld	(tmp), hl
	ld	h, b
	ld	l, c
	call	chks
	ld	(tmp2), hl
	ld	a, d
	or	a
	jp	nz, bfals
	or	e
	jr	nz, 1$
	inc	e
1$:	ld	a, (hl)
	inc	a
	sub	e
	jp	c, bfals
	ld	c, a			; characters from the start on
	add	hl, de
2$:	push	hl
	push	bc
	ld	de, (tmp)
	ld	a, (de)
	ld	b, a
	ld	a, c
	cp	b
	jr	c, 5$
	inc	b
3$:	dec	b
	jr	z, 4$
	inc	de
	ld	a, (de)
	cp	(hl)
	inc	hl
	jr	z, 3$
	pop	bc
	pop	hl
	inc	hl
	dec	c
	jr	2$
4$:	pop	bc
	pop	hl
	ld	hl, (tmp2)
	ld	a, (hl)
	inc	a
	sub	c
	ld	l, a
	jp	nbyte
5$:	pop	bc
	pop	hl
	jp	bfals
; HEX$("41,42")
; hexadecimal numbers between commas, of each one the lower byte; an empty one is 0
shex::	call	sdup
	push	hl
	ld	b, (hl)
	inc	b
	ld	d, h
	ld	e, l
	ld	c, #0
	jr	3$
1$:	inc	hl
	ld	a, (hl)
	cp	#0x2C
	jr	z, 2$
	call	hexd
	jp	nc, ehex
	ld	(tmp+1), a
	ld	a, (tmp)
	add	a, a
	add	a, a
	add	a, a
	add	a, a
	push	hl
	ld	hl, #tmp+1
	or	(hl)
	pop	hl
	ld	(tmp), a
	jr	4$
2$:	call	5$
3$:	xor	a
	ld	(tmp), a
4$:	djnz	1$
	call	5$
	inc	de
	ld	(arp), de
	pop	hl
	ld	(hl), c
	ret
5$:	inc	c
	inc	de
	ld	a, (tmp)
	ld	(de), a
	ret
hexd:	cp	#'0'			; carry: a digit, A = its value
	jr	c, 1$
	cp	#'9'+1
	jr	nc, 2$
	sub	#'0'
	scf
	ret
2$:	and	#0xDF
	sub	#'A'
	cp	#6
	ret	nc
	add	a, #10
	scf
	ret
1$:	or	a
	ret
sword::	call	toint
	push	hl
	ld	a, #2
	call	sal
	pop	bc
	ex	de, hl
	ld	(hl), c
	inc	hl
	ld	(hl), b
	ex	de, hl
	ret
; BIN(1010)
nbin::	call	ntos
	ld	b, (hl)
	ld	de, #0
1$:	inc	hl
	ld	a, (hl)
	sub	#'0'
	cp	#2
	jp	nc, eunexp
	rra
	rl	e
	rl	d
	djnz	1$
	ex	de, hl
	xor	a
	ret

; ---- arrays. The descriptor: address (FFxx: not dimensioned), lower bound, size, the same for the 2nd one, longest length of the texts
; CALL dim / descriptor, dimensions, longest length (0: numbers); the bounds have been pushed
dim::	pop	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	(tmp), hl		; the way back
	push	de
	pop	iy
	ld	10 (iy), c
	ld	6 (iy), #0
	ld	7 (iy), #0
	ld	8 (iy), #1
	ld	9 (iy), #0
	ld	a, b
	dec	a
	jr	z, 1$
	ld	bc, #4
	add	iy, bc
	call	10$
	ld	bc, #-4
	add	iy, bc
1$:	call	10$
	ld	e, 4 (iy)		; elements
	ld	d, 5 (iy)
	ld	c, 8 (iy)
	ld	b, 9 (iy)
	call	mul16
	jp	c, emem
	ld	c, 10 (iy)
	ld	a, c
	or	a
	jr	z, 2$
	ld	b, #0
	inc	bc
	inc	bc
	jr	3$
2$:	ld	bc, #6
3$:	ex	de, hl
	call	mul16
	jp	c, emem
	ld	b, h			; bytes
	ld	c, l
	ld	a, 1 (iy)		; the same array again: the same place if it is not greater
	inc	a
	jr	z, 4$
	ld	l, 11 (iy)
	ld	h, 12 (iy)
	or	a
	sbc	hl, bc
	jr	c, 4$
	ld	l, 0 (iy)
	ld	h, 1 (iy)
	jr	5$
4$:	ld	hl, (base)
	ld	0 (iy), l
	ld	1 (iy), h
	ld	11 (iy), c
	ld	12 (iy), b
	push	hl
	add	hl, bc
	jp	c, emem
	ld	(base), hl
	ld	(arp), hl
	ex	de, hl
	ld	hl, #-300
	add	hl, sp
	or	a
	sbc	hl, de
	jp	c, emem
	pop	hl
5$:	ld	a, 10 (iy)		; everything is "not initialised"
	or	a
	jr	nz, 6$
	ld	(hl), #0xFF
	ld	d, h
	ld	e, l
	inc	de
	dec	bc
	ldir
	jr	8$
6$:	ld	e, a			; texts: the longest length, FFh
	ld	d, #0
	inc	de
7$:	ld	(hl), a
	inc	hl
	ld	(hl), #0xFF
	add	hl, de
	push	hl
	ld	h, b
	ld	l, c
	or	a
	sbc	hl, de
	dec	hl
	ld	b, h
	ld	c, l
	pop	hl
	ld	a, b
	or	c
	ld	a, 10 (iy)
	jr	nz, 7$
8$:	ld	hl, (tmp)
	jp	(hl)
10$:	pop	ix			; one pair of bounds: 2, 4 (iy)
	pop	af
	pop	hl
	call	toint
	ex	de, hl
	pop	af
	pop	hl
	call	toint
	ld	2 (iy), l
	ld	3 (iy), h
	ex	de, hl
	or	a
	sbc	hl, de
	inc	hl
	ld	4 (iy), l
	ld	5 (iy), h
	bit	7, h
	jp	nz, esub
	jp	(ix)
; HL = DE * BC, carry: too much
mul16:	ld	hl, #0
	jr	2$
1$:	sla	e
	rl	d
	jr	c, 4$
2$:	srl	b
	rr	c
	jr	nc, 3$
	add	hl, de
	ret	c
3$:	ld	a, b
	or	c
	jr	nz, 1$
	ret
4$:	scf
	ret
; the address of an element: DE = the descriptor, A, HL = the subscript (the first one of two has been pushed)
ael1::	or	a
	call	nz, toint
	push	de
	inc	de
	ld	a, (de)
	inc	a
	jp	z, enodim
	inc	de
	ex	de, hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ex	de, hl
	or	a
	sbc	hl, bc
	ex	de, hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	ex	de, hl
	or	a
	sbc	hl, bc
	jp	nc, esub
	add	hl, bc
aeln:	add	hl, hl			; * 6 (numbers)
	ld	b, h
	ld	c, l
	add	hl, hl
	add	hl, bc
aela:	pop	de
	ex	de, hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	ex	de, hl
	add	hl, bc
	ret
aes1::	call	aoff1
	jr	aelt
aes2::	pop	ix
	pop	bc
	ld	(tmp), bc
	pop	bc
	push	ix
	call	aoff2
aelt:	push	de			; texts
	push	hl
	ld	hl, #10
	add	hl, de
	ld	c, (hl)
	ld	b, #0
	inc	bc
	inc	bc
	pop	de
	call	mul16
	jr	aela
ael2::	pop	ix
	pop	bc
	ld	(tmp), bc
	pop	bc
	push	ix
	call	aoff2
	push	de
	jr	aeln
; HL = the number of the element, DE stays
aoff1:	or	a
	call	nz, toint
	push	de
	inc	de
	ld	a, (de)
	inc	a
	jp	z, enodim
	inc	de
aoff:	ex	de, hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ex	de, hl
	or	a
	sbc	hl, bc
	ex	de, hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	ex	de, hl
	or	a
	sbc	hl, bc
	jp	nc, esub
	add	hl, bc
	pop	de
	ret
aoff2:	call	toint			; the second subscript (the first one: BC, its A at tmp+1)
	ld	(tmp3), hl
	ld	h, b
	ld	l, c
	ld	a, (tmp+1)
	call	aoff1
	push	de
	push	hl
	ld	hl, #6
	add	hl, de
	push	hl
	inc	hl
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	pop	hl
	pop	de
	push	hl
	call	mul16
	pop	de
	push	hl
	ld	hl, (tmp3)
	call	aoffp
	pop	bc
	add	hl, bc
	pop	de
	ret
aoffp:	push	de
	jr	aoff

;======== DEF ... END DEF ==============================================
; CALL fent / table: parameters, kind of the result (0 number, 1 text), its variable; then kind, address, longest length of
; every local variable, the parameters first; FFh. Kinds: 0 number, 1 text, 2 array; + 80h: REF.
; An argument is on the stack as HL, AF (a text: AF means nothing; REF: HL = the address of the variable).
; The old values of the locals go to the arena: a frame is
; +0 the outer frame, +2 its base, +4 arp, +6 SP, +8 table, +10 stsp, +12 the old values
fent::	pop	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	(tmp), hl		; the body
	push	de
	pop	iy
	ld	ix, (arp)
	ld	8 (ix), e
	ld	9 (ix), d
	ld	hl, (frame)
	ld	0 (ix), l
	ld	1 (ix), h
	ld	hl, (base)
	ld	2 (ix), l
	ld	3 (ix), h
	ld	hl, (arp)
	ld	4 (ix), l
	ld	5 (ix), h
	ld	(frame), hl
	ld	de, #12
	add	hl, de
	ex	de, hl			; DE = where the old values go
	ld	hl, (stsp)
	ld	10 (ix), l
	ld	11 (ix), h
	ld	hl, #0
	add	hl, sp
	ld	6 (ix), l
	ld	7 (ix), h
1$:	ld	bc, #4
	add	iy, bc
	ld	a, 0 (iy)
	inc	a
	jr	z, 2$
	dec	a
	ld	l, 1 (iy)
	ld	h, 2 (iy)
	call	vlen
	ldir
	jr	1$
2$:	ld	(arp), de
	ld	hl, #-600
	add	hl, sp
	or	a
	sbc	hl, de
	jp	c, estk
	call	refc
	call	args			; the parameters get their values, the other locals nothing
3$:	ld	a, 0 (iy)
	inc	a
	jp	z, 30$
	ld	e, 1 (iy)
	ld	d, 2 (iy)
	ld	hl, #tmp2
	ld	a, (hl)
	or	a
	jr	z, 20$
	dec	(hl)
	ld	l, 2 (ix)
	ld	h, 3 (ix)
	ld	bc, #6
	ld	a, 0 (iy)
	or	a
	jr	nz, 4$
	ld	a, 1 (ix)
	call	stn
	jr	9$
4$:	cp	#1
	jr	nz, 5$
	ld	a, 3 (iy)
	ld	(de), a
	call	sstore
	jr	9$
5$:	and	#0x7F
	cp	#2
	jr	z, 7$
	ld	l, 0 (ix)
	ld	h, 1 (ix)
	or	a
	jr	z, 8$
	ld	a, 3 (iy)		; REF text: the shorter one of the two longest lengths
	cp	(hl)
	jr	c, 6$
	ld	a, (hl)
6$:	ld	(de), a
	call	wrs
	jr	9$
7$:	ld	bc, #13
8$:	ldir
9$:	ld	bc, #-4
	add	ix, bc
10$:	ld	bc, #4
	add	iy, bc
	jr	3$
20$:	ld	a, 0 (iy)
	dec	a
	jr	nz, 21$
	ld	a, 3 (iy)
	ld	(de), a
	inc	de
21$:	dec	a
	jr	nz, 22$
	inc	de
22$:	ld	a, #0xFF
	ld	(de), a
	jr	10$
30$:	ld	hl, (arp)
	ld	(base), hl
	ld	hl, (tmp)
	jp	(hl)
; the text at HL+1 goes to the variable DE, "not initialised", too
wrs:	inc	hl
	ld	a, (hl)
	inc	a
	jp	nz, sstore
	inc	de
	dec	a
	ld	(de), a
	ret
; the length of a value of the kind A at HL: BC
vlen:	and	#0x7F
	ld	bc, #6
	ret	z
	cp	#2
	ld	c, #13
	ret	z
	inc	hl
	ld	c, (hl)
	dec	hl
	inc	c
	jr	nz, 1$
	inc	c
	ret
1$:	inc	bc			; (B = 0; 254 + 2 = 256)
	ld	a, c
	or	a
	ret	nz
	inc	b
	ret
; the arguments: IY = the first parameter in the table, IX = its argument, tmp2 = how many
args:	ld	ix, (frame)
	ld	l, 8 (ix)
	ld	h, 9 (ix)
	push	hl
	pop	iy
	ld	c, (hl)
	ld	e, 6 (ix)
	ld	d, 7 (ix)
	ld	l, c
	ld	h, #0
	dec	hl
	add	hl, hl
	add	hl, hl
	inc	hl
	inc	hl
	add	hl, de
	push	hl
	pop	ix
	ld	a, c
	ld	(tmp2), a
	ld	bc, #4
	add	iy, bc
	ret
; the values of the REF parameters go to the arena, their address into the place of AF. From the caller's variables at the start,
; from the parameters at the end (tmp3 = 1)
refc:	xor	a
refc1:	ld	(tmp3), a
	call	args
1$:	ld	hl, #tmp2
	ld	a, (hl)
	or	a
	ret	z
	dec	(hl)
	ld	a, 0 (iy)
	sub	#0x80
	jr	c, 3$
	cp	#2
	jr	z, 3$
	ld	l, 2 (ix)
	ld	h, 3 (ix)
	ld	b, a
	ld	a, (tmp3)
	or	a
	jr	z, 2$
	ld	l, 1 (iy)
	ld	h, 2 (iy)
2$:	ld	a, b
	ld	de, (arp)
	ld	0 (ix), e
	ld	1 (ix), d
	call	vlen
	ldir
	ld	(arp), de
3$:	ld	bc, #-4
	add	ix, bc
	ld	bc, #4
	add	iy, bc
	jr	1$
; END DEF, EXIT DEF: JP fexi
fexi::	ld	ix, (frame)
	ld	l, 6 (ix)
	ld	h, 7 (ix)
	ld	sp, hl
	ld	l, 8 (ix)
	ld	h, 9 (ix)
	inc	hl
	ld	a, (hl)			; the result
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, c
	push	af
	ld	de, (arp)
	push	de
	call	vlen
	ldir
	ld	(arp), de
	ld	a, #1
	call	refc1
	call	args			; the REF variables come after the old values are back
	push	ix
	ld	a, (tmp2)
	push	af
	push	iy
	call	frst
	pop	iy
	pop	af
	pop	ix
	ld	(tmp2), a
	ld	(tmp3), a
1$:	ld	hl, #tmp2
	ld	a, (hl)
	or	a
	jr	z, 5$
	dec	(hl)
	ld	a, 0 (iy)
	sub	#0x80
	jr	c, 4$
	cp	#2
	jr	z, 4$
	ld	l, 0 (ix)
	ld	h, 1 (ix)
	ld	e, 2 (ix)
	ld	d, 3 (ix)
	or	a
	jr	nz, 2$
	ld	bc, #6
	ldir
	jr	4$
2$:	call	wrs
4$:	ld	bc, #-4
	add	ix, bc
	ld	bc, #4
	add	iy, bc
	jr	1$
5$:	pop	hl			; the result: its copy
	pop	af
	pop	ix			; the way back
	ld	b, a
	ld	a, (tmp3)		; the arguments go away
	ex	de, hl
	ld	l, a
	ld	h, #0
	add	hl, hl
	add	hl, hl
	add	hl, sp
	ld	sp, hl
	push	ix
	ex	de, hl
	ld	a, b
	or	a
	jr	nz, 6$
	ld	a, (hl)
	or	a
	jp	z, ldn
	inc	a
	jp	nz, ldn
	dec	a
	ret
6$:	inc	hl			; a text
	ld	c, (hl)
	ld	b, #0
	inc	c
	jr	nz, 7$
	inc	c
7$:	ld	de, (arp)
	push	de
	ldir
	ld	(arp), de
	pop	hl
	ret
; the old values of the locals of the frame, the outer frame is the current one again
frst:	ld	ix, (frame)
	ld	l, 8 (ix)
	ld	h, 9 (ix)
	push	hl
	pop	iy
	push	ix
	pop	hl
	ld	bc, #12
	add	hl, bc
1$:	ld	bc, #4
	add	iy, bc
	ld	a, 0 (iy)
	inc	a
	jr	z, 2$
	dec	a
	ld	e, 1 (iy)
	ld	d, 2 (iy)
	call	vlen
	ldir
	jr	1$
2$:	ld	l, 10 (ix)
	ld	h, 11 (ix)
	ld	(stsp), hl
	ld	l, 4 (ix)
	ld	h, 5 (ix)
	ld	(arp), hl
	ld	l, 2 (ix)
	ld	h, 3 (ix)
	ld	(base), hl
	ld	l, 0 (ix)
	ld	h, 1 (ix)
	ld	(frame), hl
	ret
; the value of a function in an expression: there must be one
fres::	inc	a
	jp	z, enoini
	dec	a
	ret

;======== errors =======================================================
emem:	ld	hl, #5000
	jp	err
estk:	ld	hl, #5100
	jp	err
eovfl:	ld	hl, #1002
	jp	err
eovcon:	ld	hl, #1001
	jp	err
eovstr:	ld	hl, #1051
	jr	err
eunexp:	ld	hl, #1000
	jr	err
esub:	ld	hl, #2001
	jr	err
ediv0:	ld	hl, #3001
	jr	err
epow:	ld	hl, #3002
	jr	err
elog:	ld	hl, #3004
	jr	err
esqr:	ld	hl, #3005
	jr	err
emod:	ld	hl, #3006
	jr	err
easin:	ld	hl, #3007
	jr	err
echn:	ld	hl, #4301
	jp	err
echa:	ld	hl, #1000
	jp	err
echr:	ld	hl, #4002
	jr	err
eord:	ld	hl, #4003
	jr	err
edata:	ld	hl, #8001
	jr	err
enum:	ld	hl, #8101
	jr	err
eusin:	ld	hl, #8201
	jr	err
eusno:	ld	hl, #8202
	jr	err
eussh:	ld	hl, #8203
	jr	err
enodim:	ld	hl, #20041
	jr	err
enoini:	ld	hl, #20040
	jr	err
ehex:	ld	hl, #20000
	jp	err
eret:	ld	hl, #20042
	jr	err
exerr:	cp	#229			; an error of the EXOS: 9000 + its code; the STOP key ends the program
	jp	z, quit
	ld	l, a
	ld	h, #0
	ld	de, #9000
	add	hl, de
	jr	err
ncause::
	call	toint
; HL = the number of the error. Where: the first address on the stack that stands behind a call in the program
err::	push	hl
	call	flsh			; (what was printed before it)
	pop	hl
	ld	(exty), hl
	ld	hl, #0
	add	hl, sp
1$:	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	push	hl
	ld	hl, (p_code)
	ex	de, hl
	push	hl
	or	a
	sbc	hl, de
	pop	hl
	jr	c, 2$
	ld	de, (p_ltab)
	push	hl
	sbc	hl, de
	pop	hl
	jr	nc, 2$
	dec	hl
	dec	hl
	dec	hl
	ld	a, (hl)
	cp	#0xCD
	jr	z, 3$
	and	#0xC7
	cp	#0xC4
	jr	z, 3$
2$:	pop	hl
	ld	de, (p_vbot)
	push	hl
	or	a
	sbc	hl, de
	pop	hl
	jr	c, 1$
	ld	hl, (p_ltab)		; not found: the first line
	jr	4$
3$:	pop	de
	ex	de, hl			; DE = the address: its line
	ld	hl, (p_ltab)
31$:	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	inc	hl
	inc	hl
	ex	de, hl
	push	hl
	or	a
	sbc	hl, bc
	pop	hl
	ex	de, hl
	jr	nc, 31$
	ld	de, #-8
	add	hl, de
4$:	ld	(exad), hl
	inc	hl
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	(exln), de
wfind:	ld	hl, (exty)		; STOP is for no handler
	ld	a, h
	or	l
	jr	z, emsg
	ld	hl, (hsp)		; the newest WHEN that waits
1$:	ld	de, #hstk
	or	a
	sbc	hl, de
	jr	z, emsg
	add	hl, de
	dec	hl
	dec	hl
	ld	a, (hl)
	or	a
	jr	z, 2$
	ld	de, #-12
	add	hl, de
	jr	1$
2$:	inc	(hl)
	inc	hl
	ld	a, (wcur)
	ld	(hl), a
	dec	hl
	dec	hl
	ld	de, (exad)
	ld	(hl), d
	dec	hl
	ld	(hl), e
	ld	de, #-10
	add	hl, de
	ld	a, l
	sub	#<hstk
	ld	b, #0
3$:	inc	b
	sub	#14
	jr	nc, 3$
	ld	a, b
	ld	(wcur), a
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	sp, (stsp)
	ld	hl, (base)
	ld	(arp), hl
	push	de
	ret
emsg:	ld	sp, (p_vbot)
	ld	hl, #hstk
	ld	(hsp), hl
	xor	a
	ld	(wcur), a
	xor	a
	ld	(chn), a
	ld	hl, (exty)
	ld	de, #sstop
	ld	a, h
	or	l
	jr	z, 5$
	ld	hl, #sstars
	call	outz
	ld	hl, (exty)
	call	etext
	call	prstr
	ld	de, #sline
5$:	ex	de, hl
	call	outz
	ld	hl, (exln)
	xor	a
	call	ntos
	call	prstr
	jp	pend1
sstars:	.db	13, 10, '*', '*', '*', ' ', 0
sline:	.db	'.', 13, 10
	.ascii	"line "
	.db	0
sstop:	.db	13, 10
	.ascii	"STOP "
	.db	0
; the text of the error HL: HL
etext:	ld	de, #-9000
	push	hl
	add	hl, de
	ld	a, h
	or	a
	ld	a, l
	pop	hl
	jr	nz, 1$
	ld	de, #xbuf
	push	de
	rst	#0x30
	.db	28
	pop	hl
	ret
1$:	ex	de, hl
	ld	hl, #etab
2$:	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	a, b
	or	c
	ret	z			; (unknown: an empty text)
	ex	de, hl
	push	hl
	sbc	hl, bc
	pop	hl
	ex	de, hl
	ret	z
	ld	c, (hl)
	ld	b, #0
	add	hl, bc
	inc	hl
	jr	2$
etab:
	.dw	1000
	.db	22
	.ascii	"Unexpected value given"
	.dw	1001
	.db	28
	.ascii	"Overflow in numeric constant"
	.dw	1002
	.db	30
	.ascii	"Overflow in numeric expression"
	.dw	1051
	.db	29
	.ascii	"Overflow in string expression"
	.dw	1106
	.db	29
	.ascii	"Overflow in string assignment"
	.dw	2001
	.db	29
	.ascii	"Array subscript out of bounds"
	.dw	3001
	.db	16
	.ascii	"Division by zero"
	.dw	3002
	.db	37
	.ascii	"Negative number to a fractional power"
	.dw	3004
	.db	23
	.ascii	"Invalid argument to LOG"
	.dw	3005
	.db	23
	.ascii	"Invalid argument to SQR"
	.dw	3006
	.db	23
	.ascii	"Division by zero in MOD"
	.dw	3007
	.db	32
	.ascii	"Invalid argument to ASIN or ACOS"
	.dw	4002
	.db	29
	.ascii	"Argument to CHR$ out of range"
	.dw	4003
	.db	23
	.ascii	"Invalid argument to ORD"
	.dw	4301
	.db	25
	.ascii	"Error in CHAIN parameters"
	.dw	5000
	.db	19
	.ascii	"Insufficient memory"
	.dw	5100
	.db	24
	.ascii	"Insufficient stack space"
	.dw	8001
	.db	25
	.ascii	"Out of data in READ/INPUT"
	.dw	8101
	.db	21
	.ascii	"Numeric data expected"
	.dw	8201
	.db	20
	.ascii	"Invalid USING string"
	.dw	8202
	.db	30
	.ascii	"No format item in USING string"
	.dw	8203
	.db	27
	.ascii	"USING format item too short"
	.dw	20040
	.db	24
	.ascii	"Variable not initialised"
	.dw	20041
	.db	21
	.ascii	"Array not dimensioned"
	.dw	20042
	.db	20
	.ascii	"RETURN without GOSUB"
	.dw	0
	.db	0

nexty::	ld	hl, (exty)
	jr	pos16
nexln::	ld	hl, (exln)
; HL = 0 ... 65535 as a number
pos16:	xor	a
	bit	7, h
	ret	z
	ld	de, #FA
	xor	a
	ld	(de), a
	ld	de, #FA+1
	call	itofu
	jp	pack
sexst::	call	toint
	call	etext
	ld	de, #sspc		; (a space before it, like in the IS-BASIC)
	jp	scat
sspc:	.db	1, ' '
; WHEN EXCEPTION: CALL whon / handler, the place behind END WHEN
whon::	pop	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	(tmp), hl
	ld	(tmp2), sp
	ld	hl, (hsp)
	ld	a, l
	cp	#<(hstk+126)
	call	z, wdrop
	call	10$			; the handler
	ld	de, (tmp2)
	call	10$
	ld	de, (frame)
	call	10$
	ld	de, (base)
	call	10$
	ld	e, c
	ld	d, b
	call	10$
	inc	hl
	inc	hl
	ld	(hl), #0
	inc	hl
	inc	hl
	ld	(hsp), hl
	ld	hl, (tmp)
	jp	(hl)
10$:	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	ret
; no more room: the oldest one goes (a GOTO out of a WHEN leaves it here). HL = the new end. Keeps BC, DE
wdrop:	push	bc
	push	de
	ld	hl, #hstk+14
	ld	de, #hstk
	ld	bc, #112
	ldir
	push	de
	ld	hl, #hstk+13
	ld	de, #14
	ld	b, #8
1$:	ld	a, (hl)
	or	a
	jr	z, 2$
	dec	(hl)
2$:	add	hl, de
	djnz	1$
	ld	hl, #wcur
	ld	a, (hl)
	or	a
	jr	z, 3$
	dec	(hl)
3$:	pop	hl
	pop	de
	pop	bc
	ret
; the entry of the running handler: HL, A = its number
wce:	ld	a, (wcur)
	or	a
	jp	z, eunexp
; the entry A
wen:	ld	hl, #hstk-14
	ld	de, #14
	ld	b, a
1$:	add	hl, de
	djnz	1$
	ret
; the running handler ends: state C, the one before it runs again. exad is that of its error
wend:	call	wce
	ld	de, #10
	add	hl, de
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	(exad), de
	inc	hl
	ld	(hl), c
	inc	hl
	ld	a, (hl)
	ld	(wcur), a
	ret
; END WHEN
whof::	ld	hl, (hsp)
	ld	a, l
	cp	#<hstk
	ret	z			; (it was dropped)
	ld	de, #-14
	add	hl, de
	ld	(hsp), hl
	ret
; EXIT HANDLER: the error goes to the next WHEN outside
hexi::	ld	c, #2
	call	wend
	ld	hl, (exad)
	inc	hl
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	(exln), de
	jp	wfind
; END HANDLER: on behind END WHEN
hend::	call	wce
	ld	(hsp), hl		; it and those which came after it are gone
	push	hl
	ld	c, a
3$:	call	wen
	ld	de, #13
	add	hl, de
	ld	a, (hl)
	cp	c
	jr	nc, 3$
	ld	(wcur), a
	pop	hl
	inc	hl
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	push	hl
	ld	hl, (stsp)		; the stack: the higher one (a RETURN may have left the WHEN)
	or	a
	sbc	hl, de
	jr	c, 4$
	ld	de, (stsp)
4$:	ld	(tmp), de
	pop	hl
	ld	e, (hl)			; the frame in which the WHEN was
	inc	hl
	ld	d, (hl)
	inc	hl
	inc	hl
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	ld	sp, (tmp)
	push	bc
	push	de
1$:	pop	de
	push	de
	ld	hl, (frame)
	ld	a, h
	or	l
	jr	z, 2$
	or	a
	sbc	hl, de
	jr	z, 2$
	call	frst
	jr	1$
2$:	pop	de
	ld	hl, (base)
	ld	(arp), hl
	ret
; RETRY, CONTINUE
hret::	call	hpre
	jr	hgo
hcon::	call	hpre
	ld	bc, #4
	add	hl, bc
hgo:	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	ld	sp, (stsp)
	push	bc
	ret
hpre:	ld	c, #0
	call	wend
	ld	hl, (exad)
	ret

;======== the flow of the program ======================================
; NEXT with step 1: HL = the variable, DE = the limit. No carry: once more
nxt1::	ld	a, (de)
	or	(hl)
	jr	nz, nxt1f
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	bc
	ld	a, b
	xor	#0x80
	or	c
	jr	z, nxt1g		; 32768
	ld	(hl), b
	dec	hl
	ld	(hl), c
; the limit (DE) with BC: carry = beyond it
fcmpi:	inc	de
	ex	de, hl
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	or	a
	sbc	hl, bc			; limit - value
	ld	a, h
	jp	po, 1$
	cpl
1$:	add	a, a
	ret
nxt1g:	dec	hl
	dec	hl
nxt1f:	push	de
	push	hl
	call	ldn
	ld	de, #1
	call	naddk
	pop	de
	push	de
	call	stn
	pop	hl
	pop	de
; before a FOR with step 1: HL = the variable, DE = the limit. Carry: not even once
fts1::	ld	a, (de)
	or	(hl)
	jr	nz, 2$
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	jr	fcmpi
2$:	call	fcmpf
	ret	z			; (no carry)
	ccf
	ret
; value against limit: flags of ncmp
fcmpf:	push	de
	call	ldn
	pop	de
	push	af
	push	hl
	ex	de, hl
	call	ldn
	pop	de
	pop	bc
	jp	ncmp
; the same with a step: it stands behind the limit
nxts::	push	de
	push	hl
	call	ldn
	pop	bc
	pop	de
	push	de
	push	bc
	push	af
	push	hl
	ld	hl, #6
	add	hl, de
	call	ldn
	pop	de
	pop	bc
	call	nadd
	pop	de
	push	de
	call	stn
	pop	hl
	pop	de
ftss::	push	de
	call	fcmpf
	pop	hl
	ret	z
	push	af
	ld	bc, #6
	add	hl, bc
	ld	a, (hl)			; the sign of the step
	or	a
	jr	nz, 1$
	inc	hl
	inc	hl
	ld	a, (hl)
1$:	add	a, a
	jr	c, 2$
	pop	af
	ccf
	ret
2$:	pop	af
	ret
; ON n GOTO / GOSUB: A, HL = n; CALL / how many, addresses
ongo::	call	onx
	ret	c
	pop	de
	push	hl			; to the line
	ret
ongs::	call	onx			; (the stack: behind the table)
	ret	c
	jp	(hl)
onx:	call	toint
	ex	de, hl
	pop	bc
	pop	hl
	ld	a, (hl)
	inc	hl
	push	bc
	ld	c, a
	ld	b, #0
	ld	a, d
	or	a
	jr	nz, 1$
	ld	a, e
	or	a
	jr	z, 1$
	ld	a, c
	cp	e
	jr	c, 1$
	push	hl
	dec	de
	add	hl, de
	add	hl, de
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	pop	hl
	add	hl, bc
	add	hl, bc
	ex	de, hl
	pop	bc
	push	de
	push	bc
	or	a
	ret
1$:	add	hl, bc
	add	hl, bc
	pop	bc
	push	hl
	push	bc
	scf
	ret
; the arena is empty again (texts have been used)
srst::	ld	hl, (base)
	ld	(arp), hl
	ret

;======== DATA =========================================================
; the items: 1 + 6 bytes = number, 2 + length, characters = text, 3 + address = on there, 0 = the end
drst::	ld	hl, (p_data)
	ld	(datp), hl
	ret
drsl::	inc	hl			; the DATA line HL: behind its JP
	inc	hl
	inc	hl
	ld	(datp), hl
	ret
rdn::	call	rdi
	dec	a
	jr	nz, 1$
	push	hl
	call	ldn
	pop	de
	push	hl
	ld	hl, #6
	add	hl, de
	ld	(datp), hl
	pop	hl
	ret
1$:	push	hl			; a text: it may be a number
	call	rds1
	pop	hl
rdnum:	ld	b, (hl)
	inc	hl
	call	ston
	jp	c, enum
	ld	c, a
	ex	de, hl
	push	de
	call	skips
	pop	hl
	ld	a, b
	or	a
	jp	nz, enum
	ld	a, c
	ret
rdi:	ld	hl, (datp)
1$:	ld	a, (hl)
	inc	hl
	cp	#3
	jr	z, 2$
	or	a
	ret	nz
	jp	edata
2$:	ld	a, (hl)			; on in another line
	inc	hl
	ld	h, (hl)
	ld	l, a
	jr	1$
; READ IF MISSING: carry = no more data
rdm::	ld	hl, (datp)
1$:	ld	a, (hl)
	inc	hl
	cp	#3
	jr	z, 2$
	sub	#1
	ret
2$:	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	jr	1$
rds::	call	rdi
	dec	a
	jr	nz, rds1
	push	hl
	call	ldn
	call	sstr
	pop	de
	push	hl
	ld	hl, #6
	add	hl, de
	ld	(datp), hl
	pop	hl
	ret
rds1:	push	hl
	ld	c, (hl)
	ld	b, #0
	inc	hl
	add	hl, bc
	ld	(datp), hl
	pop	hl
	ret

;======== the screen and the other devices ============================
exo:	or	a
	ret	z
	jp	exerr
; what goes to a channel is collected in obuf, flsh writes it at the end of the statement: one call of the EXOS is much faster than many
OBN	= 190
flsh::	ld	a, (ocnt)
	or	a
	ret	z
	push	bc
	push	de
	push	hl
	ld	c, a
	ld	b, #0
	xor	a
	ld	(ocnt), a
	ld	de, #obuf
	ld	a, (chn)
	or	a
	jr	nz, 1$
	ld	a, (fst)
	or	a
	jr	z, 1$
	call	con
	jr	2$
1$:	rst	#0x30
	.db	8
2$:	pop	hl
	pop	de
	pop	bc
	jr	exo
; the character A to the channel chn
outc:	push	hl
	ld	l, a
	ld	a, (ocnt)
	cp	#OBN
	jr	c, 1$
	call	flsh
	xor	a
1$:	ld	h, #>obuf
	push	bc
	ld	c, l
	ld	l, a
	ld	b, a
	ld	a, #<obuf
	add	a, l
	ld	l, a
	ld	(hl), c
	ld	a, b
	inc	a
	ld	(ocnt), a
	pop	bc
	pop	hl
	ret
; BC characters from DE
outs:	ld	a, b
	or	c
	ret	z
	ld	a, b
	or	a
	jr	nz, 2$
	ld	a, (ocnt)
	ld	l, a
	add	a, c
	jr	c, 2$
	cp	#OBN+1
	jr	nc, 2$
	ld	(ocnt), a
	ld	a, #<obuf
	add	a, l
	ld	l, a
	ld	h, #>obuf
	ex	de, hl
	ldir
	ret
2$:	call	flsh
	ld	a, (chn)
	or	a
	jr	nz, 3$
	ld	a, (fst)
	or	a
	jr	nz, 4$
3$:	rst	#0x30
	.db	8
	jp	exo
4$:	push	bc			; the text page: piece by piece
	ld	a, b
	or	a
	jr	nz, 5$
	ld	a, c
	cp	#OBN+1
	jr	c, 6$
5$:	ld	c, #OBN
6$:	ld	b, #0
	ld	a, c
	ld	(ocnt), a
	ld	hl, #obuf
	ex	de, hl
	ldir
	pop	bc
	push	hl
	ld	h, b
	ld	l, c
	ld	c, a
	ld	b, #0
	or	a
	sbc	hl, bc
	ld	b, h
	ld	c, l
	pop	de
	ld	a, b
	or	c
	ret	z
	jr	2$
outz:	ld	a, (hl)
	inc	hl
	or	a
	ret	z
	call	outc
	jr	outz
chset::	push	af			; (what is waiting for another channel)
	call	flsh
	pop	af
	ld	(chn), a
	ret
chnum::	call	toint			; £n
	ld	a, l
	jr	chset
prstr::	call	chks
	ld	c, (hl)
	ld	b, #0
	inc	hl
	ex	de, hl
	jr	outs
prnum::	call	ntos
	ld	c, (hl)
	ld	b, #0
	push	hl
	inc	hl
	ld	a, (hl)
	dec	hl
	cp	#'-'
	jr	z, 1$
	ld	(hl), #' '
	dec	hl
	inc	bc
1$:	inc	hl
	ex	de, hl			; DE = the beginning
	pop	hl
	push	de
	ex	de, hl
	add	hl, bc
	ld	(hl), #' '
	inc	bc
	pop	de
	jp	outs
prnl::	ld	de, #scrlf
	ld	bc, #2
	jp	outs
scrlf:	.db	13, 10
prcom::	ld	a, #9
	jp	outc
prtab::	call	toint
	ld	b, #0
	ld	c, l
	jr	prat1
prat::	call	toint			; the row has been pushed
	ld	c, l
	pop	de
	pop	af
	pop	hl
	push	de
	push	bc
	call	toint
	pop	bc
	ld	b, l
prat1:	ld	hl, #xbuf
	push	hl
	ld	(hl), #27
	inc	hl
	ld	(hl), #'='
	inc	hl
	ld	a, #' '
	add	a, b
	ld	(hl), a
	inc	hl
	ld	a, #' '
	add	a, c
	ld	(hl), a
	pop	de
	ld	bc, #4
	jp	outs
; ESC, the character in the code behind the call
oesc::	ld	a, #27
	call	outc
	pop	hl
	ld	a, (hl)
	inc	hl
	push	hl
	jp	outc
oby::	call	toint			; a byte, a word
	ld	a, l
	jp	outc
owo::	call	toint
owo1:	ld	a, l
	call	outc
	ld	a, h
	jp	outc
oze::	ld	b, a			; A zeros
1$:	xor	a
	call	outc
	djnz	1$
	ret
; PLOT x, y: x has been pushed
plxy::	call	toint
	pop	de
	pop	af
	ex	(sp), hl		; y below
	push	de
	call	toint
	ld	de, #plb+2
	ex	de, hl
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	pop	bc
	pop	de
	push	bc
	ld	(hl), e
	inc	hl
	ld	(hl), d
	ld	de, #plb
	ld	bc, #6
	jp	outs
plb:	.db	27, 'A', 0, 0, 0, 0
; the direction: PLOT ANGLE a / LEFT a / RIGHT a
plan::	call	plrad
	ld	de, #angl
	jp	stn
plle::	call	plrad
	jr	plri1
plri::	call	plrad
	call	nneg
plri1:	push	hl
	push	af
	ld	hl, #angl
	call	ldn
	pop	bc
	pop	de
	call	nadd
	ld	de, #angl
	jp	stn
; (the angle is kept in the unit of the program)
plrad:	ret
; PLOT FORWARD n, BACK n
plba::	call	nneg
plfw::	push	hl
	push	af
	ld	hl, #angl
	call	ldn
	call	nsin
	pop	bc
	pop	de
	push	de
	push	bc
	call	nmul
	call	rndi
	ld	(plr+4), hl
	ld	hl, #angl
	call	ldn
	call	ncos
	pop	bc
	pop	de
	call	nmul
	call	rndi
	ld	(plr+2), hl
	ld	de, #plr
	ld	bc, #6
	jp	outs
plr:	.db	27, 'R', 0, 0, 0, 0
rndi:	jp	toint
; PLOT ELLIPSE a, b
plel::	call	toint
	ld	(ple+4), hl
	pop	de
	pop	af
	pop	hl
	push	de
	call	toint
	ld	(ple+2), hl
	ld	de, #ple
	ld	bc, #6
	jp	outs
ple:	.db	27, 'E', 0, 0, 0, 0
; an EXOS variable: C = its number; SET: A, HL = the value
vset::	push	bc
	call	toint
	pop	bc
	ld	d, l
vset1:	ld	b, #1
	rst	#0x30
	.db	16
	jp	exo
vask::	ld	b, #0
	jr	vtog1
vtog::	ld	b, #2
vtog1:	ld	d, #0
	rst	#0x30
	.db	16
	call	exo
	ld	l, d
	jp	nbyte
; pairs: number, value; the number 0 = the end
vtab:	ld	c, (hl)
	inc	hl
	ld	a, c
	or	a
	ret	z
	ld	d, (hl)
	inc	hl
	push	hl
	call	vset1
	pop	hl
	jr	vtab
close1:	rst	#0x30			; (it may not be open)
	.db	3
vdy:	push	af
	ld	a, #1
	ld	(vdty), a
	pop	af
	ret
; the text page: A = its rows, C = its mode, B: where it stands
tpage:	push	af
	push	bc
	ld	a, #101
	call	close1
	pop	bc
	push	bc
	ld	d, c
	ld	c, #22
	call	vset1
	ld	hl, #vtx
	call	vtab
	pop	bc
	pop	af
	push	af
	push	bc
	ld	d, a
	ld	c, #25
	call	vset1
	xor	a
	call	close1
	ld	a, #102
	call	close1
	ld	a, #102
	ld	de, #dvid
	call	opn1
	pop	bc
	pop	de			; D = rows
	ld	e, b
	ld	bc, #0x0101
	ld	a, #102
	call	disp
	jp	vnew			; (its variables are there only when it is shown)
disp:	rst	#0x30
	.db	11
	jp	exo
opn1:	rst	#0x30
	.db	1
	call	vdy
	jp	exo
vtx:	.db	24, 40, 23, 0, 29, 102, 30, 105, 0
dvid:	.db	6
	.ascii	"VIDEO:"
dedi:	.db	7
	.ascii	"EDITOR:"
dkey:	.db	9
	.ascii	"KEYBOARD:"
dsnd:	.db	6
	.ascii	"SOUND:"
; TEXT, TEXT n
text::	call	toint
	ld	a, l
	ld	bc, #0x0100
	cp	#80
	jr	c, 1$
	ld	c, #2
1$:	ld	a, #24
	jp	tpage
; GRAPHICS: C = the mode (1 HIRES, 5 LORES, 15 ATTRIBUTE), A, HL = the colours
gfx::	push	bc
	call	toint
	pop	bc
	ld	b, #0
	ld	a, l
	cp	#3
	jr	c, 1$
	inc	b
	cp	#5
	jr	c, 1$
	inc	b
	cp	#17
	jr	c, 1$
	inc	b
1$:	dec	h
	jr	nz, 2$
	ld	b, #3			; 256
2$:	push	bc
	ld	bc, #0x1500
	ld	a, #4
	call	tpage
	pop	bc
	push	bc
	ld	d, c
	ld	c, #22
	call	vset1
	pop	bc
	ld	d, b
	ld	c, #23
	call	vset1
	ld	hl, #vgr
	call	vtab
	ld	a, #101
	ld	de, #dvid
	call	opn1
	ld	bc, #0x0101
	ld	de, #0x1401
	ld	a, #101
	jp	disp
vgr:	.db	24, 40, 25, 20, 0
; DISPLAY £channel, AT row FROM first TO last: the numbers have been pushed
dspl::	pop	ix
	push	ix
	call	toint			; the last one
	pop	ix
	ex	de, hl
	call	10$			; first
	ld	c, l
	ld	a, e
	sub	c
	inc	a
	ld	d, a			; rows
	call	10$			; at
	ld	e, l
	call	10$			; the channel
	push	ix
	ld	a, l
	ld	b, #1
	jp	disp
10$:	pop	iy
	pop	af
	pop	hl
	push	ix
	push	iy
	push	bc
	push	de
	call	toint
	pop	de
	pop	bc
	pop	iy
	pop	ix
	jp	(iy)
dsgr::	ld	bc, #0x0101
	ld	de, #0x1401
	ld	a, #101
	jp	disp
cfont::	ld	b, #4			; CLEAR FONT
	ld	a, #102
	jp	disp
; SET CHARACTER, PALETTE, ...: one after the other by the compiler with oesc, oby

;======== the text page, drawn straight into the video memory =========
; The EDITOR of the EXOS needs 2 ms for a character and 40 ms for a new line. The page belongs to the channel 102 (VIDEO); its variables
; stand behind its characters in the segment FFh. vp: a word for every row: where it begins (scrolling turns them round); vb + 6Fh / 70h: the bits of
; the ink for the points / the character, 75h / 76h the row and the column, 77h / 78h the rows and the columns.
; A page of 80 columns has the points as well, 9 rows of 80 bytes for a row of text.
; It does what the EDITOR does: lines end two columns before the edge, a word that does not fit goes to the next line, which is
; inserted there (soft: the row goes on in the next one). fst = 0: the EDITOR is there, as channel 0.
fst	= RV+182
crow	= RV+183
ccol	= RV+184
vdty	= RV+185		; a channel was opened or closed: the page may have moved
vp	= RV+186
vb	= RV+230
sh	= RV+188		; the characters, in page 2
px	= RV+190		; the points or the characters, for the line table
rws	= RV+192
cls_	= RV+193
est	= RV+194		; an ESC was the last character
m80	= RV+195
soft	= RV+196		; 28 rows, the first one is 1
mkc	= RV+224		; the bits of the colour
mkp	= RV+225
irow	= RV+226		; the row where the INPUT begins (scrolling moves it)
icol	= RV+227
ssp	= RV+228
cnt2	= RV+232
sav	= RV+234
stp	= RV+244
gl_	= RV+236		; INPUT: characters, the cursor
gp	= RV+237
inkd	= RV+238		; a colour was used: the EDITOR draws the rest of a line again and again
lrow	= RV+239		; the last row that was used
fresh	= RV+241		; the page is empty: the first text has the INK 1 (the EDITOR does that)
rsta	= RV+242		; where the last piece of text began
wrt	= RV+240		; something was written since the cursor was moved
rmax	= 27
; NZ: the page is not as expected
vadr:	ld	a, #102
	ld	b, #2
	rst	#0x30
	.db	11
	or	a
	ret	nz
	ld	a, d
	cp	#1
	jr	z, 9$
	cp	#3
	jr	nc, 9$
	ld	(m80), a
	ld	a, c
	ld	(rws), a
	cp	#rmax+1
	jr	nc, 9$
	ld	a, b
	ld	(cls_), a
	ld	a, #102
	ld	b, #3
	rst	#0x30
	.db	11
	or	a
	ret	nz
	ld	(px), bc
	ld	a, (m80)
	or	a
	jr	nz, 1$
	ld	d, b
	ld	e, c
1$:	ld	a, d
	cp	#0xC0
	jr	c, 9$
	res	6, d
	ld	(sh), de
	ld	a, (cls_)
	ld	l, a
	ld	h, #0
	ex	de, hl
	ld	a, (rws)
	ld	b, a
2$:	add	hl, de
	djnz	2$
	ld	(vp), hl
	ld	a, (rws)		; between them: 30 words more than there are rows
	add	a, a
	sub	#48
	ld	e, a
	sbc	a, a
	ld	d, a
	add	hl, de
	ld	(vb), hl
	ld	a, h
	cp	#0xBF
	jr	nc, 9$
	in	a, (0xB2)
	push	af
	ld	a, #0xFF
	out	(0xB2), a
	ld	de, #0x77
	add	hl, de
	ld	a, (rws)
	cp	(hl)
	jr	nz, 3$
	inc	hl
	ld	a, (cls_)
	cp	(hl)
3$:	ld	h, a
	pop	bc
	ld	a, b
	out	(0xB2), a
	ld	a, h
	jr	nz, 9$
	xor	a
	ld	(vdty), a
	ret
9$:	or	#0xFF
	ret
; the page is new
vnew:	call	vcof			; (the variables of the page are there only after the first output)
	call	vadr
	jr	nz, vslow
	ld	a, #1
	ld	(fst), a
	ld	(crow), a
	ld	(ccol), a
sofz:	ld	hl, #soft
	ld	b, #rmax+1
	xor	a
1$:	ld	(hl), a
	inc	hl
	djnz	1$
	inc	a
	ld	(lrow), a
	ld	(fresh), a
	ret
; the first text of an empty page
frsh:	push	hl
	push	de
	push	bc
	xor	a
	ld	(fresh), a
	ld	de, #sink
	ld	bc, #3
	ld	a, #102
	rst	#0x30
	.db	8
	call	inkm
	pop	bc
	pop	de
	pop	hl
	ret
sink:	.db	27, 'I', 1
vslow:	xor	a
	ld	(fst), a
	ld	d, #28			; INPUT: from the cursor on, not the whole line
	ld	bc, #0x0120
	call	vset1
	xor	a
	ld	de, #dedi
	jp	opn1
; the EDITOR has to go on (a code which only it knows): it gets the text of the page
toslow:	ld	a, (vdty)
	or	a
	call	nz, vadr
	ld	hl, (arp)		; it is kept in the free memory: the EDITOR clears the page
	ld	(stp), hl
	ld	de, #2200
	add	hl, de
	jp	c, vslow
	sbc	hl, sp
	jp	nc, vslow
	ld	b, #1
1$:	push	bc
	ld	a, b
	ld	(cnt2), a
	call	con0
	ld	a, (cnt2)
	ld	b, a
	call	rowad
	ld	de, #lbuf
	ld	a, (cls_)
	ld	c, a
	ld	b, #0
	push	bc
	ldir
	pop	bc
	call	con9
	ld	de, (stp)
	ld	hl, #lbuf
	ld	a, (cls_)
	ld	c, a
	ld	b, #0
	ldir
	ld	(stp), de
	pop	bc
	inc	b
	ld	a, (rws)
	cp	b
	jr	nc, 1$
	call	vslow
	ld	hl, (arp)
	ld	(stp), hl
	ld	b, #1
2$:	push	bc
	call	toat
	ld	a, (cls_)
	sub	#2
	ld	c, a			; without the blanks at the end
	ld	b, #0
	ld	hl, (stp)
	add	hl, bc
3$:	dec	hl
	ld	a, (hl)
	and	#0x7F
	cp	#' '
	jr	nz, 4$
	dec	c
	jr	nz, 3$
	jr	7$
4$:	ld	hl, (stp)
	push	bc
	ld	b, c
5$:	ld	a, (hl)
	and	#0x7F
	cp	#' '
	jr	nc, 6$
	or	#0x80
6$:	ld	(hl), a
	inc	hl
	djnz	5$
	pop	bc
	ld	de, (stp)
	xor	a
	rst	#0x30
	.db	8
7$:	ld	hl, (stp)
	ld	a, (cls_)
	ld	e, a
	ld	d, #0
	add	hl, de
	ld	(stp), hl
	pop	bc
	inc	b
	ld	a, (rws)
	cp	b
	jr	nc, 2$
	ld	bc, (crow)
	ld	a, b
	ld	b, c
	ld	c, a
	jr	toat1
toat:	ld	c, #1
; row B, column C for the EDITOR
toat1:	ld	hl, #xbuf+100
	push	hl
	ld	(hl), #27
	inc	hl
	ld	(hl), #'='
	inc	hl
	ld	a, b
	add	a, #' '
	ld	(hl), a
	inc	hl
	ld	a, c
	add	a, #' '
	ld	(hl), a
	pop	de
	ld	bc, #4
	xor	a
	rst	#0x30
	.db	8
	ret
; the segments of the page, a stack which is not in them
con0:	pop	de
	ld	(ssp), sp
	ld	sp, #obuf
	in	a, (0xB1)
	ld	c, a
	in	a, (0xB2)
	ld	b, a
	push	bc
	ld	a, #0xFF
	out	(0xB2), a
	push	de
	ret
con9:	pop	de
	pop	bc
	ex	af, af'
	ld	a, c
	out	(0xB1), a
	ld	a, b
	out	(0xB2), a
	ex	af, af'
	ld	sp, (ssp)
	push	de
	ret
; C characters from obuf -> A = the error of the EXOS
con:	ld	a, (vdty)
	or	a
	jr	z, 1$
	push	bc
	call	vadr
	pop	bc
	jr	z, 1$
	push	bc			; (it is gone or somewhere else)
	call	vslow
	pop	bc
	jp	cslow
1$:	ld	a, c
	ld	(cnt2), a
	call	con0
	push	ix
	ld	a, (cnt2)
	ld	b, a
	call	inkm
	ld	hl, #obuf
	ld	a, (est)
	or	a
	jp	nz, cesc
cnext:	ld	a, b
	or	a
	jr	z, cend
; the characters which can be put at once: DE = the first one, C = how many
	ld	a, (cls_)
	dec	a
	ld	c, a
	ld	a, (ccol)
	sub	c
	jr	nc, cone		; behind the edge
	neg
	ld	c, a
	cp	b
	jr	c, 1$
	ld	c, b
1$:	ld	d, h
	ld	e, l
	push	bc
	ld	b, c
	ld	c, #0
2$:	ld	a, (hl)
	sub	#0x20
	cp	#0x80
	jr	nc, 3$
	inc	hl
	inc	c
	djnz	2$
3$:	ld	a, c
	pop	bc
	or	a
	jr	z, cone
	ld	c, a
	ld	a, (fresh)
	or	a
	call	nz, frsh
	push	bc
	push	hl
	call	putr
	pop	hl
	pop	bc
	ld	a, (ccol)
	ld	(rsta), a
	add	a, c
	ld	(ccol), a
	ld	a, b
	sub	c
	ld	b, a
	ld	a, #1
	ld	(wrt), a
	call	used
	call	nz, tail
	jp	cnext
cend:	xor	a
cend1:	pop	ix
	call	con9
	ret
cone:	ld	a, (hl)
	inc	hl
	dec	b
	push	hl
	push	bc
	ld	hl, #cone9
	push	hl
	cp	#13
	jr	z, cnl
	cp	#9
	jp	z, ctab
	cp	#26
	jp	z, cclr
	cp	#27
	jp	z, cesc0
	cp	#25
	jr	z, cbad
	cp	#24
	jr	z, cbad
	cp	#0x20
	ret	c
	cp	#0xA0
	jr	nc, chigh
	jp	covf
cone9:	pop	bc
	pop	hl
	jp	cnext
chigh:	cp	#0xC0
	jr	c, cbad
	cp	#0xF0
	ret	c
; only the EDITOR knows it: the rest goes there
cbad:	pop	hl
	pop	bc
	pop	hl
	inc	b
	dec	hl
	ld	(sav), hl
	ld	a, b
	ld	(cnt2+1), a
	pop	ix
	call	con9
	call	toslow
	ld	de, (sav)
	ld	bc, (cnt2)
	ld	c, b
	ld	b, #0
	xor	a
	rst	#0x30
	.db	8
	ret
cslow:	ld	b, #0
	ld	de, #obuf
	xor	a
	rst	#0x30
	.db	8
	ret
cnl:	ld	a, (fresh)
	or	a
	call	nz, frsh
	call	used
	ld	a, (wrt)
	jr	nz, 0$
	inc	a
0$:	or	a
	call	z, tail1
	xor	a
	ld	(wrt), a
	ld	a, #1
	ld	(ccol), a
	ld	a, (rws)
	ld	c, a
	ld	a, (crow)
	cp	c
	jr	nc, 1$
	inc	a
	ld	(crow), a
	call	used
	ret	z
	ld	c, #1
	jp	redr
1$:	ld	b, #1
	jp	scup
; the row crow is in use: the ones before it as well. NZ: a colour was used
used:	ld	a, (inkd)
	or	a
	ld	a, (crow)
	jr	nz, 1$
	push	hl
	ld	hl, #lrow
	cp	(hl)
	jr	c, 0$
	ld	(hl), a
0$:	pop	hl
	xor	a
	ret
1$:	push	hl
	push	bc
	ld	hl, #lrow
2$:	ld	a, (crow)
	dec	a
	cp	(hl)
	jr	c, 3$
	jr	z, 3$
	inc	(hl)
	push	hl
	ld	b, (hl)
	call	rowc
	pop	hl
	jr	2$
3$:	inc	a
	cp	(hl)
	jr	c, 4$
	ld	(hl), a
4$:	pop	bc
	pop	hl
	or	#1
	ret
; the blanks behind the cursor (tail: only if there is nothing else) have the colour of now
tail:	push	hl
	push	bc
	call	tlen
	ld	a, (ccol)
	cp	c
	jr	c, 9$
	ld	c, a
	ld	a, (m80)
	or	a
	ld	a, c
	jr	z, tail2
	ld	a, (crow)		; 80 columns: the blanks before it as well if it is alone in the row
	ld	b, a
	call	rowad
	ld	a, (rsta)
	ld	b, a
1$:	dec	b
	ld	a, #1
	jr	z, tail2
	ld	a, (hl)
	inc	hl
	and	#0x7F
	cp	#' '
	jr	z, 1$
	ld	a, c
	jr	tail2
9$:	pop	bc
	pop	hl
	ret
tail1:	push	hl
	push	bc
	call	tlen
	ld	a, (ccol)
	cp	c
	jr	nc, tail2
	ld	a, c
tail2:	ld	c, a
	call	redr
	pop	bc
	pop	hl
	ret
; C = the column behind the last character of the row crow
tlen:	ld	a, (crow)
	ld	b, a
	call	rowad
	ld	a, (cls_)
	ld	c, a
	ld	b, #0
	add	hl, bc
	inc	c
1$:	dec	hl
	ld	a, (hl)
	and	#0x7F
	cp	#' '
	ret	nz
	dec	c
	ld	a, c
	dec	a
	jr	nz, 1$
	ret
; the row crow from the column C on in the colour of now
redr:	ld	a, (cls_)
	sub	c
	ret	c
	inc	a
	ld	b, a			; characters
	push	bc
	ld	a, (crow)
	ld	b, a
	call	rowad
	pop	bc
	ld	d, #0
	ld	e, c
	dec	e
	add	hl, de
	ld	a, (ccol)
	push	af
	ld	a, c
	ld	(ccol), a
	ld	c, b
	ld	b, #0
	push	bc
	ld	de, #xbuf+90
	push	de
	ldir
	pop	de
	pop	bc
	call	putr
	pop	af
	ld	(ccol), a
	ret
ctab:	ld	a, (ccol)
	dec	a
	and	#0xF8
	add	a, #9
	ld	c, a
	ld	a, (cls_)
	sub	#2
	cp	c
	jr	nc, 1$
	ld	hl, (lrow)
	ld	a, (crow)
	cp	l
	jp	c, cnl
	call	cnl			; the last row of the text: it goes on in a new one
	ld	hl, (crow)
	ld	h, #0
	ld	de, #soft-1
	add	hl, de
	ld	(hl), #1
	ret
1$:
	ld	a, c
	ld	(ccol), a
	ret
; ESC: only the cursor is ours, the VIDEO gets the others with all that follows
cesc0:	pop	hl
	pop	bc
	pop	hl
	inc	b
	dec	hl
cesc:	ld	a, (est)
	or	a
	jr	nz, 1$
	ld	a, b
	cp	#4
	jr	c, 1$
	inc	hl
	ld	a, (hl)
	dec	hl
	cp	#'='
	jr	nz, 1$
	push	hl
	push	bc
	inc	hl
	inc	hl
	ld	a, (hl)
	sub	#' '
	ld	b, a
	inc	hl
	ld	a, (hl)
	sub	#' '
	ld	c, a
	ld	a, (rws)
	cp	b
	jr	c, 2$
	ld	a, (cls_)
	cp	c
	jr	c, 2$
	ld	a, b			; 0 = as it is
	or	a
	jr	z, 3$
	ld	(crow), a
3$:	ld	a, c
	or	a
	jr	z, 4$
	ld	(ccol), a
4$:	xor	a
	ld	(wrt), a
	pop	bc
	pop	hl
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	ld	a, b
	sub	#4
	ld	b, a
	jp	cnext
2$:	pop	bc
	pop	hl
1$:	ex	de, hl
	ld	c, b
	ld	b, #0
	ld	a, c
	cp	#2
	ld	a, #0
	jr	nc, 5$
	inc	a
5$:	ld	(est), a
	ld	ix, (vb)
	ld	a, (crow)
	ld	0x75(ix), a
	ld	a, (ccol)
	ld	0x76(ix), a
	ld	a, #102
	rst	#0x30
	.db	8
	ld	c, a
	ld	a, 0x75(ix)
	ld	(crow), a
	ld	a, 0x76(ix)
	ld	(ccol), a
	ld	a, c
	jp	cend1
inkm:	push	hl
	push	de
	ld	hl, (vb)
	ld	de, #0x6F
	add	hl, de
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	ld	a, h
	ld	h, l
	ld	l, a
	ld	(mkc), hl
	ld	a, h
	or	l
	jr	z, 1$
	ld	(inkd), a
1$:	pop	de
	pop	hl
	ret
cclr:	call	sofz
	ld	hl, #0x0101
	ld	(crow), hl
	ld	b, #0
1$:	inc	b
	push	bc
	call	rowc
	pop	bc
	ld	a, (rws)
	cp	b
	jr	nz, 1$
	ret
; row B: HL = its characters. Keeps BC
rowof:	ld	hl, (vp)
	ld	a, b
	dec	a
	add	a, a
	ld	e, a
	ld	d, #0
	add	hl, de
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ret
rowad:	call	rowof
	ld	hl, (sh)
	add	hl, de
	ret
; DE = offset of a row -> HL = its address for the Nick. Keeps BC, DE
rown:	ld	hl, (px)
	ld	a, (m80)
	or	a
	jr	z, 1$
	push	de
	add	hl, de
	ex	de, hl			; + 9 * DE
	pop	hl
	push	hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, de
	pop	de
	ret
1$:	add	hl, de
	ret
; HL = an address of the Nick: its segment into page 1
map1:	ld	a, h
	rlca
	rlca
	or	#0xFC
	out	(0xB1), a
	res	7, h
	set	6, h
	ret
; clears the row B
rowc:	call	rowad
	push	de
	ld	d, h
	ld	e, l
	inc	de
	ld	a, (cls_)
	ld	c, a
	dec	c
	ld	b, #0
	ld	a, (mkc)
	or	#' '
	ld	(hl), a
	ldir
	pop	de
	ld	a, (mkp)
	ld	c, a
	ld	a, (m80)
	or	a
	ret	z
	call	rown
	ld	b, #9			; 9 * 80 bytes
1$:	push	bc
	push	hl
	call	map1
	ld	a, h
	cp	#0x7F
	jr	nc, 3$
2$:	ld	(hl), c
	ld	d, h
	ld	e, l
	inc	de
	ld	bc, #79
	ldir
	jr	4$
3$:	ld	b, #80			; (perhaps into the next segment)
31$:	ld	(hl), c
	inc	hl
	bit	7, h
	call	nz, nseg
	djnz	31$
4$:	pop	hl
	ld	de, #80
	add	hl, de
	pop	bc
	djnz	1$
	ret
nseg:	in	a, (0xB1)
	inc	a
	out	(0xB1), a
	ld	h, #0x40
	ret
; C characters from DE at the cursor
putr:	push	de
	push	bc
	ld	a, (crow)
	ld	b, a
	call	rowad
	push	de
	ld	a, (ccol)
	dec	a
	ld	e, a
	ld	d, #0
	add	hl, de
	pop	de
	ex	(sp), hl		; (the count)
	ld	c, l
	ld	b, l
	pop	hl
	ex	de, hl			; DE = the place, HL = the offset
	ex	(sp), hl		; HL = the text
	push	hl
	push	bc
	ld	a, (mkc)
	ld	c, a
1$:	ld	a, (hl)
	and	#0x7F
	or	c
	ld	(de), a
	inc	hl
	inc	de
	djnz	1$
	pop	bc
	pop	hl
	pop	de			; the offset
	ld	a, (m80)
	or	a
	ret	z
	push	hl
	call	rown
	ld	a, (ccol)
	dec	a
	ld	e, a
	ld	d, #0
	add	hl, de
	pop	de			; DE = the text, HL = the points, C = how many
	ld	b, #9
	ld	a, #0xB4
	ld	(pfh+1), a
	ld	a, #0x80
	ld	(pfl+1), a
	ld	a, (mkp)
	ld	(pfm+1), a
pt2:	push	bc
	push	hl
	push	de
	call	map1
	ld	b, c
	ld	c, l
	ld	a, h
	ld	l, b			; BC = the points, IXH = how many
	ld	b, a
	ld	a, l
	.db	0xDD, 0x67		; ld ixh, a
pfh:	ld	h, #0
pt3:	ld	a, (de)
	inc	de
	and	#0x7F
pfl:	or	#0
	ld	l, a
	ld	a, (hl)
pfm:	or	#0
	ld	(bc), a
	inc	bc
	bit	7, b
	jr	z, pt4
	in	a, (0xB1)
	inc	a
	out	(0xB1), a
	ld	b, #0x40
pt4:	.db	0xDD, 0x25		; dec ixh
	jr	nz, pt3
	ld	hl, #pfl+1
	ld	a, (hl)
	xor	#0x80
	ld	(hl), a
	jp	m, pt5
	ld	hl, #pfh+1
	inc	(hl)
pt5:	pop	de
	pop	hl
	ld	bc, #80
	add	hl, bc
	pop	bc
	djnz	pt2
	ret
; the character A does not fit into the line: the next one, with the word before it
covf:	cp	#' '			; a blank may stand in the last column but one
	jr	nz, 0$
	ld	hl, (ccol)
	ld	a, (cls_)
	dec	a
	cp	l
	ld	a, #' '
	jr	nz, 0$
	ld	hl, #xbuf
	ld	(hl), a
	ex	de, hl
	ld	c, #1
	call	putr
	ld	hl, #ccol
	inc	(hl)
	ld	a, #1
	ld	(wrt), a
	call	used
	ret	z
	jp	tail
0$:	push	af
	ld	hl, #soft
	ld	a, (crow)
	ld	b, a
	ld	e, a
	ld	d, #0
	add	hl, de
	ld	a, (hl)
	or	a
	jr	nz, 2$			; it goes on in the next row
	ld	a, (rws)
	cp	b
	jr	nz, 1$
	push	bc
	ld	b, #1
	call	scup
	pop	bc
	dec	b
	ld	a, b
	ld	(crow), a
	jr	11$
1$:	push	bc
	inc	b
	ld	a, (lrow)
	cp	b
	jr	c, 10$
	inc	a
	ld	(lrow), a
10$:	call	scdn
	pop	bc
11$:	ld	hl, #soft
	ld	e, b
	ld	d, #0
	add	hl, de
	ld	(hl), #1
2$:	ld	hl, (ccol)		; from the last column: nothing moves
	ld	a, (cls_)
	cp	l
	jr	nz, 20$
	call	covi
	jr	7$
20$:
	call	rowad
	ld	a, (cls_)
	sub	#2
	ld	c, a
	ld	e, a
	ld	d, #0
	add	hl, de			; (behind the last one)
	ld	b, #0
3$:	dec	hl
	ld	a, (hl)
	call	wchr
	jr	nc, 4$
	inc	b
	dec	c
	jr	nz, 3$
	ld	b, #0			; one word fills the line
4$:	ld	a, c			; the place is blank
	inc	a
	ld	(ccol), a
	ld	a, b
	or	a
	push	bc
	push	hl
	call	z, covi
	pop	hl
	pop	bc
	jr	z, 7$
	inc	hl
	ld	de, #xbuf
	push	bc
	ld	c, b
	ld	b, #0
	ldir
	pop	bc
	push	bc
	call	blan
	call	covi
	pop	bc
	push	bc
	call	cov9
	ld	c, b
	ld	de, #xbuf
	call	putr
	pop	bc
	ld	a, b
	inc	a
	ld	(ccol), a
	jr	71$
7$:	call	cov9
71$:	pop	af
	pop	hl			; the character once more
	pop	bc
	pop	hl
	inc	b
	dec	hl
	jp	cnext
covi:	ld	a, (inkd)
	or	a
	ld	a, (ccol)
	ld	c, a
	call	nz, redr
	xor	a
	ret
cov9:	ld	hl, #crow
	inc	(hl)
	ld	a, #1
	ld	(ccol), a
	ret
; carry: A belongs to a word for the EDITOR
wchr:	and	#0x7F
	cp	#0x27
	jr	z, 1$
	cp	#'.'
	jr	z, 1$
	cp	#'0'
	ccf
	ret	nc
	cp	#'9'+1
	ret	c
	and	#0xDF
	cp	#'A'
	ccf
	ret	nc
	cp	#'Z'+1
	ret
1$:	scf
	ret
; B blanks at the cursor
blan:	ld	c, b
	ld	hl, #xbuf+90
	ld	d, h
	ld	e, l
1$:	ld	(hl), #' '
	inc	hl
	djnz	1$
	jp	putr
; the rows B ... the last one go up / down, one row is blank then
scup:	ld	a, (irow)
	dec	a
	ld	(irow), a
	call	lpt
	jr	nz, sexu
	push	bc
	call	rowof			; DE = the first one, it will be the last one
	ld	a, (rws)
	sub	b
	jr	z, 2$
	push	de
	dec	hl
	ld	d, h
	ld	e, l
	inc	hl
	inc	hl
	add	a, a
	ld	c, a
	push	bc
	ld	b, #0
	ldir
	pop	bc
	ex	de, hl
	pop	de
	ld	(hl), e
	inc	hl
	ld	(hl), d
	ld	hl, #soft		; soft: the same
	ld	e, b
	ld	d, #0
	add	hl, de
	ld	d, h
	ld	e, l
	inc	hl
	srl	c
	ld	b, #0
	ldir
2$:	pop	bc
	call	lput
	ld	a, (rws)
	jr	snew
scdn:	call	lpt
	jr	nz, sexd
	push	bc
	ld	c, b
	ld	a, (rws)
	ld	b, a
	call	rowof			; DE = the last one, it will be the first one
	ld	a, b
	sub	c
	jr	z, 2$
	push	de
	ld	d, h
	ld	e, l
	dec	hl
	dec	hl
	add	a, a
	ld	c, a
	ld	b, #0
	push	bc
	lddr
	pop	bc
	ex	de, hl
	pop	de
	ld	(hl), d
	dec	hl
	ld	(hl), e
	ld	hl, #soft
	ld	a, (rws)
	ld	e, a
	ld	d, #0
	add	hl, de
	push	hl
	ld	d, h
	ld	e, l
	dec	hl
	srl	c
	lddr
	pop	hl
	ld	(hl), b			; (its other half has gone)
2$:	pop	bc
	call	lput
	ld	a, b
; the row A is a new one
snew:	ld	b, a
	ld	hl, #soft
	ld	e, a
	ld	d, #0
	add	hl, de
	ld	(hl), d
	jp	rowc
; the page is not on the screen as we think: the VIDEO does it
sexu:	ld	a, #'U'
	jr	sexd1
sexd:	ld	a, #'D'
sexd1:	ld	hl, #xbuf+100
	push	hl
	ld	(hl), #27
	inc	hl
	ld	(hl), a
	inc	hl
	ld	a, b
	add	a, #' '
	ld	(hl), a
	inc	hl
	ld	a, (rws)
	add	a, #' '
	ld	(hl), a
	pop	de
	ld	bc, #4
	ld	a, #102
	rst	#0x30
	.db	8
	ret
; the entries of the line table for the rows from B on: HL = the address in the first one, at lptp. NZ: they are not one after the other
lptp	= RV+250
lpt:	push	bc
	call	rowof
	call	rown
	ex	de, hl			; DE = the address of the row
	ld	hl, #0xB914
	ld	c, #27
1$:	ld	a, (hl)
	inc	hl
	cp	e
	jr	nz, 2$
	ld	a, (hl)
	cp	d
	jr	z, 3$
2$:	ld	a, l
	add	a, #15
	ld	l, a
	jr	nc, 21$
	inc	h
21$:	dec	c
	jr	nz, 1$
	pop	bc
	inc	c
	ret
3$:	dec	hl
	ld	(lptp), hl
4$:	ld	a, (rws)		; the others
	cp	b
	jr	z, 6$
	inc	b
	ld	de, #16
	add	hl, de
	push	hl
	call	rowof
	call	rown
	ex	de, hl
	pop	hl
	ld	a, (hl)
	cp	e
	jr	nz, 6$
	inc	hl
	ld	a, (hl)
	dec	hl
	cp	d
	jr	z, 4$
6$:	pop	bc
	ret
lput:	push	bc
	ld	hl, (lptp)
1$:	push	hl
	call	rowof
	call	rown
	ex	de, hl
	pop	hl
	ld	(hl), e
	inc	hl
	ld	(hl), d
	ld	de, #15
	add	hl, de
	ld	a, (rws)
	cp	b
	jr	z, 2$
	inc	b
	jr	1$
2$:	pop	bc
	ret
; ---- INPUT from the keyboard, a line into lbuf: the keys which the EDITOR knows
ged:	call	flsh
	xor	a
	ld	(gl_), a
	ld	(gp), a
	ld	bc, (crow)
	ld	(irow), bc
gkey:	call	gcon
	ld	a, #105
	rst	#0x30
	.db	5
	or	a
	ret	nz
	push	bc
	call	gcof
	pop	bc
	ld	hl, #gkey
	push	hl
	ld	a, b
	ld	bc, (gl_)		; C = the length, B = the place
	ld	hl, #lbuf
	ld	e, b
	ld	d, #0
	add	hl, de			; the character under the cursor
	cp	#13
	jr	z, gret
	cp	#0xA4
	jr	z, gera
	cp	#0xA0
	jp	z, gdel
	cp	#0xA8
	jp	z, gins
	cp	#0xB8
	jp	z, glef
	cp	#0xBC
	jp	z, grig
	cp	#0x20
	ret	c
	cp	#0xA0
	ret	nc
	ld	e, a			; a character: in place of the old one
	ld	a, b
	cp	c
	jr	c, 1$
	cp	#250
	ret	nc
	inc	a
	ld	(gl_), a
1$:	ld	(hl), e
	ld	hl, #gp
	inc	(hl)
	ld	a, e
	call	outc
	jp	flsh
gret:	pop	hl
	ld	b, #0
	ld	hl, #lbuf
	add	hl, bc
	ld	(hl), b
	call	gfit
	call	c, gpos0
	call	prnl
	call	flsh
	xor	a
	ret
gera:	ld	a, b
	or	a
	ret	z
	call	gfit
	jr	nc, 2$
	call	glef
	dec	hl
	ld	bc, (gl_)
	jr	gdel
2$:	ld	hl, #gl_		; more than one row: only at the end
	dec	(hl)
	inc	hl
	dec	(hl)
	ld	hl, (crow)		; L = the row, H = the column
	dec	h
	jr	nz, 3$
	dec	l
	ld	(crow), hl
	call	con0
	call	gend
	call	con9
3$:	ld	a, h
	ld	(ccol), a
	push	hl
	ld	a, #' '
	call	outc
	call	flsh
	pop	hl
	ld	(crow), hl
	ret
gdel:	ld	a, c
	sub	b
	ret	z
	call	gfit
	ret	nc
	ld	d, h
	ld	e, l
	inc	hl
	push	bc
	ld	c, a
	ld	b, #0
	ldir
	pop	bc
	dec	c
	ld	a, c
	ld	(gl_), a
; the line from B on once more, a blank at the end
gtail:	ld	a, #' '
	ld	hl, #lbuf
	ld	e, c
	ld	d, #0
	add	hl, de
	ld	(hl), a
	ld	e, b
	ld	hl, #lbuf
	add	hl, de
	ex	de, hl
	ld	a, c
	sub	b
	inc	a
	ld	c, a
	ld	b, #0
	call	outs
	call	flsh
	ld	a, (gp)
	jr	gposa
gins:	ld	a, b
	cp	c
	ret	z
	inc	c
	call	gfit
	ret	nc
	ld	a, c
	ld	(gl_), a
	push	bc
	ld	hl, #lbuf
	ld	b, #0
	add	hl, bc
	ld	d, h
	ld	e, l
	dec	hl
	pop	bc
	push	bc
	ld	a, c
	sub	b
	ld	c, a
	ld	b, #0
	lddr
	ld	a, #' '
	ld	(de), a
	pop	bc
	jr	gtail
glef:	ld	a, b
	or	a
	ret	z
	dec	a
	jr	gpos
grig:	ld	a, b
	cp	c
	ret	z
	inc	a
gpos:	ld	c, a
	call	gfit
	ret	nc
	ld	a, c
gposa:	ld	(gp), a
gposb:	ld	hl, (irow)
	add	a, h
	ld	h, a
	ld	(crow), hl
	ret
gpos0:	ld	a, (gl_)
	jr	gposb
; carry: C characters (or the whole line) end in the row where they begin
gfit:	push	af
	push	bc
	ld	a, (gl_)
	cp	c
	jr	nc, 1$
	ld	a, c
1$:	ld	b, a
	ld	a, (icol)
	add	a, b
	jr	c, 2$
	ld	b, a
	ld	a, (cls_)
	cp	b
	ccf
	jr	3$
2$:	or	a
3$:	pop	bc
	jr	c, 4$
	pop	af
	or	a
	ret
4$:	pop	af
	scf
	ret
; HL = the row L: H = the column of the last character there
gend:	push	hl
	ld	b, l
	call	rowad
	ld	a, (cls_)
	sub	#2
	ld	c, a
	ld	b, #0
	add	hl, bc
1$:	dec	hl
	ld	a, (hl)
	and	#0x7F
	cp	#' '
	jr	nz, 2$
	dec	c
	jr	nz, 1$
	inc	c
2$:	pop	hl
	ld	h, c
	ret
; the cursor: gch = the character under it
gch	= RV+243
vpt	= RV+248
argp	= RV+246		; PROGRAM (...): the next value that came with CHAIN
gcon:	call	con0
	push	ix
	call	gcel
	ld	a, (hl)
	ld	(gch), a
	ld	hl, (vb)
	ld	de, #0x71
	add	hl, de
	ld	a, (hl)			; its colour
	ld	(mkp), a
	inc	hl
	ld	a, (hl)
	and	#0x80
	ld	(mkc), a
	ld	de, #gcch
gput:	ld	c, #1
	call	putr
	pop	ix
	call	con9
	ret
gcch:	.db	0x0E
gcof:	call	con0
	push	ix
	call	inkm
	ld	de, #gch
	ld	a, (m80)
	or	a
	jr	nz, gput
	ld	a, (de)
	and	#0x80
	ld	(mkc), a
	jr	gput
; HL = the place of the cursor
gcel:	ld	a, (crow)
	ld	b, a
	call	rowad
	ld	a, (ccol)
	dec	a
	ld	e, a
	ld	d, #0
	add	hl, de
	ret
; the cursor of the VIDEO off
vcof:	ld	de, #sco
	ld	bc, #2
	ld	a, #102
	rst	#0x30
	.db	8
	ret
sco:	.db	27, 'o'

; ---- keys
getk::	ld	a, #105			; GET, INKEY$: a text, empty when there is no key
	rst	#0x30
	.db	9
	call	exo
	ld	hl, #sempty
	ld	a, c
	or	a
	ret	nz
	ld	a, #105
	rst	#0x30
	.db	5
	call	exo
	ld	a, b
	jp	sch1
; GET £n
getc::	call	toint
	ld	a, l
	or	a
	jr	nz, 1$
	ld	a, (fst)
	or	a
	call	nz, toslow
	xor	a
1$:	rst	#0x30
	.db	5
	call	exo
	ld	a, b
	jp	sch1
; LOOK: the point of the graphics page chn
look::	call	flsh
	ld	a, (chn)
	rst	#0x30
	.db	5
	call	exo
	ld	l, b
	jp	nbyte
tobc::	call	toint			; -> BC
	ld	b, h
	ld	c, l
	ret
; CLEAR SCREEN: the text page, the graphics page if there is one
cls::	xor	a
	call	chset
	ld	a, #26
	call	outc
	call	flsh
	ld	b, #26
	ld	a, #101
	rst	#0x30
	.db	7
	ret
joy::	call	toint
	ld	c, l
	ld	a, #105
	ld	b, #9
	rst	#0x30
	.db	11
	call	exo
	ld	l, c
	jp	nbyte
; SET FKEY n text: n has been pushed
fkey::	call	chks
	ex	(sp), hl
	pop	de
	push	hl			; (the way back)
	pop	ix
	pop	af
	pop	hl
	push	ix
	push	de
	call	toint
	ld	c, l
	pop	de
	ld	a, #105
	ld	b, #8
	jp	disp

; ---- INPUT. The channel is in chn (0: a question first, HL = its text)
inpq::	ld	hl, #squest		; without a PROMPT
	ld	a, (chn)
	or	a
	jr	nz, inp0
inpb::	call	prstr
inp0::	call	flsh
	ld	hl, #lbuf
	ld	(bufp), hl
	ld	a, (chn)
	or	a
	jr	nz, 5$
	ld	a, (fst)
	or	a
	jr	z, 5$
	call	ged
	call	exo
	xor	a
	ld	(misf), a
	ret
5$:	ld	hl, #lbuf
	ld	b, #0			; characters
1$:	push	bc
	push	hl
	ld	a, (chn)
	rst	#0x30
	.db	5
	ld	e, b
	pop	hl
	pop	bc
	or	a
	jr	z, 2$
	ld	c, a
	ld	a, b
	or	a
	ld	a, c
	jr	nz, 3$			; (the end of a file after some characters: a line)
	cp	#0xE4			; IF MISSING
	jp	nz, exerr
	ld	a, (misf)
	or	a
	ld	a, c
	jp	z, exerr
	xor	a
	ld	(misf), a
	scf
	ret
2$:	ld	a, e
	cp	#10
	jr	z, 1$
	cp	#13
	jr	z, 3$
	cp	#26
	jr	z, 1$
	ld	a, b
	cp	#254
	jr	nc, 1$
	ld	(hl), e
	inc	hl
	inc	b
	jr	1$
3$:	xor	a
	ld	(hl), a
	ld	(misf), a
	ret
; INPUT IF MISSING: carry = there was nothing more. inpm: "? " on the channel 0, inmp: the PROMPT HL
inpm::	ld	hl, #squest
	ld	a, (chn)
	or	a
	jr	nz, inmp1
inmp::	call	prstr
inmp1:	ld	a, #1
	ld	(misf), a
	jp	inp0
; the next item up to a comma: HL, B; Z: nothing is left
initm:	ld	hl, (bufp)
	ld	a, (hl)
	or	a
	jr	nz, 1$
	push	hl			; one more line is needed
	pop	de
	ld	de, #lbuf
	sbc	hl, de
	jr	z, 1$			; (an empty line is an empty item)
	ld	hl, #squest
	ld	a, (chn)
	or	a
	push	af
	call	z, inpb
	pop	af
	call	nz, inp0
1$:	ld	hl, (bufp)
11$:	ld	a, (hl)
	cp	#' '
	jr	nz, 2$
	inc	hl
	jr	11$
2$:	ld	d, h
	ld	e, l
	cp	#'"'
	jr	nz, 5$
	inc	de			; "..."
	inc	hl
	ld	b, #0
3$:	ld	a, (hl)
	or	a
	jr	z, 7$
	cp	#'"'
	jr	z, 4$
	inc	hl
	inc	b
	jr	3$
4$:	inc	hl
	ld	a, (hl)
	or	a
	jr	z, 7$
	cp	#','
	jr	nz, 4$
	jr	6$
5$:	ld	b, #0
52$:	ld	a, (hl)
	or	a
	jr	z, 7$
	cp	#','
	jr	z, 6$
	inc	hl
	inc	b
	jr	52$
6$:	inc	hl
	ld	a, (hl)			; (a comma at the end: one more item, an empty one)
	or	a
	jr	nz, 7$
	ld	(hl), #' '
	inc	hl
	ld	(hl), a
	dec	hl
7$:	ld	(bufp), hl
	ex	de, hl
	ret
squest:	.db	2
	.ascii	"? "
; a number, a text, the whole line
inn::	call	initm
	push	hl
	push	bc
	ld	a, b
	call	inst
	pop	bc
	pop	de
	jp	rdnum
ins::	call	initm
	ld	a, b
; A characters from HL as a text
inst:	push	hl
	call	sal
	pop	bc
	push	hl
	ld	a, (hl)
	ld	h, b
	ld	l, c
	ld	c, a
	ld	b, #0
	or	a
	jr	z, 1$
	ldir
1$:	pop	hl
	ret
inl::	ld	hl, #lbuf
	push	hl
	ld	b, #0
1$:	ld	a, (hl)
	or	a
	jr	z, 2$
	inc	hl
	inc	b
	jr	1$
2$:	ld	a, b
	pop	hl
	jr	inst

; ---- files. OPEN: the channel is pushed, HL = the name; C = 1 open, 2 create
open::	call	chks
	push	bc
	ld	de, #xbuf
	ld	c, (hl)
	ld	b, #0
	inc	bc
	ldir
	pop	bc
	pop	de
	pop	af
	pop	hl
	push	de
	push	bc
	call	toint
	pop	bc
	ld	a, l
	ld	de, #xbuf
	dec	c
	jr	z, 1$
	rst	#0x30
	.db	2
	call	vdy
	jp	exo
1$:	jp	opn1
close::	call	toint
	ld	a, l
	or	a
	jr	nz, 1$
	ld	hl, #fst		; £0: only the EDITOR is one of the EXOS
	ld	c, (hl)
	ld	(hl), a
	dec	c
	ret	z
1$:	call	close1
	jp	exo

; ---- sound: the block of 12 bytes
sndb::	ld	hl, #sdef
	ld	de, #sbl
	ld	bc, #12
	ldir
	ret
sdef:	.db	27, 'S', 255, 0, 0x4A, 255, 255, 0, 0, 50, 0, 0
sbl:	.db	27, 'S', 255, 0, 0x4A, 255, 255, 0, 0, 50, 0, 0
; one byte of the block: C = its place
sndy::	push	bc
	call	toint
	ex	de, hl
	pop	bc
	ld	b, #0
	ld	hl, #sbl
	add	hl, bc
	ld	(hl), e
	ret
sndd::	call	toint			; DURATION
	ld	(sbl+9), hl
	ret
sndc::	call	toint			; SYNC
	ld	a, l
sndf:	ld	hl, #sbl+11
	or	(hl)
	ld	(hl), a
	ret
sndi::	ld	a, #0x80		; INTERRUPT
	jr	sndf
sndp::	call	pit512			; PITCH
	ld	(sbl+3), hl
	ret
snds::	ld	de, #sbl
	ld	bc, #12
	ld	a, #103
	rst	#0x30
	.db	8
	jp	exo
; A, HL * 512
pit512:	ld	b, a
	ex	de, hl
	ld	hl, #512
	xor	a
	call	nmul
	jp	toint
; ENVELOPE: CALL envb with the number; envp with pitch, left, right, duration (three of them pushed); envr RELEASE; envs
envb::	call	toint
	ld	a, l
	ld	(envl+2), a
	ld	a, #255
	ld	(envl+4), a
	xor	a
	ld	(envl+3), a
	ld	hl, #envl+5
	ld	(envq), hl
	ret
envp::	call	toint
	ld	(tmp3), hl
	ld	a, (envl+3)
	cp	#12
	jp	nc, eunexp
	pop	iy
	pop	af
	pop	hl
	call	toint
	ld	a, l
	ld	(tmp2), a		; right
	pop	af
	pop	hl
	call	toint
	ld	a, l
	ld	(tmp2+1), a
	pop	af
	pop	hl
	call	pit512
	ex	de, hl
	ld	hl, (envq)
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	ld	a, (tmp2+1)
	ld	(hl), a
	inc	hl
	ld	a, (tmp2)
	ld	(hl), a
	inc	hl
	ld	de, (tmp3)
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	ld	(envq), hl
	ld	hl, #envl+3
	inc	(hl)
	jp	(iy)
envr::	ld	a, (envl+3)
	ld	(envl+4), a
	ret
envs::	ld	hl, (envq)
	ld	de, #envl
	or	a
	sbc	hl, de
	ld	b, h
	ld	c, l
	ld	a, #103
	rst	#0x30
	.db	8
	jp	exo
envq:	.dw	0
envl:	.db	27, 'E', 0, 0, 0
	.ds	72

; ---- the rest
; WAIT DELAY seconds: the 50 Hz interrupt
wdly::	ex	de, hl
	ld	b, a
	ld	hl, #50
	xor	a
	call	nmul
	call	toint
1$:	ld	a, h
	or	l
	ret	z
	halt
	dec	hl
	jr	1$
ping::	ld	a, #103
	ld	b, #7
	rst	#0x30
	.db	7
	jp	exo
stime::	rst	#0x30
	.db	32
	ld	a, c			; hours, minutes D, seconds E
	ld	b, d
	ld	c, e
	call	tsta
	ld	a, #':'
	call	tsep
	ld	a, b
	call	tbcd
	ld	a, #':'
	call	tsep
	ld	a, c
	call	tbcd
	jr	tend
sdate::	rst	#0x30
	.db	34
	push	de			; years since 1980 C, month D, day E
	ld	a, c
	add	a, #0x80
	daa
	ld	b, #0x19
	jr	nc, 1$
	ld	b, #0x20
1$:	ld	c, a
	ld	a, b
	call	tsta
	ld	a, c
	call	tbcd
	pop	bc
	ld	a, b
	call	tbcd
	ld	a, c
	call	tbcd
tend:	ld	a, l
	sub	#<(nbuf+1)
	ld	(nbuf), a
	ld	hl, #nbuf
	jp	sdup
tsta:	ld	hl, #nbuf+1
tbcd:	push	af
	rrca
	rrca
	rrca
	rrca
	call	1$
	pop	af
1$:	and	#15
	add	a, #'0'
tsep:	ld	(hl), a
	inc	hl
	ret
sver::	call	slit
	.db	4
	.ascii	"BASC"
	ret
; RND: ten digits; RND(n): 0 ... n - 1. Two shift registers of 16 bits, their sum
rnd8:	push	hl
	push	de
	ld	hl, (rnds)
	ld	de, (rnds+2)
	add	hl, hl
	jr	nc, 1$
	ld	a, l
	xor	#0x2D
	ld	l, a
1$:	ld	(rnds), hl
	ex	de, hl
	add	hl, hl
	jr	nc, 2$
	ld	a, l
	xor	#0x2B
	ld	l, a
	ld	a, h
	xor	#0x10
	ld	h, a
2$:	ld	(rnds+2), hl
	add	hl, de
	ld	a, h
	xor	l
	pop	de
	pop	hl
	ret
rnd16:	call	rnd8
	ld	h, a
	call	rnd8
	ld	l, a
	ret
rnd::	ld	hl, #FA
	ld	b, #10
	xor	a
1$:	ld	(hl), a
	inc	hl
	djnz	1$
	ld	hl, #FA+5
	ld	b, #5
2$:	push	bc
3$:	call	rnd8			; two digits
	cp	#200
	jr	nc, 3$
	cp	#100
	jr	c, 4$
	sub	#100
4$:	ld	c, #0xF0
5$:	ld	b, a
	ld	a, c
	add	a, #0x10
	ld	c, a
	ld	a, b
	sub	#10
	jr	nc, 5$
	add	a, #10
	or	c
	ld	(hl), a
	inc	hl
	pop	bc
	djnz	2$
	ld	a, #0x3F
	ld	(FA+1), a
	call	fnorm
	jp	pack
rndn::	call	toint
	ld	a, h
	or	l
	jp	z, bfals
	push	hl
	call	rnd16
	ex	de, hl
	pop	bc			; DE * BC / 65536
	ld	hl, #0
	ld	a, #16
1$:	srl	b
	rr	c
	jr	nc, 2$
	add	hl, de
2$:	rr	h
	rr	l
	dec	a
	jr	nz, 1$
	jp	pos16
rndz::	rst	#0x30			; RANDOMIZE
	.db	32
	ld	a, r
	ld	h, a
	ld	l, e
	ld	a, l
	or	h
	jr	nz, 1$
	inc	l
1$:	ld	(rnds), hl
	ld	a, r
	xor	d
	ld	h, a
	ld	a, l
	or	#1
	ld	l, a
	ld	(rnds+2), hl
	ld	b, #20
2$:	call	rnd8
	djnz	2$
	ret
; RGB(r, g, b): two of them have been pushed
rgb::	call	10$
	srl	e
	ld	a, e			; blue: bits 2, 5
	and	#1
	rrca
	rrca
	rrca
	ld	c, a
	bit	1, e
	jr	z, 1$
	set	2, c
1$:	pop	ix
	pop	af
	pop	hl
	push	ix
	push	bc
	call	10$			; green: 1, 4, 7
	pop	bc
	bit	2, e
	jr	z, 2$
	set	1, c
2$:	bit	1, e
	jr	z, 3$
	set	4, c
3$:	bit	0, e
	jr	z, 4$
	set	7, c
4$:	pop	ix
	pop	af
	pop	hl
	push	ix
	push	bc
	call	10$			; red: 0, 3, 6
	pop	bc
	bit	2, e
	jr	z, 5$
	set	0, c
5$:	bit	1, e
	jr	z, 6$
	set	3, c
6$:	bit	0, e
	jr	z, 7$
	set	6, c
7$:	ld	l, c
	jp	nbyte
10$:	ex	de, hl
	ld	b, a
	ld	hl, #7
	xor	a
	call	nmul
	call	toint
	ld	a, l
	cp	#8
	jr	c, 11$
	ld	a, #7
11$:	ld	e, a
	ret
peek::	call	toint
	ld	l, (hl)
	jp	nbyte
in::	call	toint
	ld	c, l
	ld	b, h
	in	l, (c)
	jp	nbyte
; POKE a, v / OUT p, v
poke::	call	toint
	ld	c, l
	pop	de
	pop	af
	pop	hl
	push	de
	call	toint
	ld	(hl), c
	ret
out::	call	toint
	ld	e, l
	pop	ix
	pop	af
	pop	hl
	push	ix
	call	toint
	ld	b, h
	ld	c, l
	out	(c), e
	ret
; SPEEK(s, a), SPOKE s, a, v: through the window 1 (this library is in the window 0)
speek::	call	toint
	ex	de, hl
	pop	ix
	pop	af
	pop	hl
	push	ix
	call	toint
	ex	de, hl
	call	win1
	ld	l, (hl)
	out	(c), b
	ei
	jp	nbyte
win1:	res	7, h
	set	6, h
	ld	c, #0xB1
	di
	in	b, (c)
	out	(c), e
	ret
spoke::	call	toint
	push	hl
	pop	iy
	pop	ix
	pop	af
	pop	hl
	call	toint
	ex	de, hl
	pop	af
	pop	hl
	push	ix
	call	toint
	ex	de, hl
	call	win1
	push	iy
	pop	de
	ld	(hl), e
	out	(c), b
	ei
	ret
; USR(address, value)
usr::	call	toint
	pop	ix
	pop	af
	pop	de
	push	ix
	push	hl
	ex	de, hl
	call	toint
	pop	de
	ex	de, hl
	call	1$
	jp	pos16
1$:	push	de
	ret
; ALLOCATE n, CODE x = text (the address comes back)
alloc::	call	toint
	ex	de, hl
	ld	hl, (base)
	ld	(allo), hl
	add	hl, de
	jp	c, emem
	bit	7, h
	jp	nz, emem
	ld	(base), hl
	ld	(arp), hl
	ld	(alle), hl
	ret
code::	call	chks
	ld	de, (allo)
	ld	c, (hl)
	ld	b, #0
	inc	hl
	push	hl
	ld	hl, (alle)
	or	a
	sbc	hl, de
	jr	c, 1$
	sbc	hl, bc
	jr	c, 1$
	pop	hl
	push	de
	ld	a, c
	or	a
	jr	z, 2$
	ldir
2$:	ld	(allo), de
	pop	hl
	jp	pos16
1$:	ld	hl, #5120
	jp	err
free::	ld	hl, #0
	add	hl, sp
	ld	de, (arp)
	or	a
	sbc	hl, de
	jp	pos16
; SIZE, LBOUND, UBOUND: DE = the descriptor (+ 4 for the second dimension)
alb::	ex	de, hl
	inc	hl
	inc	hl
alb1:	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	xor	a
	ret
asz::	ld	hl, #4
	add	hl, de
	jr	alb1
aub::	push	de
	call	asz
	pop	de
	push	hl
	call	alb
	pop	de
	add	hl, de
	dec	hl
	ret

;======== PRINT USING ==================================================
; usin, usat: the place in the text, the characters left; usn: 1 = something has been printed with it
usb::	call	chks
	ld	(usfm), hl
	xor	a
	ld	(usn), a
usre:	ld	hl, (usfm)
	ld	a, (hl)
	ld	(usat), a
	inc	hl
	ld	(usin), hl
	ret
usadv:	ld	hl, (usin)		; one character on
	inc	hl
	ld	(usin), hl
	ld	hl, #usat
	dec	(hl)
	ret
; prints up to the next field
usf:	ld	a, (usat)
	or	a
	jr	nz, 2$
	ld	a, (usn)
	or	a
	jp	z, eusno
	xor	a
	ld	(usn), a
	call	prnl
	call	usre
	jr	usf
2$:	call	isfs
	jr	c, 3$
	ld	a, (hl)
	call	outc
	call	usadv
	jr	usf
3$:	ld	a, #1
	ld	(usn), a
	ret
; carry: a field begins at usin (HL)
isfs:	ld	hl, (usin)
	ld	b, a
	ld	a, (hl)
	call	10$
	ret	c
	cp	#'<'
	jr	z, 9$
	cp	#'>'
	jr	z, 9$
	call	11$
	ret	nc
	dec	b
	ret	z			; (no carry: from the compare below there is one)
	inc	hl
	ld	a, (hl)
	dec	hl
	call	10$
	ret	c
11$:	cp	#'$'
	jr	z, 9$
	cp	#'+'
	jr	z, 9$
	cp	#'-'
	jr	z, 9$
	cp	#'.'
	jr	z, 9$
	or	a
	ret
10$:	cp	#0x23			; the pound sign
	jr	z, 9$
	cp	#'%'
	jr	z, 9$
	cp	#'*'
	jr	z, 9$
	or	a
	ret
9$:	scf
	ret
; the end of the statement: the text up to the next field
use::	ld	a, (usat)
	or	a
	ret	z
	call	isfs
	ret	c
	ld	a, (hl)
	call	outc
	call	usadv
	jr	use
; the lengths of the field: B = before the point, C = behind it (FFh: no point), D = ^. The place moves behind it
usle:	ld	bc, #0x00FF
	ld	d, #0
	ld	a, (hl)
	cp	#'<'
	jr	z, 1$
	cp	#'>'
	jr	nz, 2$
1$:	inc	b
	call	usadv
2$:	ld	a, (usat)
	or	a
	ret	z
	ld	hl, (usin)
	ld	a, (hl)
	inc	d
	dec	d
	jr	nz, 5$
	inc	c
	jr	nz, 4$			; behind the point
	dec	c
	cp	#0x23
	jr	z, 1$
	cp	#'%'
	jr	z, 1$
	cp	#'*'
	jr	z, 1$
	cp	#','
	jr	z, 1$
	cp	#'$'
	jr	z, 1$
	cp	#'+'
	jr	z, 1$
	cp	#'-'
	jr	z, 1$
	cp	#'.'
	jr	nz, 5$
	inc	c			; 0
	jr	6$
4$:	dec	c
	cp	#0x23
	jr	nz, 5$
	inc	c
6$:	call	usadv
	jr	2$
5$:	cp	#'^'
	ret	nz
	inc	d
	jr	6$
; a text
uss::	call	chks
	push	hl
	call	usf
	ld	a, (hl)
	push	af
	call	usle
	pop	af
	ld	e, a			; < or > or something else
	ld	a, c			; the whole length
	inc	a
	add	a, b
	add	a, d
	pop	hl
	sub	(hl)
	jp	c, eussh
	ld	b, a			; spaces before, C: behind
	ld	c, #0
	ld	a, e
	cp	#'>'
	jr	z, 1$
	ld	c, b
	ld	b, #0
	cp	#'<'
	jr	z, 1$
	ld	a, c
	srl	a
	ld	b, a
	ld	a, c
	sub	b
	ld	c, a
1$:	call	10$
	push	bc
	call	prstr
	pop	bc
	ld	b, c
10$:	ld	a, b
	or	a
	ret	z
	ld	a, #' '
	call	outc
	dec	b
	jr	10$
; a number
usnu::	push	af
	push	hl
	call	usf
	push	hl			; the field
	call	usle
	ld	a, c
	inc	a
	jr	nz, 1$
	ld	c, a			; (no point)
	ld	a, #1
	jr	2$
1$:	xor	a
2$:	ld	(tmp3), a
	ld	a, d
	ld	(tmp3+1), a
	pop	ix
	pop	hl
	pop	af
	push	bc
	push	ix
	call	unpa
	pop	ix
	pop	bc
	push	bc
	push	ix
	ld	a, (FA)			; the sign
	ld	(usng), a
	push	af
	xor	a
	ld	(FA), a
	ld	a, (tmp3+1)
	or	a
	jr	z, 5$
	ld	a, (FA+1)		; with an exponent: all places before the point are used
	ld	e, a
	or	a
	jr	z, 5$
	ld	a, #0x3F
	add	a, b
	ld	(FA+1), a
	ld	a, e
	sub	#0x3F
	sub	b
	ld	(tmp2), a		; the exponent
	push	bc
	call	usrnd
	pop	bc
	ld	a, (FA+1)		; 9.99 -> 10.0
	sub	#0x40
	cp	b
	jr	c, 6$
	ld	hl, #FA+1
	dec	(hl)
	ld	hl, #tmp2
	inc	(hl)
	jr	6$
5$:	xor	a
	ld	(tmp2), a
	call	usrnd
6$:	pop	af
	ld	d, a
	pop	ix
	pop	bc			; IX = the field, B places, C behind the point, D = the sign
	push	bc
	ld	a, (FA+1)		; H = digits before the point
	or	a
	jr	nz, 61$
	ld	d, a			; (no -0)
61$:	sub	#0x3F
	jr	z, 62$
	jr	nc, 7$
62$:	xor	a
	inc	b
	dec	b
	jr	z, 7$
	inc	a			; 0.5: the 0 when there is room
7$:	ld	h, a
	ld	a, 0 (ix)
	cp	#'+'
	jr	nz, 71$
	ld	a, d
	or	a
	ld	d, #'+'
	jr	z, 73$
	jr	72$
71$:	ld	a, d
	or	a
	jr	z, 73$
72$:	ld	d, #'-'
73$:	ld	e, #0			; E = $
	push	ix
	pop	iy
	ld	c, b
	inc	c
8$:	dec	c
	jr	z, 9$
	ld	a, 0 (iy)
	inc	iy
	cp	#'$'
	jr	nz, 8$
	ld	e, a
	jr	8$
9$:	ld	c, b			; from the right to the left into nbuf
	ld	a, b
	ld	(nbuf), a
	ld	b, #0
	push	ix
	pop	iy
	add	iy, bc
	push	hl
	ld	hl, #nbuf+1
	add	hl, bc
	ex	(sp), hl
	ld	l, #0
	ld	b, h			; B = digits left
	pop	hl
	ld	a, c
	or	a
	jr	z, 20$
10$:	dec	iy
	dec	hl
	ld	a, 0 (iy)
	inc	b
	dec	b
	jr	z, 12$
	cp	#','
	jr	z, 19$
	dec	b
	ld	a, (FA+1)		; 0.5: the 0
	cp	#0x40
	ld	a, #0xFF
	jr	c, 111$
	ld	a, b
111$:	call	usdig
	jr	19$
12$:	cp	#','
	jr	nz, 120$
	ld	a, -1 (iy)		; (like the place before it)
120$:	ld	(tmp), a
	cp	#'%'
	jr	z, 122$
	cp	#'*'
	jr	nz, 121$
122$:
	ld	a, c			; the sign and the $ need the last places
	dec	a
	jr	z, 121$
	dec	a
	jr	nz, 123$
	ld	a, d
	or	a
	jr	z, 123$
	ld	a, e
	or	a
	jr	z, 123$
121$:	ld	a, d
	ld	d, #0
	or	a
	jr	nz, 19$
	ld	a, e
	ld	e, #0
	or	a
	jr	nz, 19$
123$:	ld	a, (tmp)
	cp	#'*'
	jr	z, 19$
	cp	#'%'
	ld	a, #' '
	jr	nz, 19$
	ld	a, #'0'
19$:	ld	(hl), a
	dec	c
	jr	nz, 10$
20$:	ld	a, b
	or	d
	or	e
	jp	nz, eussh
	ld	hl, #nbuf
	ld	c, (hl)
	ld	b, #0
	ex	de, hl
	inc	de
	call	outs
	pop	bc
	ld	a, (tmp3)
	or	a
	jr	nz, 30$
	ld	a, #'.'
	call	outc
	ld	a, (FA+1)		; the digits behind the point
	sub	#0x3F
	ld	b, a
21$:	ld	a, c
	or	a
	jr	z, 30$
	dec	c
	ld	a, b
	inc	b
	call	usdig
	call	outc
	jr	21$
30$:	ld	a, (tmp3+1)
	or	a
	ret	z
	ld	a, #'E'
	call	outc
	ld	a, (tmp2)
	or	a
	ld	c, #'+'
	jp	p, 31$
	neg
	ld	c, #'-'
31$:	ld	b, a
	ld	a, c
	call	outc
	ld	c, #'0'-1
	ld	a, b
32$:	inc	c
	sub	#10
	jr	nc, 32$
	add	a, #'0'+10
	push	af
	ld	a, c
	call	outc
	pop	af
	jp	outc
; the digit number A of FA (negative or beyond the last one: 0) as a character. Keeps the others
usdig:	push	hl
	push	bc
	cp	#16
	jr	nc, 1$
	ld	c, a
	ld	a, (FA+1)
	or	a
	jr	z, 1$
	ld	a, c
	srl	a
	ld	b, a
	ld	a, #<(FA+9)
	sub	b
	ld	l, a
	ld	h, #>FA
	ld	a, (hl)
	bit	0, c
	jr	nz, 2$
	rrca
	rrca
	rrca
	rrca
2$:	and	#15
	jr	3$
1$:	xor	a
3$:	add	a, #'0'
	pop	bc
	pop	hl
	ret
; FA is rounded to C places
usrnd:	ld	a, (FA+1)
	or	a
	ret	z
	add	a, c
	ld	(FA+1), a
	cp	#0x4A
	jr	nc, 1$
	push	bc
	ld	a, (usng)		; a negative one with exactly .5: towards 0
	or	a
	jr	z, 3$
	ld	a, (FA+1)
	sub	#0x3F
	ld	b, a
	call	usdig
	cp	#'5'
	jr	nz, 3$
2$:	inc	b
	ld	a, b
	cp	#16
	jr	z, 4$
	call	usdig
	cp	#'0'
	jr	z, 2$
3$:	ld	hl, #khalf
	call	ldcb
	call	fadd
4$:	call	fip
	pop	bc
	ld	a, (FA+1)
	or	a
	ret	z
1$:	ld	a, (FA+1)
	sub	c
	ld	(FA+1), a
	ret

;======== the beginning and the end ====================================
seg:	rst	#0x30
	.db	24
	or	a
	ld	a, c
	ret	z
	ld	sp, #0x100
	rst	#0x30			; too little memory: back
	.db	25
	jp	leave
; CHAIN "name" (...), RUN "name" (...): HL = the name, C = how many values are on the stack, DE = which ones are texts (bit 0: the last one).
; name.com is loaded over this program; the page on the screen and the variables of its channel stay, the values go to xbuf (see init)
CMAG	= 0x4301		; at 5Ch, 5Eh: where the values begin. One more with every change of the variables which stay
CFIL	= 106
chgo::	call	chks
	pop	ix
	push	bc
	push	de
	ld	de, #lbuf+1
	ld	b, (hl)
	inc	hl
	ld	c, #0
	ld	a, b
	or	a
	jr	z, 3$
	cp	#240
	jr	nc, 3$
1$:	ld	a, (hl)
	ld	(de), a
	inc	hl
	inc	de
	cp	#'.'
	jr	nz, 2$
	ld	c, e			; the last dot
2$:	cp	#0x5C
	jr	z, 21$
	cp	#'/'
	jr	z, 21$
	cp	#':'
	jr	nz, 22$
21$:	ld	c, #0
22$:	djnz	1$
	ld	a, c
	or	a
	jr	z, 3$
	ld	e, a
	dec	de
3$:	ld	hl, #scom
	ld	bc, #4
	ldir
	ld	hl, #lbuf
	ex	de, hl
	or	a
	sbc	hl, de
	dec	l
	ld	a, l
	ld	(de), a
	pop	de
	pop	bc
	push	ix			; (an error needs the place in the program)
	push	de
	push	bc
	call	flsh
	ld	a, #CFIL
	call	close1
	ld	a, #CFIL
	ld	de, #lbuf
	rst	#0x30
	.db	1
	call	exo
	ld	a, #CFIL
	ld	de, #nbuf
	ld	bc, #16
	rst	#0x30
	.db	6
	call	exo
	ld	hl, (nbuf)
	ld	de, #0x0500
	or	a
	sbc	hl, de
	jr	nz, 4$
	pop	bc
	pop	de
	pop	ix
	ld	hl, #obuf+190
	ld	(hl), #0xFF
	ld	(vpt), hl
	ld	a, c
	or	a
	jr	z, 8$
5$:	srl	d			; the values, the last one first
	rr	e
	jr	c, 6$
	pop	af
	pop	hl
	push	bc
	push	de
	push	hl
	push	af
	ld	hl, (vpt)
	ld	bc, #-7
	add	hl, bc
	ld	(vpt), hl
	ld	(hl), b			; (not 1 and not the FFh of the end)
	dec	(hl)
	inc	hl
	ex	de, hl
	pop	af
	pop	hl
	call	stn
	jr	7$
4$:	ld	a, #CFIL
	call	close1
	jp	echa
6$:	pop	af
	pop	hl
	push	bc
	push	de
	push	hl
	ld	c, (hl)
	ld	b, #0
	inc	bc
	ld	hl, (vpt)
	or	a
	sbc	hl, bc
	dec	hl
	ld	(vpt), hl
	ld	de, #xbuf
	sbc	hl, de
	jr	c, 9$
	add	hl, de
	ld	(hl), #1
	inc	hl
	ex	de, hl
	pop	hl
	ldir
7$:	pop	de
	pop	bc
	dec	c
	jr	nz, 5$
8$:	call	clall
	ld	hl, #ldr
	ld	de, #lbuf
	ld	bc, #ldre-ldr
	ldir
	ld	sp, #hstk
	jp	lbuf
9$:	push	ix
	jp	eovstr
scom:	.ascii	".COM"
; this part runs in lbuf
ldr:	ld	hl, #0
	ld	(0x3D), hl
	ld	de, #0x100
	ld	bc, (nbuf+2)
	ld	a, #CFIL
	rst	#0x30
	.db	6
	or	a
	jr	nz, 1$
	ld	a, #CFIL
	rst	#0x30
	.db	3
	ld	hl, #CMAG
	ld	(0x5C), hl
	ld	hl, (vpt)
	ld	(0x5E), hl
	jp	0x100
1$:	ld	c, #0x60		; the disk: only half of it is here
	rst	#0x30
	.db	0
	ld	de, #lbuf+ldrb-ldr
	ld	bc, #0
	rst	#0x30
	.db	26
	ld	c, #0x80
	rst	#0x30
	.db	0
ldrb:	.db	5
	.ascii	"BASIC"
ldre:
; the channels of the program are closed; ours stay
clall:	xor	a
	ld	hl, (fst)
	bit	0, l
	call	z, close1
1$:	inc	a
	ret	z
	cp	#CFIL
	jr	z, 1$
	cp	#101
	jr	c, 2$
	cp	#106
	jr	c, 1$
2$:	push	af
	call	close1
	pop	af
	jr	1$
; PROGRAM (...): the next value, 0 or an empty text if there is none
prgn::	ld	hl, (argp)
	ld	a, (hl)
	inc	a
	jr	z, 1$
	inc	a
	jp	nz, echn
	inc	hl
	push	hl
	ld	de, #6
	add	hl, de
	ld	(argp), hl
	pop	hl
	jp	ldn
1$:	ld	hl, #0
	ret
prgs::	ld	hl, (argp)
	ld	a, (hl)
	inc	a
	jr	z, 1$
	cp	#2
	jp	nz, echn
	inc	hl
	push	hl
	ld	c, (hl)
	ld	b, #0
	inc	bc
	add	hl, bc
	ld	(argp), hl
	pop	hl
	ret
1$:	ld	hl, #sempty
	ret
argn:	.db	0xFF
init:	ld	sp, #0x100
	im	1
	ld	hl, #quit		; the STOP key
	ld	(0x3D), hl
	ld	hl, (0x5C)
	ld	de, #CMAG
	ld	(0x5C), sp
	or	a
	sbc	hl, de
	jr	nz, 0$
	ld	a, #2			; another program has started this one: the memory and the page are there
	jr	rer1
0$:
	ld	hl, (p_end)
	ld	a, h
	cp	#0x40
	jr	nc, 1$
	call	seg
	out	(0xB1), a
1$:	ld	hl, (p_end)
	bit	7, h
	jr	nz, 2$
	call	seg
	out	(0xB2), a
2$:	call	seg
	out	(0xB3), a
	xor	a
	jr	rer1
rerun::	call	flsh
	call	clall
	ld	a, #1
rer1:	ld	sp, (p_vbot)
	push	af
	or	a
	jr	z, 1$
	ld	hl, (p_vbot)
	ld	d, h
	ld	e, l
	inc	de
	push	hl
	ld	hl, #RV-1
	pop	bc
	sbc	hl, bc
	ld	b, h
	ld	c, l
	ld	h, d
	ld	l, e
	dec	hl
	ld	(hl), #0xFF
	ldir
	ld	hl, #RV
	ld	de, #RV+1
	ld	bc, #181
	ld	(hl), #0
	ldir
	ld	hl, #RV+250
	ld	de, #RV+251
	ld	bc, #RV+576-RV-251
	ld	(hl), #0
	ldir
	jr	2$
1$:
	ld	hl, (p_vbot)		; the variables of the program: not initialised
	ld	d, h
	ld	e, l
	inc	de
	ld	a, h
	cpl
	ld	b, a
	ld	a, l
	cpl
	ld	c, a			; FFFFh - HL
	ld	(hl), #0xFF
	ldir
	ld	hl, #RV
	ld	de, #RV+1
	ld	bc, #RV+576-RV-1
	ld	(hl), #0
	ldir
2$:	ld	hl, #argn
	pop	af
	push	af
	cp	#2
	jr	nz, 5$
	ld	hl, (0x5E)
5$:	ld	(argp), hl
	ld	hl, (p_stab)
3$:	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	a, d
	or	e
	jr	z, 4$
	ldi
	jr	3$
4$:	ld	hl, (p_end)
	ld	(base), hl
	ld	(arp), hl
	ld	hl, #hstk
	ld	(hsp), hl
	xor	a
	ld	(wcur), a
	ld	hl, #0x1234
	ld	(rnds), hl
	ld	(rnds+2), hl
	call	drst
	ld	bc, #0x0100+27
	ld	d, #0
	call	vset1
	pop	af
	or	a
	jr	nz, 6$
	ld	a, #105
	ld	de, #dkey
	call	opn1
	ld	a, #103
	ld	de, #dsnd
	call	opn1
7$:	ld	a, #24
	ld	bc, #0x0100
	call	tpage
	jr	8$
6$:	ld	a, (fst)
	or	a
	jr	z, 7$
8$:
	ld	hl, #eret
	push	hl
	ld	(stsp), sp
	ld	hl, (p_code)
	jp	(hl)
; the end of the program: a key, then back to where it was started
pstop::	ld	hl, #0
	jp	err
pend::	ld	sp, (p_vbot)
	xor	a
	ld	(chn), a
	ld	hl, #sok
	call	outz
	jr	pend2
pend1:	ld	hl, #sok+4
	call	outz
pend2:	call	flsh
	ld	hl, #0			; (the keys pressed until now)
1$:	push	hl
	ld	a, #105
	rst	#0x30
	.db	9
	or	c
	pop	hl
	jr	nz, 2$
	push	hl
	ld	a, #105
	rst	#0x30
	.db	5
	pop	hl
	jr	1$
2$:	ld	a, #105
	rst	#0x30
	.db	5
quit:	ld	sp, #0x100
	ld	c, #0x60
	rst	#0x30
	.db	0
	ei
leave:	ld	de, #sbas
	ld	bc, #0
	rst	#0x30
	.db	26
	ld	c, #0x80
	rst	#0x30
	.db	0
sbas:	.db	5
	.ascii	"BASIC"
sok:	.db	13, 10, 'o', 'k', 13, 10, 0
rtend::
