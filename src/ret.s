; The resident part: a relocatable system extension (EXOS module type 7). It stays in the memory
; until a cold reset and brings the shell back when a program that the shell started
; asks for the BASIC. tools/link.py puts it to the end of BASH.COM, src/ret.c loads and fills it.
; It is written for the address 0; the words which need relocation are found by link.py.
	.module ret
	.area	_CODE
	.area	_DATA
	.area	_CODE
entry:	ld	a, c
	cp	#2			; a command string
	jp	z, cmd
	cp	#8			; the program is loaded and starts now
	jr	z, init
	dec	a			; the start of a program failed: everybody is asked
	ret	nz
	ld	a, (noi)
	or	a
	jr	z, 1$
	xor	a
	ld	(noi), a
	push	bc
	push	de
	ld	d, #0x14
	call	irqen
	pop	de
	pop	bc
1$:	ld	a, (armed)
	or	a
	jp	nz, fire
	ret
init:	ld	a, (noi)		; the shell has stopped the interrupts for the LOAD
	or	a
	call	nz, stubin
	ld	a, (feed)
	or	a
	call	nz, hookin		; there is something to type for the program
	ld	a, (armed)
	or	a
	ret	z
	ld	a, #2
	ld	(armed), a
	push	bc
	ld	hl, #warm
	ld	de, #0x60
	ld	bc, #warme - warm
	ldir
	ld	hl, #0x60
	ld	(0xBFF8), hl		; RST_ADDR: the RESET button comes here
	pop	bc
	ret
; runs at 0x60
warm:	ld	sp, #0x100
	ei
	ld	de, #0x60 + basicw - warm
	ld	bc, #0
	rst	#0x30
	.db	26
	ld	c, #0x80
	rst	#0x30
	.db	0
basicw:	.db	5
	.ascii	"BASIC"
warme:
; The EXOS hangs now and then when an interrupt comes while it loads a program from an SD card (see fire), up to the moment when the
; program begins. So run_prog in ret.c stops them (EXOS variable 0 = 0) and sets noi; the program is in the memory now, its first
; three bytes become a jump to stub, which puts them back, lets the interrupts come again and starts the program.
stubin:	xor	a
	ld	(noi), a
	push	bc
	push	de
	push	hl
	ld	hl, #stub
	ld	de, #STUB
	ld	bc, #stube - stub
	ldir				; DE = where the three bytes are kept
	ld	hl, #0x100
	ld	c, #3
	ldir
	ld	hl, #STUB
	ld	(0x101), hl
	ld	a, #0xC3
	ld	(0x100), a
	pop	hl
	pop	de
	pop	bc
	ret
STUB	= 0x90				; behind warm; its stack is at the end of page 0
stub:	ld	sp, #0x100		; it stays there: the EXOS starts a program with its own stack (B217h), and an interrupt before the program
					; sets another one overwrites the return address (the hang again)
	push	af
	push	bc
	push	de
	push	hl
	ld	hl, (STUB + stube - stub)
	ld	(0x100), hl
	ld	a, (STUB + stube - stub + 2)
	ld	(0x102), a
	ld	bc, #0x0100
	ld	d, #0x14
	rst	#0x30
	.db	16
	ld	a, #0x3C		; EXOS 2.0 does not write the port itself
	out	(0xB4), a
	ld	a, #0x14
	out	(0xB4), a
	pop	hl
	pop	de
	pop	bc
	pop	af
	jp	0x100
stube:
; ---- the first keys for the BASIC or for EPVI. The EXOS entry in page 0 is redirected: while there are characters
; in feed, "read a character" (5) and "is there a character" (9) see them on the channel fch (0 = the editor of
; the BASIC, 2 = the keyboard of EPVI). Then the entry is put back.
hookin:	push	bc
	push	de
	push	hl
	ld	hl, #0x30
	ld	de, #orig
	ld	b, #8
