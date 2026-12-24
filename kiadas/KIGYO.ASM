; KÍGYÓ. Nyilak, ESC = vége, szóköz = új játék
KIGYO:  EQU  92h          ; zöld
ALMA:   EQU  49h          ; piros
SARGA:  EQU  0DBh         ; sárga
        CALL kepbe
        RET  NZ
jatek:  CALL kezd
kor:    LD   A,(lassu)
        LD   B,A
var:    PUSH BC
        HALT
        CALL hang
        CALL veletlen     ; a várakozás is keveri
        CALL irany
        POP  BC
        DJNZ var
        CALL lep
        JR   NC,kor       ; C = 1: nekiment valaminek
        LD   HL,0A00h     ; mély, recsegő hang
        CALL szol
        LD   B,25         ; fél másodperc
vil:    PUSH BC
        LD   A,B
        AND  49h
        OUT  (81h),A      ; villog a keret
        HALT
        CALL hang
        POP  BC
        DJNZ vil
        XOR  A
        OUT  (81h),A
        OUT  (0A8h),A
        OUT  (0ACh),A
ujra:   HALT
        LD   A,8
        CALL gombsor
        BIT  6,A          ; szóköz
        JR   Z,jatek
        LD   A,3
        CALL gombsor
        RLA               ; ESC
        JR   C,ujra
        RET
; ---- egy lépés
lep:    LD   HL,(fej)
        LD   DE,(ir)
        ADD  HL,DE        ; ide megy a feje
        LD   A,(HL)
        CP   ALMA
        JR   Z,eszik
        OR   A
        SCF
        RET  NZ           ; fal vagy a saját teste
        PUSH HL
        LD   HL,(eleje)   ; a farka vége lekerül
        CALL kivesz
        LD   (eleje),HL
        XOR  A
        LD   (DE),A
        POP  HL
        JR   fejre
eszik:  PUSH HL           ; a farka marad: nőtt egyet
        LD   (HL),KIGYO
        CALL etel
        CALL pont
        POP  HL
fejre:  LD   (HL),KIGYO
        LD   (fej),HL
        EX   DE,HL
        LD   HL,(vege)    ; a sor végére írjuk
        LD   (HL),E
        INC  HL
        LD   (HL),D
        CALL korbe
        LD   (vege),HL
        OR   A            ; C = 0: él
        RET
kivesz: LD   E,(HL)
        INC  HL
        LD   D,(HL)
korbe:  INC  HL
        LD   A,H          ; 4800h-4BFFh körben
        AND  3
        OR   48h
        LD   H,A
        RET
; ---- nyilak -> ir
irany:  LD   A,7
        CALL gombsor
        LD   HL,1
        BIT  2,A
        JR   Z,ujir
        LD   HL,-1
        BIT  5,A
        JR   Z,ujir
        LD   HL,40
        BIT  1,A
        JR   Z,ujir
        LD   HL,-40
        BIT  3,A
        RET  NZ
ujir:   LD   DE,(ir)
        PUSH HL
        ADD  HL,DE
        LD   A,H
        OR   L            ; épp visszafelé? nem lehet
        POP  HL
        RET  Z
        LD   (ir),HL
        RET
; ---- étel egy üres helyre
etel:   CALL veletlen
        LD   A,H
        AND  3
        ADD  A,42h         ; 4200h-45FFh
        LD   H,A
        LD   A,(HL)
        OR   A
        JR   NZ,etel      ; foglalt
        LD   (HL),ALMA
        RET
; ---- egy pont: sárga tégla a felső falban
pont:   LD   HL,007Ch     ; magas csippanás
        CALL szol
        LD   HL,(pontok)
        LD   (HL),SARGA
        INC  L
        LD   A,L
        CP   40
        JR   NC,tele      ; 39 pont: tele a sor
        LD   (pontok),HL
tele:   LD   HL,lassu
        AND  7            ; nyolc pontonként gyorsabb
        RET  NZ
        LD   A,(HL)
        CP   3
        RET  C
        DEC  (HL)
        RET
; ---- a kígyó a helyére
kezd:   CALL palya
        LD   HL,4200h+12*40+8
        LD   DE,4800h     ; a kígyó: hat tégla
        LD   (eleje),DE
        LD   B,6
kigy:   LD   (HL),KIGYO
        LD   A,L
        LD   (DE),A
        INC  DE
        LD   A,H
        LD   (DE),A
        INC  DE
        LD   (fej),HL
        INC  HL
        DJNZ kigy
        LD   (vege),DE
        LD   HL,1
        LD   (ir),HL      ; jobbra indul
        LD   HL,4201h
        LD   (pontok),HL
        LD   A,7
        LD   (lassu),A
        CALL etel
        RET
fej:    DW   0            ; a feje a képen
ir:     DW   1            ; merre megy
eleje:  DW   0            ; a sor eleje: a farka
vege:   DW   0            ; a sor vége
pontok: DW   0            ; a következő sárga tégla
lassu:  DB   7            ; képkocka lépésenként
        INCLUDE "JATEK.INC"
