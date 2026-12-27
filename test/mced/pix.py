"""pix.py SEED N old|new [RAM]: random keys, a hash of the picture after each; the same with an older shell (o/BASH.COM and old.map in /tmp/sp6) and the new one.
REFRESH: Ctrl-L changed the picture (it may: it ends a growing empty block)"""
import sys,os,hashlib,json
seed,N,who=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]; ram=int(sys.argv[4]) if len(sys.argv)>4 else 1600
sys.path.insert(0,'/tmp/me'); import mk
if who=='old':
    import re
    mk.sym.clear(); mk.sym.update({m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open('/tmp/sp6/old.map').read(),re.M)})
    r0=mk.subprocess.run
    import types; p=types.SimpleNamespace(**{k:getattr(mk.subprocess,k) for k in('run','PIPE','Popen')}); 
    def cp(a,**k):
        a=['/tmp/sp6/o/BASH.COM' if x=='/root/w/bash/build/BASH.COM' else x for x in a]; return r0(a,**k)
    p.run=cp; mk.subprocess=p
sys.path.insert(0,'/root/w/bash/test/mced'); import cmp; cmp.seed=seed
from cmp import *
R=random.Random(seed); D=data(R); asm=open('/tmp/sp6/kod.asm','rb').read()
s=mk.M({'t.asm' if seed&1 else 't.txt':asm if seed&1 else D},ram=ram); s.e.type('mcedit %s\n'%('t.asm' if seed&1 else 't.txt'),gap=5); s.e.w(100); s.idle()
OPS['menu']=(3,lambda R:([],['{S-F1}\n']+['{RIGHT}']*R.randrange(4)+['{DOWN}']*R.randrange(3)+['{ESC}']),None)
OPS['mark']=(3,lambda R:([],['{F3}']+['{DOWN}']*R.randrange(1,8)+['{F3}']),None)
OPS['f4']=(1,lambda R:([],['{F4}'+R.choice(['a','LD','alpha'])+'{TAB}xy\n','r','r','a','\n']),None)
OPS['all']=(.4,lambda R:([],['{F7}a\t','\t'*9,'\n']),None) if 0 else (.4,lambda R:([],['{C-s}']),None)
OPS['new']=(.5,lambda R:([],['{C-n}','{ESC}w']),None); OPS['nw']=(1,lambda R:([],['{ESC}w']),None)
OPS['help']=(.5,lambda R:([],['{F1}','{ESC}']),None)
nm=[n for n in OPS if n not in('save','again')]; W=[OPS[n][0]+(2 if n in('ar','ad','f5','f6','f8','undo','redo') else 0) for n in nm]
out=[]; full=0
for i in range(N):
    n=R.choices(nm,W)[0]; _,k=OPS[n][1](R)
    for x in k: E(s,[x]); s.idle(q0=3)
    h=hashlib.md5(s.grab().tobytes()).hexdigest(); f=''
    if who=='new':
        s.grab().save('/tmp/sp6/o/n%d_%d.png'%(seed,i)) if os.environ.get('PIC') else 0
        if i%4==3: E(s,['{C-l}']); s.idle(q0=3); f=hashlib.md5(s.grab().tobytes()).hexdigest(); full+=f!=h; f!=h and print('REFRESH',seed,i,n,flush=True)
    else:
        s.grab().save('/tmp/sp6/o/o%d_%d.png'%(seed,i)) if os.environ.get('PIC') else 0
        if i%4==3: E(s,['{C-l}']); s.idle(q0=3)
    out.append((n,h))
json.dump(out,open('/tmp/sp6/o/%s%d.json'%(who,seed),'w')); t=s.st(); open('/tmp/sp6/o/%s%d.txt'%(who,seed),'wb').write(s.text(t)); s.e.close()
o='/tmp/sp6/o/%s%d.json'%('old' if who=='new' else 'new',seed)
if os.path.exists(o):
    q=json.load(open(o)); d=[i for i in range(N) if list(out[i])!=q[i]]; print(seed,'differ at',d[:12],[out[i][0] for i in d[:12]],'of',N,'refresh',full,flush=True)
else: print(seed,who,'ready','refresh',full,flush=True)
