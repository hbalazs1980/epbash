; JATEK.INC: a játékos leckék közös része
FAL:    EQU  24h
; ---- a pálya: minden fal, aztán a közepét kivájjuk
palya:  LD   HL,4200h
        LD   DE,4201h
        LD   BC,1023
        LD   (HL),FAL
        LDIR
        LD   HL,4200h+41  ; az 1. sor 1. téglája
        LD   C,22
psor:   LD   B,38
puj:    LD   (HL),0
        INC  HL
        DJNZ puj
        INC  HL
        INC  HL           ; át a két szélső falon
        DEC  C
        JR   NZ,psor
        RET
; A = a sor száma, vissza: A = a gombjai (0 = lenyomva)
gombsor:
        DI
        OUT  (0B5h),A
        IN   A,(0B5h)
        EI
        RET
; ---- HL = véletlen szám
veletlen:
        LD   HL,(mag)
        ADD  HL,HL
        JR   NC,vk
        LD   A,L
        XOR  2Dh
        LD   L,A
vk:     LD   (mag),HL
        RET
mag:    DW   1234h
; ---- HL = a hang, megszólal; hang: minden képkockában halkítja
szol:   LD   A,L
        OUT  (0A0h),A
        LD   A,H
        OUT  (0A1h),A
        LD   A,63
        LD   (ero),A
        RET
hang:   LD   A,(ero)
        OR   A
        RET  Z
        SUB  7
        LD   (ero),A
        OUT  (0A8h),A     ; bal
        OUT  (0ACh),A     ; jobb
        RET
ero:    DB   0
; ---- a kép: 24 sor, soronként 40 tégla
; vissza Z = 1: kész. A téglák 4200h-tól
kepbe:  EXOS 24           ; kérünk egy szegmenst
        OR   A
        RET  NZ
        LD   A,C
        CP   0FCh
        JR   C,kepbe      ; Nick csak FCh-FFh-t lát
        OUT  (0B1h),A     ; belapozzuk 4000h-ra
        AND  3
        RRCA
        RRCA
        ADD  A,2
        LD   D,A
        LD   E,0          ; DE = a téglák Nick címével
        LD   HL,4000h
        LD   B,24
lpb:    LD   (HL),256-8   ; 8 képsor
        INC  HL
        LD   (HL),6Eh     ; 256 szín, nagy pont
        INC  HL
        LD   (HL),11      ; bal és jobb szél
        INC  HL
        LD   (HL),51
        INC  HL
        LD   (HL),E
        INC  HL
        LD   (HL),D
        PUSH BC
        LD   BC,11
        ADD  HL,BC        ; a következő LPB
        EX   DE,HL
        LD   C,40
        ADD  HL,BC        ; a következő sor adata
        EX   DE,HL
        POP  BC
        DJNZ lpb
        EX   DE,HL
        LD   HL,alja
        LD   BC,96
        LDIR              ; a kép alja és a szinkron
        XOR  A
        OUT  (82h),A
        IN   A,(0B1h)
        AND  3
        ADD  A,A
        ADD  A,A
        OUT  (83h),A
        OR   0C0h
        OUT  (83h),A      ; Nick innen rajzol
        XOR  A
        RET
alja:   DB   256-50,92h,63,0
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
