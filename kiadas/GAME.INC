; GAME.INC: what the game lessons share
WALL:   EQU  24h
; ---- the field: everything is wall, then we dig out the middle
field:  LD   HL,4200h
        LD   DE,4201h
        LD   BC,1023
        LD   (HL),WALL
        LDIR
        LD   HL,4200h+41  ; brick 1 of row 1
        LD   C,22
frow:   LD   B,38
fnext:  LD   (HL),0
        INC  HL
        DJNZ fnext
        INC  HL
        INC  HL           ; over the two walls
        DEC  C
        JR   NZ,frow
        RET
; A = the row, returns A = its keys (0 = pressed)
keyrow:
        DI
        OUT  (0B5h),A
        IN   A,(0B5h)
        EI
        RET
; ---- HL = a random number
random:
        LD   HL,(seed)
        ADD  HL,HL
        JR   NC,rnd2
        LD   A,L
        XOR  2Dh
        LD   L,A
rnd2:   LD   (seed),HL
        RET
seed:   DW   1234h
; ---- HL = the tone, it begins; sound: fades it in every frame
beep:   LD   A,L
        OUT  (0A0h),A
        LD   A,H
        OUT  (0A1h),A
        LD   A,63
        LD   (volume),A
        RET
sound:  LD   A,(volume)
        OR   A
        RET  Z
        SUB  7
        LD   (volume),A
        OUT  (0A8h),A     ; left
        OUT  (0ACh),A     ; right
        RET
volume: DB   0
; ---- the picture: 24 rows of 40 bricks
; returns Z = 1: good. The bricks begin at 4200h
screen: EXOS 24           ; ask for a segment
        OR   A
        RET  NZ
        LD   A,C
        CP   0FCh
        JR   C,screen     ; Nick sees only FCh-FFh
        OUT  (0B1h),A     ; page it in at 4000h
        AND  3
        RRCA
        RRCA
        ADD  A,2
        LD   D,A
        LD   E,0          ; DE = the bricks as Nick sees them
        LD   HL,4000h
        LD   B,24
lpb:    LD   (HL),256-8   ; 8 lines
        INC  HL
        LD   (HL),6Eh     ; 256 colours, big pixels
        INC  HL
        LD   (HL),11      ; left and right margin
        INC  HL
        LD   (HL),51
        INC  HL
        LD   (HL),E
        INC  HL
        LD   (HL),D
        PUSH BC
        LD   BC,11
        ADD  HL,BC        ; the next LPB
        EX   DE,HL
        LD   C,40
        ADD  HL,BC        ; the data of the next row
        EX   DE,HL
        POP  BC
        DJNZ lpb
        EX   DE,HL
        LD   HL,bottom
        LD   BC,96
        LDIR              ; the bottom and the sync
        XOR  A
        OUT  (82h),A
        IN   A,(0B1h)
        AND  3
        ADD  A,A
        ADD  A,A
        OUT  (83h),A
        OR   0C0h
        OUT  (83h),A      ; Nick draws from here
        XOR  A
        RET
bottom: DB   256-50,92h,63,0
        DS   12
        DB   256-3,10h,63,0
        DS   12
        DB   256-4,10h,6,63
        DS   12
        DB   256-1,10h,63,32
        DS   12
        DB   256-4,12h,6,63
        DS   12
        DB   256-58,13h,63,0
        DS   12
