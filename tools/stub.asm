; body of the stub: runs at 0080h
 org 80h
 ld sp,4000h
 ld hl,0
 ld (100h),hl
 ld a,0
 ld (102h),a
 ld hl,tab
.v: ld c,(hl)
 inc hl
 ld d,(hl)
 inc hl
 ld b,1
 push hl
 exos 16
 pop hl
 ld a,(hl)
 cp 22
 jr nc,.v
 ld a,1
 ld de,svid
 exos 1
 ld a,2
 ld de,skey
 exos 1
 ld a,1
 ld bc,101h
 ld de,1801h
 exos 11
 call 100h
 ld sp,4000h
 ld a,1
 ld de,smsg
 ld bc,smsge-smsg
 exos 8
 ld a,2
 exos 5
 ld c,60h
 exos 0
 ei
 ld de,sbas
 ld bc,0
 exos 26
 rst 0
tab: db 25,24,24,40,23,0,22,0
skey: db 9,"KEYBOARD:"
svid: db 6,"VIDEO:"
smsg: db 13,10,"(key)"
smsge:
sbas: db 5,"BASIC"
