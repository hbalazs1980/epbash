; MAKRO.ASM: csikok egy makroval
CSIK    MACRO hany,jel      ; egy sor: ennyi jel
        LD   H,hany
.egy    LD   B,jel
        CALL kiir
        DEC  H
        JR   NZ,.egy
        LD   B,13
        CALL kiir
        LD   B,10
        CALL kiir
        ENDM
n       DEFL 1
        REPT 8              ; nyolc sor, egyre hosszabb
        CSIK n*4,"*"
n       DEFL n+1
        ENDM
        LD   A,szm
        CSIK 32,"="
        CALL kir
        RET
kiir:   LD   A,1
        EXOS 7
        RET
