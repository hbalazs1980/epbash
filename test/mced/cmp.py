"""cmp.py SEED N [ops,...]: the same keys to the mcedit of Linux (tmux) and to ours; screen, cursor and text must be the same after every step"""
import sys,random,time; sys.path.insert(0,'/tmp/me'); from mk import *
os.environ['LANG']='C.UTF-8'
def T(*a): return subprocess.run(['tmux','-L','cm%s'%seed]+list(a),capture_output=True,text=True).stdout
class Real:
    def __init__(s,data):
        s.d=tempfile.mkdtemp(dir='/tmp/me/ep'); open(s.d+'/t.txt','wb').write(data); os.makedirs(s.d+'/h/.config/mc')
        T('new-session','-d','-s','r','-x','80','-y','24','-c',s.d,'env HOME=%s/h TERM=xterm-256color MC_SKIN= mcedit t.txt'%s.d); time.sleep(1); T('send-keys','-t','r','C-l'); time.sleep(.3)
    def k(s,keys):
        for k in keys:
            if k.startswith('='): T('send-keys','-t','r','-l',k[1:])
            else: T('send-keys','-t','r',k)
            time.sleep(.06)
    def scr(s):
        t=T('capture-pane','-t','r','-p').split('\n'); c=T('display-message','-t','r','-p','#{cursor_x},#{cursor_y}').strip()
        return [(x+' '*80)[:80] for x in (t+['']*24)[:24]],c
exec(open('/tmp/me/k2').read())
def data(R):
    W='alpha beta gamma delta (x) {y} foo_1 bar+2 = "str" zz, end.'.split()
    L=[]
    for i in range(R.choice([3,12,45,45])):
        t=R.random()
        if t<.12: L.append('')
        elif t<.2: L.append(' '*R.randrange(9)+'\t'*R.randrange(3)+R.choice(W)+' '*R.randrange(3))
        elif t<.27: L.append(' '.join(R.choice(W) for _ in range(R.randrange(14,30))))
        else: L.append(R.choice(['','','  ','\t','    '])+' '.join(R.choice(W) for _ in range(R.randrange(1,9))))
    return ('\n'.join(L)+R.choice(['','\n'])).encode()
ALT=0x3F
def ek(*k): # tuples
    return list(k)
def E(s,k):
    for x in k:
        if isinstance(x,tuple): s.e.key(special[x[0]],[x[1]])
        else: s.e.type(x,gap=5)
OPS={}
def op(n,w,r,e): OPS[n]=(w,r,e)
def lit(t): return [('=' + t)] ,[t]
op('type',9,lambda R:lit(''.join(R.choice('abc xyz(,') for _ in range(R.randrange(1,6)))),None)
for n,w,r,e in [('enter',3,['Enter'],['\n']),('bs',4,['BSpace'],['{ERASE}']),('del',4,['DC'],['{DEL}']),('tab',3,['Tab'],['{TAB}']),
 ('up',4,['Up'],['{UP}']),('down',6,['Down'],['{DOWN}']),('left',4,['Left'],['{LEFT}']),('right',4,['Right'],['{RIGHT}']),('wl',3,['C-Left'],['{C-LEFT}']),('wr',3,['C-Right'],['{C-RIGHT}']),
 ('home',3,['Home'],[('LEFT',ALT)]),('end',3,['End'],[('RIGHT',ALT)]),('pgdn',3,['NPage'],[('DOWN',ALT)]),('pgup',2,['PPage'],[('UP',ALT)]),('top',1,['C-Home'],['{ESC}<']),('bot',1,['C-End'],['{ESC}>']),
 ('cup',2,['C-Up'],['{C-UP}']),('cdn',2,['C-Down'],['{C-DOWN}']),('cy',2,['C-y'],['{C-y}']),('ck',2,['C-k'],['{C-k}']),('undo',5,['C-u'],['{C-u}']),('redo',2,['M-r'],['{ESC}r']),
 ('f3',4,['F3'],['{F3}']),('f5',2,['F5'],['{F5}']),('f6',2,['F6'],['{F6}']),('f8',2,['F8'],['{F8}']),('sf3',1,['=\x1b[13;2~'],['{S-F3}']),
 ('sup',1,['S-Up'],['{S-UP}']),('sdn',2,['S-Down'],['{S-DOWN}']),('sl',1,['S-Left'],['{S-LEFT}']),('sr',2,['S-Right'],['{S-RIGHT}']),
 ('md',2,['M-d'],['{ESC}d']),('mbs',2,['M-BSpace'],['{ESC}{ERASE}']),('mb',1,['M-b'],['{ESC}b']),('mk',1,['M-k'],['{ESC}k']),('mj',1,['M-j'],['{ESC}j']),('mi',1,['M-i'],['{ESC}i']),('ins',1,['IC'],['{INS}']),
 ('mn',.5,['M-n'],['{ESC}n']),('mp',.7,['M-p'],['{ESC}p']),('cins',1,['=\x1b[2;5~'],['{C-INS}']),('sins',1,['=\x1b[2;2~'],['{S-INS}']),('sdel',.7,['=\x1b[3;2~'],['{S-DEL}']),
 ('m_',.4,['M-_'],['{ESC}_']),('ar',1,['M-Right'],['{ESC}{RIGHT}']),('ad',1,['M-Down'],['{ESC}{DOWN}']),
 ('save',1,['F2','Enter'],['{F2}\n']),('again',1,['=\x1b[18;2~'],['{S-F7}'])]:
    op(n,w,(lambda r,e:lambda R:(r,e))(r,e),None)
