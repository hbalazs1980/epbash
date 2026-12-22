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
	jr	z, cmd
	cp	#8			; the program is loaded and starts now
	jr	z, init
	dec	a			; the start of a program failed: everybody is asked
	ret	nz
	ld	a, (armed)
	or	a
	jr	nz, fire
	ret
init:	ld	a, (armed)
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
cmd:	ld	a, b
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
	ld	de, #0x200
	ld	bc, #0
	rst	#0x30
	.db	26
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
mine:	.ascii	"BASHR"
basicl:	.db	5
basic:	.ascii	"BASIC"
; ---- the store: STORE bytes, the shell writes it ----
store:
armed:	.db	0			; not 0: "BASIC" is for us (1: a program is being loaded, 2: it was started)
back:	.db	0			; this start is a return: the old value of armed
cmds:	.ds	6144 - 2		; strings (length, characters), 0; the state as shell commands