1$:	ld	a, (de)			; only the known entry code (the same from EXOS 2.0 to 2.4)
	cp	(hl)
	jr	nz, 2$
	inc	hl
	inc	de
	djnz	1$
	ld	hl, #tramp
	ld	de, #0x28
	ld	bc, #16
	ldir
	in	a, (0xB3)
	ld	(0x2D), a
	jr	3$
2$:	xor	a
	ld	(feed), a
3$:	pop	hl
	pop	de
	pop	bc
	ret
tramp:	push	af			; 28
	in	a, (0xB3)
	push	af
	ld	a, #0			; the segment
	.db	0x18, 0x02		; jr 32
	.db	0x18, 0xF6		; 30: jr 28
	out	(0xB3), a
	jp	hook
	nop
	.db	0, 0, 0, 0, 0, 0, 0, 0
orig:	.db	0xF3, 0x32, 0x5A, 0x00, 0xB7, 0xE3, 0x18, 0x07
; Everything here runs with DI: the ROM of a German machine (brd.rom) calls the EXOS from the interrupt, too, with this page 0.
; Such a call only goes on to the EXOS. Its mark: the segment FFh is in page 2 and the EXOS is at work (3F79h in it is not 0).
hook:	di
	push	hl
	push	de
	in	a, (0xB2)
	inc	a
	jr	nz, 2$
	ld	a, (0xBF79)
	or	a
	jr	nz, pass
2$:
	ld	hl, #5
	add	hl, sp
	ld	d, (hl)			; the caller's page 3
	inc	hl
	inc	hl
	ld	e, (hl)			; its A: the channel
	inc	hl
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a			; its return address: the function number is there
	ld	a, (fch)
	cp	e
	jr	nz, pass
	ld	a, h
	cp	#0xC0
	ld	a, (hl)
	jr	c, 1$
	res	7, h			; this code hides it: through page 1
	in	a, (0xB1)
	ld	e, a
	ld	a, d
	out	(0xB1), a
	ld	d, (hl)
	ld	a, e
	out	(0xB1), a
	ld	a, d
1$:	cp	#5
	jr	z, give
	cp	#9
	jr	nz, pass
	ld	c, #0
	jr	done
pass:	pop	de
	pop	hl
	pop	af
	ld	(tmp), a
	pop	af
	ld	(0x5A), a
	ex	(sp), hl
	ld	(tmp2), hl
	ld	hl, #0x0000		; out (0B3h), a / jp 3Fh: on to the EXOS
	push	hl
	ld	hl, #0x3FC3
	jr	leave
give:	ld	hl, #feed
	ld	b, (hl)
	push	bc			; the text moves down
	ld	d, h
	ld	e, l
	inc	hl
	ld	bc, #FEED - 1
	ldir
	pop	bc
	ld	a, (feed)
	or	a
	jr	nz, done
	push	bc
	ld	hl, #orig - 8		; that was the last one: 28h-2Fh are empty again, too
	ld	de, #0x28
	ld	bc, #16
	ldir
	pop	bc
done:	pop	de
	pop	hl
	pop	af
	ld	(tmp), a
	pop	af
	ex	(sp), hl
	inc	hl
	ex	(sp), hl
	ld	(tmp2), hl
	ld	hl, #0x00C9		; out (0B3h), a / xor a / ei / ret: back to the BASIC
	push	hl
	ld	hl, #0xFBAF
; the last steps cannot be here, this segment goes away: they run below the stack pointer. (They were at 0-7 in page 0, but the
; BASIC of a German machine keeps something at 5-6.)
leave:	push	hl
	ld	hl, #0xB3D3
	push	hl
	ld	(leap + 1), sp
	pop	hl
	pop	hl
	pop	hl
	ld	hl, (tmp2)
	ld	a, (tmp)
	or	a
leap:	jp	0
tmp:	.db	0
tmp2:	.dw	0
FEED	= 100
cmd:	ld	a, b
	cp	#4
	jr	z, bash
	cp	#5
	ret	nz
	push	bc
	push	de
	ld	hl, #mine
	inc	de