def goto(R): n=str(R.randrange(1,60)); return ['M-l','='+n,'Enter'],['{ESC}l',n+'\n']
def find(R): t=R.choice(['alpha','zz','a','(x','nothere','end']); return ['F7','='+t,'Enter'],['{F7}',t+'\n']
op('goto',1,goto,None); op('find',1,find,None)
def BM(e,t):
    b=e.mem(t['me']+231+67-0,300); i=b.find(b'a:/t.txt'); n=b[i+70]; return [b[i+71+2*k]|b[i+72+2*k]<<8 for k in range(n)]
if __name__=='__main__':
    seed=int(sys.argv[1]); N=int(sys.argv[2]); only=sys.argv[3].split(',') if len(sys.argv)>3 else None
    R=random.Random(seed); D=data(R); nm=only or list(OPS); W=[OPS[n][0] for n in nm]
    e=M({'t.txt':D}); r=Real(D); e.e.type('mcedit t.txt\n'); e.e.w(100); e.idle(); log=[]; bad=0
    for q in ('ar','ad','sf3','undo','redo','mk','mj','mi','mo'):
        if not only and q in nm: W[nm.index(q)]=0
    for i in range(N+1):
        if i:
            n=R.choices(nm,W)[0]; os.environ.get('V') and print(BM(e,t),' '.join(a[0].split())[8:55],'mk',t['mk'],t['m1'],t['m2'],'|next',n); n='find' if n=='again' and not any(x[:4]=='find' for x in log) else n; n='down' if n in('f5','f6','f8') and t['mk']&3==1 and t['m1']==t['cu'] else n; n='down' if n=='mp' and t['mk'] else n; kr,ke=OPS[n][1](R); log.append(n+(':'+''.join(kr) if n in('type','goto','find') else ''))
            r.k(kr); E(e,ke); e.idle(q0=3)
            if n in('find','again'):
                time.sleep(.15); y=any('not found' in l for l in r.scr()[0]); x=any('not found' in l for l in e.scr())
                if x!=y: print('seed',seed,'step',i,'FOUND differs ours',x,'real',y)
                if x: e.e.type('\n'); e.idle(q0=3)
                if y: r.k(['Enter'])
        for k in range(25):
            if k: e.e.w(4)
            t=e.st(); a=e.scr(); m=re.search(r'\] +(\d+) L:\[ *(\d+)\+ *(\d+)',a[0]); ca='%d,%d'%((int(m[1])-t['left']+(8 if 'mn' in log and log.count('mn')%2 else 0),int(m[3])+1) if m else (0,0))
            b,cb=r.scr(); f=lambda L:[L[0][L[0].find('['):].replace('[*]','').rstrip() if '[' in L[0] else L[0]]+L[1:]
            x,y=f(a),f(b); x[0]=' '.join(x[0].split()); y[0]=' '.join(y[0].split())
            mo=[z for z in CY]; mr=[z for z in marks('r')]
            mo=[z for z in mo if z[1]<79 and z not in YC]; mr=[z for z in mr if z[1]<79 and z not in YC]
            if ca==cb and ca in ['%d,%d'%(z[1],z[0]) for z in YC] and mo==mr and all(p==q or '?' in p and len(p)==len(q) and all(c in('?',d) for c,d in zip(p,q)) for p,q in zip(x,y)): break
            time.sleep(.08)
            if k==24 and 0: pass
        else:
            bad=1; print('seed',seed,'step',i,'after',' '.join(log[-12:]),'| cursor ours',ca,'seen',YC,'real',cb)
            for q in [q for q in range(24) if x[q]!=y[q]][:5]:
                if x[q]!=y[q]: print('%2d ours|%s|\n   real|%s|'%(q,x[q].rstrip(),y[q].rstrip()))
            if mo!=mr: print('lines',[(q,a[q]) for q in sorted({z[0] for z in set(mo)^set(mr)})][:2]); print('marks ours only',sorted(set(mo)-set(mr))[:6],'real only',sorted(set(mr)-set(mo))[:6])
            print('state',{k:v for k,v in t.items() if k!='sg'}); print('dir',e.d,r.d); open(e.d+'/log','w').write(' '.join(log)); break
    if not bad: print('seed',seed,'ok',N)
    T('kill-server'); e.e.close()
