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
