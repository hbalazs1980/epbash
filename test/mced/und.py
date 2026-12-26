"""und.py SEED N: random changes, then everything undone (the original text must be back) and redone"""
import cmp; import sys; cmp.seed=0
from cmp import *
seed=int(sys.argv[1]); N=int(sys.argv[2]); R=random.Random(seed); D=data(R)
s=M({'t.txt':D},ram=int(sys.argv[3]) if len(sys.argv)>3 else 1600); s.e.type('mcedit t.txt\n',gap=5); s.e.w(100); s.idle()
nm=[n for n in OPS if n not in('save','undo','redo','find','again')]; W=[OPS[n][0]+(2 if n in('ar','ad','f5','f6','f8','sins','cins') else 0) for n in nm]; log=[]
for i in range(N):
    n=R.choices(nm,W)[0]; _,k=OPS[n][1](R); log.append(n); E(s,k); s.idle(q0=3)
t=s.st(); fin=s.text(t); chk=fin.count(b'\n')==t['nl']
def back(k):
    p=None; c=0
    while c<900:
        E(s,[k]*5); s.idle(q0=3); c+=5; t=s.st(); x=s.text(t)
        if t['nl']!=x.count(b'\n') or x[:t['ls']].count(b'\n')!=t['cl'] or x[:t['tp']].count(b'\n')!=t['tl']: print('STATE',seed,t); 
        b=s.mem(t['me']+231,72); up=b[66]|b[67]<<8
        if up==p: return x,c
        p=up
s.shot('/tmp/me/f_v%d.png'%seed)
a,ca=back('{C-u}'); b,cb=back('{ESC}r')
ok=a==D and b==fin and chk
print('und',seed,'ok' if ok else 'BAD',ca,cb,len(D),len(fin),'undo',a==D,'redo',b==fin,'nl',chk,'' if ok else s.d,flush=True)
if not ok: s.shot('/tmp/me/f_u%d.png'%seed); open(s.d+'/r','wb').write(repr((D,a,fin,b,log)).encode())
s.e.close()