1$:	ld	a, (de)
	cp	(hl)
	jr	nz, 2$
	inc	de
	inc	hl
	djnz	1$
	pop	de			; "BASHR": where is the store?
	pop	bc
	in	a, (0xB3)
	ld	b, a
	ld	de, #store
	ld	c, #0
	xor	a
	ret
2$:	pop	de
	push	de
	ld	hl, #basic
	ld	b, #5
	inc	de
3$:	ld	a, (de)
	cp	(hl)
	jr	nz, 4$
	inc	de
	inc	hl
	djnz	3$
	ld	a, (armed)
	or	a
	jr	nz, fire
4$:	pop	de
	pop	bc
	ret
bash:	push	de			; "BASH" typed in the BASIC: back (inb = 1) or a new start (2)
	push	bc
	ld	hl, #mine
	call	cmp4
	jr	nz, 1$
	ld	a, (inb)
	or	a
	jr	z, 1$
	dec	a
	jr	nz, 2$
	ld	a, #2
	jr	fire
2$:	xor	a
	jr	fire
1$:	pop	bc
	pop	de
	ld	a, (inb)
	or	a
	ret	z
	push	de
	push	bc
	ld	hl, #vi			; "EPVI": back to the editor
	call	cmp4
	ld	a, #3
	jr	z, fire
	pop	bc
	pop	de
	ret
cmp4:	inc	de			; B characters
	ld	a, (de)
	cp	(hl)
	ret	nz
	inc	hl
	djnz	cmp4
	ret
vi:	.ascii	"EPVI"
; a new application starts here: the commands in the store, then the BASIC if nothing came of them
fire:	ld	(back), a
	xor	a
	ld	(armed), a
	ld	c, #0x60
	rst	#0x30
	.db	0
	ld	sp, #0x1000
	ei
	ld	hl, #cmds
1$:	ld	a, (hl)
	or	a
	jr	z, 2$
	ld	c, a
	ld	b, #0
	inc	bc
	ld	de, #0x200
	ldir
	push	hl
	ld	a, (0x201)		; "LOAD" from an SD card (ret_arm writes "load" for a floppy, whose motor needs the interrupt): no interrupt
	cp	#'L'			; may come while the EXOS loads us, or it sometimes hangs. `first` in crt.s lets them come again
	ld	d, #0
	call	z, irqen
	ld	de, #0x200
	ld	bc, #0
	rst	#0x30
	.db	26
	ld	d, #0x14		; it failed (14h: what the EXOS has after its start)
	call	irqen
	pop	hl
	jr	1$
2$:	ld	(back), a
	ld	de, #0x200
	ld	hl, #basicl
	ld	bc, #6
	ldir
	ld	de, #0x200
	ld	bc, #0
	rst	#0x30
	.db	26
	ld	c, #0x80
	rst	#0x30
	.db	0
irqen:	ld	bc, #0x0100		; EXOS variable 0 (IRQ_ENABLE) = D
	rst	#0x30
	.db	16
	ld	a, d			; 14h: on again, EXOS 2.0 does not write the port itself
	or	a
	ret	z
	ld	a, #0x3C
	out	(0xB4), a
	ld	a, #0x14
	out	(0xB4), a
	ret
mine:	.ascii	"BASHR"
basicl:	.db	5
basic:	.ascii	"BASIC"
; ---- the store: STORE bytes, the shell writes it ----
	.db	0xA5			; this one knows noi (an older one may still be in the memory: then ret.c leaves the interrupts alone)
noi:	.db	0
store:
armed:	.db	0			; not 0: "BASIC" is for us (1: a program is being loaded, 2: it was started)
back:	.db	0			; this start is a return: the old value of armed
inb:	.db	0			; "BASH" brings the shell back (1) or starts it (2: after exit)
fch:	.db	0
feed:	.db	0			; what the program gets as typed, 0 (the .ds is not cleared when this is loaded)
	.ds	FEED - 1
cmds:	.ds	6144 - 4 - FEED		; strings (length, characters), 0; the state as shell commands
