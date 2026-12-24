; PROBA.ASM: csillagok, mindig eggyel tobb
        ORG  100h
start:  LD   L,1          ; ennyi csillag az elso sorban
sor:    LD   H,L
csillag:
        LD   B,"*"
        CALL kiir
        DEC  H
        JR   NZ,csillag
        LD   B,13         ; uj sor
        CALL kiir
        LD   B,10
        CALL kiir
        INC  L
        LD   A,L
        CP   6            ; ot sor utan vege
        JR   NZ,sor
        RET
; B kiirasa a kepernyore (az 1-es csatornara)
kiir:   LD   A,1
        EXOS 7
        RET
