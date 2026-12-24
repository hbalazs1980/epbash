; SNAKE. Arrows, ESC = the end, space = new game
SNAKE:  EQU  92h          ; green
APPLE:  EQU  49h          ; red
YELLOW: EQU  0DBh         ; yellow
        CALL screen
        RET  NZ
game:   CALL begin
turn:   LD   A,(slow)
        LD   B,A
wait:   PUSH BC
        HALT
        CALL sound
        CALL random       ; the waiting stirs it too
        CALL steer
        POP  BC
        DJNZ wait
        CALL step
        JR   NC,turn      ; C = 1: it hit something
        LD   HL,0A00h     ; a deep, rough sound
        CALL beep
        LD   B,25         ; half a second
flash:  PUSH BC
        LD   A,B
        AND  49h
        OUT  (81h),A      ; the border flashes
        HALT
        CALL sound
        POP  BC
        DJNZ flash
        XOR  A
        OUT  (81h),A
        OUT  (0A8h),A
        OUT  (0ACh),A
again:  HALT
        LD   A,8
        CALL keyrow
        BIT  6,A          ; space
        JR   Z,game
        LD   A,3
        CALL keyrow
        RLA               ; ESC
        JR   C,again
        RET
; ---- one step
step:   LD   HL,(head)
        LD   DE,(dir)
        ADD  HL,DE        ; its head goes here
        LD   A,(HL)
        CP   APPLE
        JR   Z,eats
        OR   A
        SCF
        RET  NZ           ; a wall or its own body
        PUSH HL
        LD   HL,(front)   ; the end of the tail goes
        CALL take
        LD   (front),HL
        XOR  A
        LD   (DE),A
        POP  HL
        JR   onhead
eats:   PUSH HL           ; the tail stays: it has grown
        LD   (HL),SNAKE
        CALL food
        CALL point
        POP  HL
onhead: LD   (HL),SNAKE
        LD   (head),HL
        EX   DE,HL
        LD   HL,(rear)    ; write it at the end of the queue
        LD   (HL),E
        INC  HL
        LD   (HL),D
        CALL round
        LD   (rear),HL
        OR   A            ; C = 0: alive
        RET
take:   LD   E,(HL)
        INC  HL
        LD   D,(HL)
round:  INC  HL
        LD   A,H          ; 4800h-4BFFh, round and round
        AND  3
        OR   48h
        LD   H,A
        RET
; ---- arrows -> ir
steer:  LD   A,7
        CALL keyrow
        LD   HL,1
        BIT  2,A
        JR   Z,newdir
        LD   HL,-1
        BIT  5,A
        JR   Z,newdir
        LD   HL,40
        BIT  1,A
        JR   Z,newdir
        LD   HL,-40
        BIT  3,A
        RET  NZ
newdir: LD   DE,(dir)
        PUSH HL
        ADD  HL,DE
        LD   A,H
        OR   L            ; just backwards? not allowed
        POP  HL
        RET  Z
        LD   (dir),HL
        RET
; ---- food on an empty place
food:   CALL random
        LD   A,H
        AND  3
        ADD  A,42h        ; 4200h-45FFh
        LD   H,A
        LD   A,(HL)
        OR   A
        JR   NZ,food      ; not empty
        LD   (HL),APPLE
        RET
; ---- a point: a yellow brick in the top wall
point:  LD   HL,007Ch     ; a high beep
        CALL beep
        LD   HL,(points)
        LD   (HL),YELLOW
        INC  L
        LD   A,L
        CP   40
        JR   NC,full      ; 39 points: the row is full
        LD   (points),HL
full:   LD   HL,slow
        AND  7            ; faster after every eighth
        RET  NZ
        LD   A,(HL)
        CP   3
        RET  C
        DEC  (HL)
        RET
; ---- the snake to its place
begin:  CALL field
        LD   HL,4200h+12*40+8
        LD   DE,4800h     ; the snake: six bricks
        LD   (front),DE
        LD   B,6
body:   LD   (HL),SNAKE
        LD   A,L
        LD   (DE),A
        INC  DE
        LD   A,H
        LD   (DE),A
        INC  DE
        LD   (head),HL
        INC  HL
        DJNZ body
        LD   (rear),DE
        LD   HL,1
        LD   (dir),HL     ; it starts to the right
        LD   HL,4201h
        LD   (points),HL
        LD   A,7
        LD   (slow),A
        CALL food
        RET
head:   DW   0            ; its head on the screen
dir:    DW   1            ; which way it goes
front:  DW   0            ; the front of the queue: the tail
rear:   DW   0            ; the end of the queue
points: DW   0            ; the next yellow brick
slow:   DB   7            ; frames for a step
        INCLUDE "GAME.INC"
