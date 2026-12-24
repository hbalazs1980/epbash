#!/usr/bin/env python3
"""asm on the machine against asm on the PC (hostbash, checked against sjasmplus): every instruction, 600 expressions, an INCLUDE; asmtest.py [RAM]
The generator of the source is that of the common core (test/asmtest.py of Z80TAN)."""
import subprocess, random, os, re, sys, tempfile
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,H+'/test'); from ep import Emu
r8='b c d e h l (hl) a'.split(); x=['ixh','ixl','iyh','iyl']; ix=['(ix+5)','(iy-7)','(ix)','(ix+127)','(iy-128)','(ix + n8 - 1)']
L=[]; add=L.append
for r in r8:
  for s in r8:
    if (r,s)!=('(hl)','(hl)'): add(f'ld {r},{s}')
  add(f'ld {r},12'); add(f'inc {r}'); add(f'dec {r}')
  if r!='(hl)':
    for i in ix: add(f'ld {r},{i}'); add(f'ld {i},{r}')
    add(f'in {r},(c)'); add(f'out (c),{r}')
for r in x:
  for s in 'b c d e a'.split(): add(f'ld {r},{s}'); add(f'ld {s},{r}')
  add(f'ld {r},{r[:2]}l'); add(f'ld {r},{r[:2]}h'); add(f'ld {r},-3'); add(f'inc {r}'); add(f'dec {r}')
for i in ix: add(f'ld {i},0x5a'); add(f'inc {i}'); add(f'dec {i}')
for o in 'add adc sub sbc and xor or cp'.split():
  for r in r8+x+ix+['200','-1',"'A'"]:
    add(f'{o} {r}' if o in('sub','and','xor','or','cp') else f'{o} a,{r}')
for o in 'rlc rrc rl rr sla sra sll srl'.split():
  for r in r8+ix: add(f'{o} {r}')
for o in 'bit res set'.split():
  for n in range(8):
    for r in r8+ix[:2]: add(f'{o} {n},{r}')
for r in 'bc de hl sp ix iy'.split():
  add(f'ld {r},1234h'); add(f'ld {r},(1234h)'); add(f'ld (lab),{r}'); add(f'inc {r}'); add(f'dec {r}')
  if r not in('ix','iy'): add(f'add hl,{r}'); add(f'adc hl,{r}'); add(f'sbc hl,{r}')
  if r!='hl' and r!='iy': add(f'add ix,{r}')
  if r!='hl' and r!='ix': add(f'add iy,{r}')
  if r!='sp': add(f'push {r}'); add(f'pop {r}')
for s in ('push af|pop af|ld sp,hl|ld sp,ix|ld sp,iy|ld a,i|ld a,r|ld i,a|ld r,a|ld a,(bc)|ld a,(de)|ld (bc),a|ld (de),a|ld a,(lab)|ld (lab),a|'
  "ex af,af'|ex de,hl|ex (sp),hl|ex (sp),ix|ex (sp),iy|jp (hl)|jp (ix)|jp (iy)|in a,(5)|out (5),a|in f,(c)|out (c),0|im 0|im 1|im 2|ret|"
  'nop|halt|di|ei|exx|ccf|scf|cpl|daa|rlca|rrca|rla|rra|neg|retn|reti|rrd|rld|ldi|cpi|ini|outi|ldd|cpd|ind|outd|ldir|cpir|inir|otir|lddr|cpdr|indr|otdr').split('|'): add(s)
for c in 'nz z nc c po pe p m'.split():
  add(f'ret {c}'); add(f'call {c},lab'); add(f'jp {c},later')
  if c in('nz','z','nc','c'): add(f'jr {c},$+20'); add(f'jr {c},$-100')
for n in range(0,64,8): add(f'rst {n}')
add('jr $'); add('djnz $-5'); add('jp lab'); add('call later')
for s in ['db 1,2,"szia; , ok",13,10',"db 'a','b'","db 'it''s'",'dw 1,2,lab,later-lab','db "a"+1','db -1,255,-128','ds 5','ds 3,0xff','db $ & 255,%1010,1010b,$ff,0ffh,0xff,#1f,17o','dw $,-1,~5',
          "ld a,'\"'",'ld a,";"',"ld hl,later - lab + (3*4)",'ld a,(n8)+0','ld a,(1+2)*3','ld hl,(lab+2)*1','ld hl,((lab+2))','LD A,(IX+5)','Ld Bc,LAB' if 0 else 'LD BC,lab']: add(s)
