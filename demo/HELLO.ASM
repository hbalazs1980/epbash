; HELLO.ASM: az elso assembler program
;   forditas es futtatas:  asm -r hello.asm      EPVI-ben:  :run
        org  100h
start:  ld   sp,100h            ; sajat verem
        ld   hl,modes           ; 40 oszlop, 24 sor, szoveges kep
setv:   ld   c,(hl)             ; EXOS-valtozo szama
        inc  c
        jr   z,open             ; 0FFh: vege
        dec  c
        inc  hl
        ld   d,(hl)             ; az erteke
        inc  hl
        ld   b,1                ; 1 = beallitas
        push hl
        exos 16
        pop  hl
        jr   setv
open:   ld   a,1                ; 1-es csatorna: a kep
        ld   de,video
        exos 1
        ld   a,2                ; 2-es csatorna: a billentyuzet
        ld   de,keyb
        exos 1
        ld   a,1                ; a kep megjelenitese
        ld   bc,0101h
        ld   de,1801h
        exos 11
        ld   a,1                ; a szoveg kiirasa
        ld   de,text
        ld   bc,textend-text
        exos 8
        ld   a,2                ; egy billentyu
        exos 5
exit:   ld   c,60h              ; vege: az EXOS alaphelyzetbe all,
        exos 0
        ld   de,basic           ; es a BASIC-et hivjuk: a shell jon vissza
        ld   bc,0
        exos 26
        jr   exit

basic:  db   5,"BASIC"
modes:  db   22,0, 23,0, 24,40, 25,24, 0FFh
video:  db   6,"VIDEO:"
keyb:   db   9,"KEYBOARD:"
text:   db   "Hello, Enterprise!",13,10,13,10
        db   "Nyomj egy billentyut."
textend:
        end
