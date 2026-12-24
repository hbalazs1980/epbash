#!/usr/bin/env python3
"""diff of the shell on the PC with big files (and with the code of the big files on small ones): the result must be a right one (patch makes b from a),
and not much longer than that of GNU diff. diffbig.py SEED N [hostbash]"""
import subprocess as S, random, sys, os, tempfile
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); B=sys.argv[3] if len(sys.argv)>3 else H+'/hostbash'; big='big' in sys.argv
d=tempfile.mkdtemp(); os.chdir(d); bad=0; tot=[0,0]; same=0
for seed in range(int(sys.argv[1]),int(sys.argv[1])+int(sys.argv[2])):
    R=random.Random(seed); n=R.choice([0,1,5,40,200] if not big else [1500,4000,7000]); v=R.choice([3,30,10000])
    if big: v=max(v,30)
    a=['line %d'%R.randrange(v) for i in range(n)]; b=a[:]
    for k in range(R.choice([1,3,20,80])):
        o=R.randrange(4); i=R.randrange(len(b)+1); m=R.choice([1,2,9,60 if n>100 else 2,900 if big else 3])
        if o==0: b[i:i]=['new %d'%R.randrange(v) for j in range(m)]
        elif o==1: del b[i:i+m]
        elif o==2: b[i:i+m]=['chg %d'%R.randrange(v)]*R.randrange(3)
        else: b[i:i]=b[:m]
    if len(b)>15000: b=b[:15000]
    open('a','w').write('\n'.join(a)+'\n'*R.choice([0,1])); open('b','w').write('\n'.join(b)+'\n'*R.choice([0,1]))
    x=S.run([B,'-c','diff -u a b'],capture_output=True); g=S.run(['diff','-u','a','b'],capture_output=True)
    if x.returncode!=g.returncode or x.stderr: print(seed,'status',x.returncode,g.returncode,x.stderr[:300]); bad+=1; continue
    if x.returncode==0: continue
    open('p','wb').write(x.stdout); S.run('cp a c; patch -s c p',shell=True,capture_output=True)
    if open('c','rb').read()!=open('b','rb').read(): print(seed,'WRONG',d); bad+=1; os.system('cp a a.%d; cp b b.%d'%(seed,seed)); continue
    f=lambda t: sum(l[:1] in b'+-' and l[:3] not in(b'+++',b'---') for l in t.split(b'\n') if l)
    tot[0]+=f(x.stdout); tot[1]+=f(g.stdout); same+=x.stdout.split(b'\n')[2:]==g.stdout.split(b'\n')[2:]
print('bad',bad,'changed lines: ours',tot[0],'GNU',tot[1],'identical',same); sys.exit(bad!=0)
