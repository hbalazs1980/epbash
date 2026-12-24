; arrows or joystick move the ball, space: the end
        CALL screen
        RET  NZ
; rays from the bottom, every 20 dots
        LD   HL,0
ray:
        PUSH HL
        LD   DE,160
        LD   BC,199*256+0
        LD   A,1
        CALL line
        POP  HL
        LD   DE,20
        ADD  HL,DE
        LD   A,H
        CP   1            ; from 256 up to 320
        JR   C,ray
        LD   A,L
        CP   64
        JR   C,ray
main:   LD   BC,(place)
        LD   HL,ball
        CALL sprite       ; draw it
        LD   B,2
        CALL wait
        LD   BC,(place)
        LD   HL,ball
        CALL sprite       ; remove it
        CALL joy
        LD   BC,(place)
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
.d      LD   A,C          ; it stays on the picture
        CP   77
        JR   NC,main
        LD   A,B
        CP   185
        JR   NC,main
        LD   (place),BC
        JR   main
place:  DB   20,90        ; column, line
; a ball, 4 bytes wide, 16 lines
ball:   DB   4,16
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
; ---- Picture, 320x200, 4 colours
screen: EXOS 24
        OR   A
        RET  NZ           ; no more memory
        LD   A,C
        CP   0FCh
        JR   C,screen     ; Nick only sees FCh-FFh
        OUT  (0B1h),A
        LD   HL,4000h
        LD   DE,4001h
        LD   BC,15999
        LD   (HL),L
        LDIR              ; clear it
        EX   DE,HL
        LD   DE,7E80h
        LD   HL,sclpt
        LD   BC,112
        LDIR              ; the description for Nick
        IN   A,(0B1h)
        RRCA
        RRCA
        AND  0C0h
        LD   (7E85h),A    ; the segment for Nick
        LD   A,0E8h
        OUT  (82h),A
        IN   A,(0B1h)
        AND  3
        ADD  A,A
        ADD  A,A
        OR   3
        OUT  (83h),A
        OR   0C0h
        OUT  (83h),A      ; it draws from here
        XOR  A
        RET
sclpt:  DB   256-200,32h,11,51,0,0,0,0
sccol:
        DB   0,255,49h,92h,0,0,0,0; black, white, red, green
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
; ---- Address of a picture byte
address:
        PUSH DE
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
; ---- Plot a dot
plot:   PUSH BC
        PUSH DE
        PUSH HL
        PUSH AF
        LD   A,E
        AND  3
        PUSH AF           ; which one in the byte
        SRL  D
        RR   E
        SRL  E
        LD   C,E
        CALL address
        POP  AF
        LD   B,A
        LD   A,88h        ; the two bits of a dot
        INC  B
.shift  DEC  B
        JR   Z,.found
        RRCA
        JR   .shift
.found  LD   B,A
        POP  AF
        LD   D,0
        RRCA
        JR   NC,.low
        LD   D,0F0h
.low    RRCA
        LD   A,D
        JR   NC,.byte
        OR   15
.byte   XOR  (HL)
        AND  B
        XOR  (HL)         ; only the bits of the dot change
        LD   (HL),A
        POP  HL
        POP  DE
        POP  BC
        RET
; ---- Draw a line
line:   LD   (.col),A
        LD   (.endx),HL
        LD   A,C
        LD   (.endy),A
        PUSH BC
        LD   BC,1
        OR   A
        SBC  HL,DE
        JR   NC,.right
        XOR  A            ; to the left: HL = -HL
        SUB  L
        LD   L,A
        SBC  A,A
        SUB  H
        LD   H,A
        LD   BC,-1
.right  LD   (.stepx),BC
        LD   (.distx),HL
        POP  BC
        LD   A,C
        LD   C,1
        SUB  B
        JR   NC,.down
        NEG
        LD   C,255
.down   LD   L,A
        LD   H,0
        LD   (.disty),HL
        LD   A,C
        LD   (.stepy),A
        PUSH DE
        EX   DE,HL
        LD   HL,(.distx)
        OR   A
        SBC  HL,DE
        LD   (.err),HL
        POP  DE
.step   LD   A,(.col)
        CALL plot
        LD   HL,(.endx)
        OR   A
        SBC  HL,DE
        JR   NZ,.go
        LD   A,(.endy)
        CP   B
        RET  Z            ; it has arrived
.go     LD   HL,(.err)
        ADD  HL,HL
        PUSH HL
        PUSH DE
        LD   DE,(.disty)
        ADD  HL,DE
        BIT  7,H
        JR   NZ,.nox
        LD   A,H
        OR   L
        JR   Z,.nox
        LD   HL,(.err)
        OR   A
        SBC  HL,DE
        LD   (.err),HL
        POP  DE
        LD   HL,(.stepx)  ; a step to the side
        ADD  HL,DE
        EX   DE,HL
        PUSH DE
.nox    POP  DE
        POP  HL
        PUSH DE
        LD   DE,(.distx)
        OR   A
        SBC  HL,DE
        BIT  7,H
        JR   Z,.noy
        LD   HL,(.err)
        ADD  HL,DE
        LD   (.err),HL
        LD   A,(.stepy)   ; a step up or down
        ADD  A,B
        LD   B,A
.noy    POP  DE
        JR   .step
.endx   DW   0
.endy   DB   0
.distx  DW   0
.disty  DW   0
.stepx  DW   0
.stepy  DB   0
.err    DW   0
.col    DB   0
; ---- Draw a sprite
sprite: PUSH HL
        CALL address
        EX   DE,HL
        POP  HL
        LD   C,(HL)       ; width
        INC  HL
        LD   B,(HL)       ; height
        INC  HL
.line   PUSH BC
        PUSH DE
        LD   B,C
.byte   LD   A,(DE)
        XOR  (HL)
        LD   (DE),A
        INC  HL
        INC  DE
        DJNZ .byte
        POP  DE
        EX   DE,HL
        LD   BC,80
        ADD  HL,BC
        EX   DE,HL
        POP  BC
        DJNZ .line
        RET
; ---- Wait some frames
wait:   HALT
        DJNZ wait
        RET
; ---- Joystick and arrow keys
joy:    LD   C,0
        DI
        LD   A,7          ; the row of the arrows
        OUT  (0B5h),A
        IN   A,(0B5h)     ; 0 = pressed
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
        BIT  6,A          ; space
        JR   NZ,.e
        SET  4,C
.e      LD   B,5          ; the external one: rows 4-0, port 0B6h
        LD   D,1
.ext    LD   A,B
        DEC  A
        OUT  (0B5h),A
        IN   A,(0B6h)
        RRA
        JR   C,.no
        LD   A,C
        OR   D
        LD   C,A
.no     SLA  D
        DJNZ .ext
        EI
        LD   A,C
        OR   A
        RET
