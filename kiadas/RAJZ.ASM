; nyilak vagy botkormany: mozog a labda, szokoz: vege
        CALL kep
        RET  NZ
; sugarak alulrol, 20 keppontonkent
        LD   HL,0
sugar:
        PUSH HL
        LD   DE,160
        LD   BC,199*256+0
        LD   A,1
        CALL vonal
        POP  HL
        LD   DE,20
        ADD  HL,DE
        LD   A,H
        CP   1            ; 256 utan mar eleg 320-ig
        JR   C,sugar
        LD   A,L
        CP   64
        JR   C,sugar
fo:     LD   BC,(hely)
        LD   HL,labda
        CALL figura       ; kirajzol
        LD   B,2
        CALL varj
        LD   BC,(hely)
        LD   HL,labda
        CALL figura       ; letorol
        CALL joy
        LD   BC,(hely)
        BIT  4,A
        RET  NZ
        RRA
        JR   NC,.a
        INC  C
.a      RRA
        JR   NC,.b
        DEC  C
.b      RRA
        JR   NC,.c
        INC  B
        INC  B
.c      RRA
        JR   NC,.d
        DEC  B
        DEC  B
.d      LD   A,C          ; ne menjen le a keprol
        CP   77
        JR   NC,fo
        LD   A,B
        CP   185
        JR   NC,fo
        LD   (hely),BC
        JR   fo
hely:   DB   20,90        ; oszlop, sor
; 4 bajt szeles, 16 soros labda
labda:  DB   4,16
        DB   000h,077h,0EEh,000h
        DB   011h,0FFh,0FFh,088h
        DB   033h,0FFh,0FFh,0CCh
        DB   077h,0FFh,0FFh,0EEh
        DB   077h,09Fh,0FFh,0EEh
        DB   0FFh,09Fh,0FFh,0FFh
        DB   0FFh,09Fh,0FFh,0FFh
        DB   0FFh,09Fh,0FFh,0FFh
        DB   0FFh,0FFh,0FFh,0FFh
        DB   0FFh,0FFh,0FFh,0FFh
        DB   0FFh,0FFh,0FFh,0FFh
        DB   077h,0FFh,0FFh,0EEh
        DB   077h,0FFh,0FFh,0EEh
        DB   033h,0FFh,0FFh,0CCh
        DB   011h,0FFh,0FFh,088h
        DB   000h,077h,0EEh,000h
; ---- Sajat kep, 320x200, 4 szin
kep:    EXOS 24
        OR   A
        RET  NZ           ; nincs tobb memoria
        LD   A,C
        CP   0FCh
        JR   C,kep        ; Nick csak FCh-FFh-t lat
        OUT  (0B1h),A
        LD   HL,4000h
        LD   DE,4001h
        LD   BC,15999
        LD   (HL),L
        LDIR              ; torles
        EX   DE,HL
        LD   DE,7E80h
        LD   HL,keplpt
        LD   BC,112
        LDIR              ; a kep leirasa Nicknek
        IN   A,(0B1h)
        RRCA
        RRCA
        AND  0C0h
        LD   (7E85h),A    ; a szegmens Nick cime
        LD   A,0E8h
        OUT  (82h),A
        IN   A,(0B1h)
        AND  3
        ADD  A,A
        ADD  A,A
        OR   3
        OUT  (83h),A
        OR   0C0h
        OUT  (83h),A      ; innen rajzol
        XOR  A
        RET
keplpt: DB   256-200,32h,11,51,0,0,0,0
kepszin:
        DB   0,255,49h,92h,0,0,0,0; fekete, feher, piros, zold
        DB   256-46,92h,63,0
        DS   12
        DB   256-3,10h,63,0
        DS   12
        DB   256-4,10h,6,63
        DS   12
        DB   256-1,10h,63,32
        DS   12
        DB   256-4,12h,6,63
        DS   12
        DB   256-54,13h,63,0
        DS   12
; ---- Egy kepbajt cime a kepen
kepcim: PUSH DE
        LD   L,B
        LD   H,0
        ADD  HL,HL
        ADD  HL,HL
        ADD  HL,HL
        ADD  HL,HL        ; 16 * B
        LD   D,H
        LD   E,L
        ADD  HL,HL
        ADD  HL,HL        ; 64 * B
        ADD  HL,DE        ; 80 * B
        LD   E,C
        LD   D,40h
        ADD  HL,DE
        POP  DE
        RET
; ---- Egy keppont
pont:   PUSH BC
        PUSH DE
        PUSH HL
        PUSH AF
        LD   A,E
        AND  3
        PUSH AF           ; hanyadik a bajtban
        SRL  D
        RR   E
        SRL  E
        LD   C,E
        CALL kepcim
        POP  AF
        LD   B,A
        LD   A,88h        ; egy pont ket bitje
        INC  B
