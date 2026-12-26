; Sounds: the keys 1 to 9, ESC: the end. P = at real speed
        LD   A,1
        LD   DE,txt
        LD   BC,txte-txt
        EXOS 8
main:   HALT              ; wait for the next frame
        CALL sndplay
        LD   A,2
        EXOS 9
        LD   A,C
        OR   A
        JR   NZ,main        ; no key
        LD   A,2
        EXOS 5
        LD   A,B
        CP   27
        JR   Z,quit
        SUB  "1"          ; the number of the sound
        CP   9
        JR   NC,main
        ADD  A,A
        LD   E,A
        LD   D,0
        LD   HL,table
        ADD  HL,DE
        LD   A,(HL)
        INC  HL
        LD   H,(HL)
        LD   L,A
        CALL sndstart
        JR   main           ; here the game would go on
quit:   LD   HL,hush
        CALL sndstart
        CALL sndplay
        RET
txt:   DB   "1-9: sound, ESC: quit"
txte:
table:  DW   laser,bang,jump,coin,step
        DW   siren,drum,victory,over
hush:  DB   1
        DB   1,0,0,0,0,0,0,0,0
laser:  DB   1                    ; sound: so many steps
        DB   18,40,0,12,50,50,2,0,0      ; F#7
bang:   DB   2                    ; sound: so many steps
        DB   4,200,31h,40,63,63,0,1,63   ; C#4
        DB   40,0,33h,40,50,50,1,33,55   ; E3
jump:   DB   2                    ; sound: so many steps
        DB   6,55,2,-30,45,45,0,0,0      ; A3
        DB   8,140,1,-18,40,40,5,0,0     ; D#4
coin:   DB   2                    ; sound: so many steps
        DB   4,126,0,0,50,50,0,0,0       ; H5
        DB   22,94,0,0,50,50,2,0,0       ; E6
step:   DB   1                    ; sound: so many steps
        DB   3,0,28h,60,40,40,10,32,30   ; H1
siren:  DB   4                    ; sound: so many steps
        DB   15,27,1,-4,40,20,0,0,0      ; A4
        DB   15,224,0,4,20,40,0,0,0      ; C#5
        DB   15,27,1,-4,40,20,0,0,0      ; A4
        DB   15,224,0,4,20,40,1,0,0      ; C#5
drum:   DB   1                    ; sound: so many steps
        DB   14,0,3,90,60,60,4,0,50      ; E3
victory: DB   5                   ; sound: so many steps
        DB   7,238,0,0,45,45,3,0,0       ; C5
        DB   7,189,0,0,45,45,3,0,0       ; E5
        DB   7,158,0,0,45,45,3,0,0       ; G5
        DB   14,118,0,0,50,50,2,0,0      ; C6
        DB   30,94,0,0,50,50,1,0,0       ; E6
over:   DB   4                    ; sound: so many steps
        DB   14,62,1,0,45,45,2,0,0       ; G4
        DB   14,122,1,0,45,45,2,0,0      ; E4
        DB   14,196,1,0,45,45,2,0,0      ; C#4
        DB   45,125,2,3,50,50,1,0,0      ; G3
; ---- sound effects: HL = the sound, CALL sndstart; then CALL sndplay in every frame (after HALT)
sndstart:
        LD   A,(HL)
        LD   (hdb),A
        INC  HL
        LD   (hhol),HL
        LD   A,1
        LD   (hido),A
        RET
sndplay:LD   A,(hido)     ; 0: nothing sounds
        OR   A
        RET  Z
        PUSH IX
        LD   IX,hmost
        DEC  A
        LD   (hido),A
        JR   NZ,hmegy
        LD   A,(hdb)
        SUB  1
        JR   C,hhush
        LD   (hdb),A
        LD   HL,(hhol)    ; the next step
        LD   DE,hmost
        LD   BC,9
        LDIR
        LD   (hhol),HL
        LD   A,(IX+0)
        LD   (hido),A
        JR   hki
hmegy:  LD   C,(IX+3)     ; slide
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
        LD   HL,hmost+4   ; fade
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
hhush: XOR  A            ; the end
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
