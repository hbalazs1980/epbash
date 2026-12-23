import random,subprocess,sys
r=random.Random(int(sys.argv[1])); src=[open(f,'rb').read() for f in ('/tmp/ib/d/t1.bas','/tmp/ib/d/all.bas','/tmp/ib/n1/d/m.bas')]; bad=0
import os; d='/tmp/ib/z%s'%sys.argv[1]; os.makedirs(d,exist_ok=True); os.chdir(d)
for k in range(300):
    b=bytearray(r.choice(src))
    for _ in range(r.randint(1,6)):
        i=r.randrange(2,len(b)); b[i]=r.choice([0,1,0x60,0x80,0xc6,0xc2,255,r.randrange(256)])
    if r.random()<.3: b=b[:r.randrange(len(b))]
    open('f.bas','wb').write(b); p=subprocess.run(['/root/w/bash/hostbash','-c','baslist f.bas'],stdout=-1,stderr=-1,timeout=20)
    if b'anitizer' in p.stderr or b'runtime error' in p.stderr or p.returncode<0: bad+=1; print(p.stderr[-600:]); 
print('bad',bad)
