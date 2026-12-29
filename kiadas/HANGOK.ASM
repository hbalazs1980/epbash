; Hangok: 1-9 egy-egy hang, ESC: vége. P = valódi sebességgel
        LD   A,1
        LD   DE,szov
        LD   BC,szove-szov
        EXOS 8
fo:     HALT              ; a következő képkocka
        CALL hangok
        LD   A,2
        EXOS 9
        LD   A,C
        OR   A
        JR   NZ,fo        ; nincs gomb
        LD   A,2
        EXOS 5
        LD   A,B
        CP   27
        JR   Z,vege
        SUB  "1"          ; a hang sorszáma
        CP   9
        JR   NC,fo
        ADD  A,A
        LD   E,A
        LD   D,0
        LD   HL,tabla
        ADD  HL,DE
        LD   A,(HL)
        INC  HL
        LD   H,(HL)
        LD   L,A
        CALL hangbe
        JR   fo           ; itt menne tovább a játék
vege:   LD   HL,csend
        CALL hangbe
        CALL hangok
        RET
szov:   DB   "1-9: hang, ESC: vege"
szove:
tabla:  DW   lezer,robban,ugras,erme,lepes
        DW   szirena,dob,gyozelem,vege_h
csend:  DB   1
        DB   1,0,0,0,0,0,0,0,0
lezer:  DB   1                    ; hang: ennyi lépés
        DB   18,40,0,12,50,50,2,0,0      ; Fisz7
robban: DB   2                    ; hang: ennyi lépés
        DB   4,200,31h,40,63,63,0,1,63   ; Cisz4
        DB   40,0,33h,40,50,50,1,33,55   ; E3
ugras:  DB   2                    ; hang: ennyi lépés
        DB   6,55,2,-30,45,45,0,0,0      ; A3
        DB   8,140,1,-18,40,40,5,0,0     ; Disz4
erme:   DB   2                    ; hang: ennyi lépés
        DB   4,126,0,0,50,50,0,0,0       ; H5
        DB   22,94,0,0,50,50,2,0,0       ; E6
lepes:  DB   1                    ; hang: ennyi lépés
        DB   3,0,28h,60,40,40,10,32,30   ; H1
szirena: DB   4                   ; hang: ennyi lépés
        DB   15,27,1,-4,40,20,0,0,0      ; A4
        DB   15,224,0,4,20,40,0,0,0      ; Cisz5
        DB   15,27,1,-4,40,20,0,0,0      ; A4
        DB   15,224,0,4,20,40,1,0,0      ; Cisz5
dob:    DB   1                    ; hang: ennyi lépés
        DB   14,0,3,90,60,60,4,0,50      ; E3
gyozelem: DB   5                  ; hang: ennyi lépés
        DB   7,238,0,0,45,45,3,0,0       ; C5
        DB   7,189,0,0,45,45,3,0,0       ; E5
        DB   7,158,0,0,45,45,3,0,0       ; G5
        DB   14,118,0,0,50,50,2,0,0      ; C6
        DB   30,94,0,0,50,50,1,0,0       ; E6
vege_h: DB   4                    ; hang: ennyi lépés
        DB   14,62,1,0,45,45,2,0,0       ; G4
        DB   14,122,1,0,45,45,2,0,0      ; E4
        DB   14,196,1,0,45,45,2,0,0      ; Cisz4
        DB   45,125,2,3,50,50,1,0,0      ; G3
; ---- hangok: HL = a hang, CALL hangbe; utána minden képkockában (HALT után) CALL hangok
hangbe:
        LD   A,(HL)
        LD   (hdb),A
        INC  HL
        LD   (hhol),HL
        LD   A,1
        LD   (hido),A
        RET
hangok: LD   A,(hido)     ; 0: nem szól semmi
        OR   A
        RET  Z
        PUSH IX
        LD   IX,hmost
        DEC  A
        LD   (hido),A
        JR   NZ,hmegy
        LD   A,(hdb)
        SUB  1
        JR   C,hcsend
        LD   (hdb),A
        LD   HL,(hhol)    ; a következő lépés
        LD   DE,hmost
        LD   BC,9
        LDIR
        LD   (hhol),HL
        LD   A,(IX+0)
        LD   (hido),A
        JR   hki
hmegy:  LD   C,(IX+3)     ; csúszás
        LD   A,C
        RLCA
        SBC  A,A
        LD   B,A
        LD   L,(IX+1)
        LD   H,(IX+2)
        LD   A,H
        AND  0F0h
        LD   D,A
        ADD  HL,BC
        LD   A,H
        AND  0Fh
        OR   D
        LD   (IX+1),L
        LD   (IX+2),A
        LD   HL,hmost+4   ; halkulás
        CALL hhalk
        INC  HL
        CALL hhalk
        LD   HL,hmost+8
        CALL hhalk
hki:    LD   A,(IX+1)
        OUT  (0A0h),A
        LD   A,(IX+2)
        OUT  (0A1h),A
        LD   A,(IX+7)
        OUT  (0A6h),A
        LD   A,(IX+4)
        OUT  (0A8h),A
        LD   A,(IX+5)
        OUT  (0ACh),A
        LD   A,(IX+8)
hzaj:   OUT  (0ABh),A
        OUT  (0AFh),A
        POP  IX
        RET
hcsend: XOR  A            ; vége
        OUT  (0A8h),A
        OUT  (0ACh),A
        JR   hzaj
hhalk:  LD   A,(HL)
        SUB  (IX+6)
        JR   NC,hh1
        XOR  A
hh1:    LD   (HL),A
        RET
hhol:   DW   0
hdb:    DB   0
hido:   DB   0
hmost:  DS   9
