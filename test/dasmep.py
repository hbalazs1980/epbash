#!/usr/bin/env python3
"""dasm on the machine against dasm on the PC (hostbash), and asm of its text gives the program back: dasmep.py RAM file.com ..."""
import subprocess, os, re, sys, tempfile, random
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,H+'/test'); from ep import Emu
ram=int(sys.argv[1]); d=tempfile.mkdtemp(); fs=[]; R=random.Random(5)
for i,f in enumerate(sys.argv[2:]): b=open(f,'rb').read(); fs.append(('p%d'%i,b,''))
code=b''.join(b[16:9000] for _,b,_ in fs)
for i in range(3): o=R.randrange(len(code)-900); b=code[o:o+R.randrange(1,900)]; fs.append(('r%d'%i,bytes([0,5])+len(b).to_bytes(2,'little')+bytes(12)+b,'')); 
fs.append(('raw',code[100:1500],'-l -a 8000 -c 8123'))
A=d+'/a.img'; B=d+'/b.img'
for i in (A,B): subprocess.run(['mformat','-C','-i',i,'-f','1440','::'],check=True)
for n,b,o in fs:
    open(d+'/%s.com'%n,'wb').write(b)
    subprocess.run([H+'/hostbash','-c','dasm %s -o %s.asm %s.com'%(o,n,n)],cwd=d,check=True,stdout=subprocess.DEVNULL)
subprocess.run(['mcopy','-i',A,H+'/build/BASH.COM']+[d+'/%s.com'%n for n,_,_ in fs]+['::'],check=True)
sym={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open(H+'/build/bash.map').read(),re.M)}
os.environ['EP_DISKB']=B; e=Emu(d,ram,disk=A,fio=False); e.boot('bash.com',wait=2500, sym=sym); e.w(200); e.dseg=e.peek(sym['_dseg'])[0]; e.ready(sym['_ed_on'])
def do(c):
    e.type(c+'\n'); n=0
    while not e.ready(sym['_ed_on'],1) and n<9000: n+=1
    print(ram,c,'%.0f s'%(n/5),flush=True)
bad=0
for n,b,o in fs:
    do('dasm %s -o b:%s.asm %s.com'%(o,n,n))
    if len(b)<30000: do('asm %s -o b:%s.com b:%s.asm'%('-b' if o else '',n,n))
e.shot(d+'/s.png'); e.close()
def get(n):
    p=d+'/x_'+n; subprocess.run(['mcopy','-n','-o','-i',B,'::'+n,p],stderr=subprocess.DEVNULL); return open(p,'rb').read() if os.path.exists(p) else None
for n,b,o in fs:
    a=get(n+'.asm'); k=a==open(d+'/%s.asm'%n,'rb').read(); s='text SAME' if k else 'text DIFFERENT'
    if len(b)<30000: c=get(n+'.com'); w=b if o else b[:16+int.from_bytes(b[2:4],'little')]; q=c is not None and (c if o else c[16:])==(w if o else w[16:]); s+=', program SAME' if q else ', program DIFFERENT'; k=k and q
    print(n,len(b),s); bad|=not k
print(d); sys.exit(bad)
