; HIBA.ASM: szandekos hiba, a rutin nem adja vissza a vermet
        LD   B,3
ujra:   CALL rutin
        DJNZ ujra
        RET
rutin:  PUSH BC
        LD   A,1
        LD   B,"!"
        EXOS 7
        RET               ; hianyzik elole a POP BC
