"""cmp.py SEED N [ops,...]: the same keys to the mcview of Linux (tmux) and to ours in the emulator; the screen must be the same after every step.
Needs /tmp/me (mk.py, glyph.pkl: see test/mced)"""
import sys,random,time,re,os,subprocess,tempfile; sys.path.insert(0,'/tmp/me'); from mk import *
os.environ['LANG']='C.UTF-8'
def T(*a): return subprocess.run(['tmux','-L','cv%s'%seed]+list(a),capture_output=True,text=True).stdout
class Real:
    def __init__(s,data):
        s.d=tempfile.mkdtemp(dir='/tmp/me/ep'); open(s.d+'/t.txt','wb').write(data); os.makedirs(s.d+'/h/.config/mc')
        T('new-session','-d','-s','r','-x','80','-y','24','-c',s.d,'env HOME=%s/h TERM=xterm-256color MC_SKIN= mcview t.txt'%s.d); time.sleep(1); T('send-keys','-t','r','C-l'); time.sleep(.3)
    def k(s,keys):
        for k in keys:
            if k.startswith('='): T('send-keys','-t','r','-l',k[1:])
            else: T('send-keys','-t','r',k)
            time.sleep(.05)
    def scr(s):
        t=T('capture-pane','-t','r','-p').split('\n'); return [(x+' '*80)[:80] for x in (t+['']*24)[:24]]
W='alpha beta gamma delta (x) {y} [z] foo_1 bar+2 = "str" zz, end.'.split()
def data(R):
    L=[]
    for i in range(R.choice([3,12,45,150,150])):
        t=R.random(); L and L.__setitem__(-1,L[-1] and '..'+L[-1])
        if t<.12: L.append('')
        elif t<.2: L.append(' '*R.randrange(9)+'\t'*R.randrange(3)+R.choice(W)+' '*R.randrange(3))
        elif t<.33: L.append(' '.join(R.choice(W) for _ in range(R.randrange(14,60))))
        elif t<.36: L.append('x'*R.choice([79,80,81,160,161]))
        else: L.append(R.choice(['','','  ','\t','    '])+' '.join(R.choice(W) for _ in range(R.randrange(1,9))))
    b=('\n'.join(L)+R.choice(['','\n'])).encode()
    if R.random()<.25: b=b.replace(b'\n',b'\r\n')
    if R.random()<.2: b=b.replace(b'beta',b'b\x08be\x08et\x08ta\x08a').replace(b'delta',b'_\x08d_\x08e_\x08lta')
    if R.random()<.15: b=b[:300]+bytes(R.randrange(1,32) for _ in range(200)).replace(b'\x08',b'').replace(b'\x1b',b'').replace(b'\r',b'')+b[300:]
    return b
OPS={}
def op(n,w,f): OPS[n]=(w,f if callable(f) else lambda R:f)
for n,w,r,e in [('up',4,['Up'],['{UP}']),('down',8,['Down'],['{DOWN}']),('left',4,['Left'],['{LEFT}']),('right',5,['Right'],['{RIGHT}']),('sp',6,['=' ' '],[' ']),('b',4,['=b'],['b']),('d',4,['=d'],['d']),('u',3,['=u'],['u']),
 ('g',1,['=g'],['g']),('G',2,['=G'],['G']),('cr',3,['C-Right'],['{C-RIGHT}']),('cl',2,['C-Left'],['{C-LEFT}']),('ca',1,['C-a'],['{C-a}']),('f2',3,['F2'],['{F2}']),('f4',2,['F4'],['{F4}']),('f8',.7,['F8'],['{F8}']),('f9',1.5,['F9'],['{S-F1}']),
 ('n',4,['=n'],['n']),('N',2,['=N'],['N']),('rul',1,['M-r'],['{ESC}r']),('tab',1,['Tab'],['{TAB}']),('j',2,['=j'],['j']),('k',2,['=k'],['k'])]: op(n,w,(r,e))
def goto(R):
    k=R.randrange(4); v=R.choice([1,2,R.randrange(1,60),R.randrange(1,100),R.randrange(1,3000)]); s='%x'%v if 0 else str(v)
    dn=R.randrange(4)
    return ['F5','='+s]+['Tab']*1+['Down']*0+['Enter'],['{F5}',s+'\n']
def find(R): t=R.choice(['alpha','zz','a','(x','nothere','end','foo_1 bar','x','lt','STR']); c=R.choice('/?'); return ['='+c,'='+t,'Enter'],[c,t+'\n']
op('goto',3,goto); op('find',4,find)
def mark(R): d=str(R.randrange(3)); return ['='+d,'=m'],[d,'m']
def back(R): d=str(R.randrange(3)); return ['='+d,'=r'],[d,'r']
op('mark',1,mark); op('back',1,back)
def norm(L): L=list(L); L[0]=' '.join(L[0][47:].split()); return L
def same(a,b): return len(a)==len(b) and all(x==y or x=='?' or (x in '|' and y in '│|') for x,y in zip(a,b))
if __name__=='__main__':
    seed=int(sys.argv[1]); N=int(sys.argv[2]); only=sys.argv[3].split(',') if len(sys.argv)>3 else None
    R=random.Random(seed); D=data(R); nm=only or list(OPS); We=[OPS[n][0] for n in nm]
    if os.environ.get('HEX'): nm.remove('f4'); We=[OPS[n][0] for n in nm]
    e=M({'t.txt':D}); r=Real(D); e.e.type('mcview t.txt\n'); e.e.w(100); e.idle(); log=[]; bad=0
    if os.environ.get('HEX')=='1': r.k(['F4']); e.k('{F4}'); [e.e.speed(1) if 0 else 0]
    for i in range(N+1):
        if i:
            n=R.choices(nm,We)[0]
            if n in 'nN' and not any(x[:4]=='find' for x in log): n='down'
            if '0x' in e.scr()[0][40:] and n in('sp','b'): n='down'
            kr,ke=OPS[n][1](R); log.append(n+(':'+ke[-1].strip() if n in('find','goto','mark','back') else '')); r.k(kr)
            for x in ke: e.e.type(x,gap=5)
            e.idle(q0=3)
            if n in('find','n','N'):
                time.sleep(.15); y=any('Search done' in l for l in r.scr()); x=any('Search done' in l for l in e.scr())
                if x!=y: print('seed',seed,'step',i,'DONE differs ours',x,'real',y,log[-8:]); bad+=1
                if x: e.e.type('\n'); e.idle(q0=3)
                if y: r.k(['Enter'])
                time.sleep(.15); y=any('not found' in l for l in r.scr()); x=any('not found' in l for l in e.scr())
                if x!=y: print('seed',seed,'step',i,'FOUND differs ours',x,'real',y,log[-8:]); bad+=1
                if x: e.e.type('\n'); e.idle(q0=3)
                if y: r.k(['Enter'])
        for k in range(20):
            if k: e.e.w(4); time.sleep(.02)
            a=norm(e.scr()); b=norm(r.scr()); d=[j for j in range(23) if not same(a[j],b[j])]
            if not d: break
        if d:
            print('seed',seed,'step',i,log[-10:],'rows',d[:8],'size',len(D))
            for j in (range(23) if os.environ.get('ALL') else d[:4]): print('  ours|'+a[j]+'|\n  real|'+b[j]+'|')
            bad=9; break
    print('seed',seed,'OK' if not bad else 'BAD',i); r.k(['F10']); T('kill-server'); e.e.p.kill() if hasattr(e.e,'p') else None