random.seed(5)
def ex(d):
  if d==0 or random.random()<.2: return random.choice(['1','7','0x1234','n8','lab','later','$','200','%101'])
  o=random.choice(['+','-','*','/','%','&','|','^','<<','>>'])
  a,b=ex(d-1),ex(d-1)
  if o in('/','%'): b=str(random.randint(1,50))
  if o in('<<','>>'): b=str(random.randint(0,12))
  if o in '|^&<<>>' : return f'({a}) {o} ({b})' if random.random()<.5 else f'{a} {o} {b}'
  return f'({a} {o} {b})' if random.random()<.4 else f'{a}{o}{b}'
EX=[ex(3) for i in range(600)]
for i in range(600): add(f'dw EXPR{i}')
src=' org 100h\nn8 equ 3\nlab:\n'
for i,l in enumerate(L): src+=(f'l{i}: ' if i%3 else '\t')+l+(' ; comment' if i%5==0 else '')+'\n'
src+='main: nop\n.l: djnz .l\n jr .e\n.e ret\nother nop\n.l: jr .l\nc2 = 77\n ld a,c2\nlater: nop\n'
for i,e in enumerate(EX): src=src.replace(f'EXPR{i}'+('\n' if f'EXPR{i}\n' in src else ' '),e+('\n' if f'EXPR{i}\n' in src else ' '))

d=tempfile.mkdtemp(); ram=int(sys.argv[1]) if len(sys.argv)>1 else 1600
src=src.replace('dw EXPR','dw 1+0*').replace('main: nop','main: nop\n include "inc.asm"\n')
if ram<200: src='\n'.join(src.split('\n')[:330])       # (more labels do not fit)
src+="""
ADDK MACRO rr,k
 push de
 ld de,k ; a comment
 add rr,de
.w djnz .w
 pop de
 ENDM
q1: ADDK hl,5
 ADDK ix , 6*2
cnt DEFL 0
 REPT 9
 IF cnt-4
 dw cnt*cnt,q1
 ELSE
 ADDK hl,cnt
 ENDIF
cnt DEFL cnt+1
 ENDM
 IFNDEF q1
 nop
 ENDIF
 REPT 3
 REPT 2
 db "it's",1
 ENDM
 ENDM
"""
open(d+'/t.asm','w').write(src); open(d+'/inc.asm','w').write('inc1: ld hl,inc1\n.x djnz .x\n incbin "inc.asm"\n')
subprocess.run([H+'/hostbash','-c','asm -l t.lst t.asm >h.txt; mv t.com h.com; mv t.lst h.lst'],cwd=d,check=True)
A=d+'/a.img'; subprocess.run(['mformat','-C','-i',A,'-f','1440','::'],check=True)
subprocess.run(['mcopy','-i',A,H+'/build/BASH.COM',d+'/t.asm',d+'/inc.asm','::'],check=True)
sym={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open(H+'/build/bash.map').read(),re.M)}
e=Emu(d,ram,disk=A,fio=False); e.boot('bash.com',wait=2500, sym=sym); e.w(200); e.dseg=e.peek(sym['_dseg'])[0]; e.ready(sym['_ed_on'])
bad=0
for c in ('asm t.asm >t.txt','asm -l t.lst -o u.com t.asm','printf " ld a,300\\n" >v.asm; asm v.asm; echo $? >v.txt'):
    e.type(c+'\n'); n=0
    while not e.ready(sym['_ed_on'],1) and n<9000: n+=1
    print(ram,c,'%.0f s'%(n/5),flush=True)
e.shot(d+'/s.png'); e.close()
for x,y in (('t.txt','h.txt'),('t.com','h.com'),('u.com','h.com'),('t.lst','h.lst')):
    subprocess.run(['mcopy','-n','-i',A,'::'+x,d+'/r_'+x]); p=d+'/r_'+x
    k=os.path.exists(p) and open(p,'rb').read().replace(b'\r',b'')==open(d+'/'+y,'rb').read().replace(b'\r',b''); print(x,'SAME' if k else 'DIFFERENT'); bad|=not k
print(d,len(src.split('\n')),'lines'); sys.exit(bad)