.tolas  DEC  B
        JR   Z,.megvan
        RRCA
        JR   .tolas
.megvan LD   B,A
        POP  AF
        LD   D,0
        RRCA
        JR   NC,.also
        LD   D,0F0h
.also   RRCA
        LD   A,D
        JR   NC,.bajt
        OR   15
.bajt   XOR  (HL)
        AND  B
        XOR  (HL)         ; csak a pont ket bitje cserelodik
        LD   (HL),A
        POP  HL
        POP  DE
        POP  BC
        RET
; ---- Egyenes vonal
vonal:  LD   (.szin),A
        LD   (.vegx),HL
        LD   A,C
        LD   (.vegy),A
        PUSH BC
        LD   BC,1
        OR   A
        SBC  HL,DE
        JR   NC,.jobbra
        XOR  A            ; balra megy: HL = -HL
        SUB  L
        LD   L,A
        SBC  A,A
        SUB  H
        LD   H,A
        LD   BC,-1
.jobbra LD   (.lepx),BC
        LD   (.tavx),HL
        POP  BC
        LD   A,C
        LD   C,1
        SUB  B
        JR   NC,.le
        NEG
        LD   C,255
.le     LD   L,A
        LD   H,0
        LD   (.tavy),HL
        LD   A,C
        LD   (.lepy),A
        PUSH DE
        EX   DE,HL
        LD   HL,(.tavx)
        OR   A
        SBC  HL,DE
        LD   (.hiba),HL
        POP  DE
.lep    LD   A,(.szin)
        CALL pont
        LD   HL,(.vegx)
        OR   A
        SBC  HL,DE
        JR   NZ,.megy
        LD   A,(.vegy)
        CP   B
        RET  Z            ; odaert
.megy   LD   HL,(.hiba)
        ADD  HL,HL
        PUSH HL
        PUSH DE
        LD   DE,(.tavy)
        ADD  HL,DE
        BIT  7,H
        JR   NZ,.nemx
        LD   A,H
        OR   L
        JR   Z,.nemx
        LD   HL,(.hiba)
        OR   A
        SBC  HL,DE
        LD   (.hiba),HL
        POP  DE
        LD   HL,(.lepx)   ; lepes vizszintesen
        ADD  HL,DE
        EX   DE,HL
        PUSH DE
.nemx   POP  DE
        POP  HL
        PUSH DE
        LD   DE,(.tavx)
        OR   A
        SBC  HL,DE
        BIT  7,H
        JR   Z,.nemy
        LD   HL,(.hiba)
        ADD  HL,DE
        LD   (.hiba),HL
        LD   A,(.lepy)    ; lepes fuggolegesen
        ADD  A,B
        LD   B,A
.nemy   POP  DE
        JR   .lep
.vegx   DW   0
.vegy   DB   0
.tavx   DW   0
.tavy   DW   0
.lepx   DW   0
.lepy   DB   0
.hiba   DW   0
.szin   DB   0
; ---- Figura (sprite) rajzolasa
figura: PUSH HL
        CALL kepcim
        EX   DE,HL
        POP  HL
        LD   C,(HL)       ; szelesseg
        INC  HL
        LD   B,(HL)       ; magassag
        INC  HL
.sor    PUSH BC
        PUSH DE
        LD   B,C
.bajt   LD   A,(DE)
        XOR  (HL)
        LD   (DE),A
        INC  HL
        INC  DE
        DJNZ .bajt
        POP  DE
        EX   DE,HL
        LD   BC,80
        ADD  HL,BC
        EX   DE,HL
        POP  BC
        DJNZ .sor
        RET
; ---- Varakozas kepkockakban
varj:   HALT
        DJNZ varj
        RET
; ---- Botkormany es nyilak
joy:    LD   C,0
        DI
        LD   A,7          ; a nyilak sora
        OUT  (0B5h),A
        IN   A,(0B5h)     ; 0 = lenyomva
        BIT  2,A
        JR   NZ,.a
        SET  0,C
.a      BIT  5,A
        JR   NZ,.b
        SET  1,C
.b      BIT  1,A
        JR   NZ,.c
        SET  2,C
.c      BIT  3,A
        JR   NZ,.d
        SET  3,C
.d      LD   A,8
        OUT  (0B5h),A
        IN   A,(0B5h)
        BIT  6,A          ; szokoz
        JR   NZ,.e
        SET  4,C
.e      LD   B,5          ; a kulso: 4-0. sor, 0B6h port
        LD   D,1
.kulso  LD   A,B
        DEC  A
        OUT  (0B5h),A
        IN   A,(0B6h)
        RRA
        JR   C,.nem
        LD   A,C
        OR   D
        LD   C,A
.nem    SLA  D
        DJNZ .kulso
        EI
        LD   A,C
        OR   A
        RET
