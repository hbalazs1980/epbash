"""mcdiff: random texts, random keys; the files it saves against a model made with the output of diff. vdfuzz.py seed ..."""
import random,subprocess as S,sys,os,shutil,tempfile,re
os.environ['MCDIFF']='1'      # (without it mcdiff is diff on the host)
B=os.path.abspath(os.path.dirname(__file__)+'/../hostbash')
def run(seed):
    r=random.Random(seed); w=tempfile.mkdtemp(); os.chdir(w)
    W=['alma','korte','szilva','','  x = 1','for i in 1 2 3','\tdone','arvizturo '*3,'z'*600]
    a=[r.choice(W[:r.choice([3,9])])+(str(r.randrange(9)) if r.random()<.5 else '') for _ in range(r.randrange(1,r.choice([5,60,700])))]; b=list(a)
    for _ in range(r.randrange(1,12)):
        i=r.randrange(len(b)+1); k=r.random()
        if k<.4: b[i:i]=[r.choice(W)+'+'+str(r.randrange(99)) for _ in range(r.randrange(1,5))]
        elif k<.7: del b[i:i+r.randrange(1,5)]
        elif i<len(b): b[i]=b[i][:3]+'~'+b[i][4:]
    ea,eb=r.choice(['\n','\n','\r\n']),r.choice(['\n','\n','\r\n'])
    if not a or not b or not a[0] and len(a)<2: ea=eb='\n'
    la,lb=(r.random()<.8),(r.random()<.8)
    def wr(f,x,e,l): 
        s=e.join(x)+(e if l and x else ''); open(f,'wb').write(s.encode()); return s
    sa,sb=wr('a.txt',a,ea,la),wr('b.txt',b,eb,lb)
    cr=lambda s: '\r\n' in s.split('\n',1)[0]+'\n' and '\n' in s
    ca,cb=cr(sa),cr(sb); conv=ca!=cb and sa and sb
    if conv: open('b2','wb').write((sb.replace('\r\n','\n') if cb else sb.replace('\n','\r\n')).encode())
    d=S.run([B,'-c','diff a.txt '+('b2' if conv else 'b.txt')],stdout=S.PIPE,stderr=S.STDOUT).stdout.decode('latin1')
    if d.count('newline at end') and conv and la==lb: pass
    H=[]
    for l in d.splitlines():
        m=re.match(r'^(\d+)(?:,(\d+))?([acd])(\d+)(?:,(\d+))?$',l)
        if m:
            x,x2,op,y,y2=int(m[1]),int(m[2] or m[1]),m[3],int(m[4]),int(m[5] or m[4])
            H.append((x-1 if op!='a' else x,x2-x+1 if op!='a' else 0,y-1 if op!='d' else y,y2-y+1 if op!='d' else 0))
    LA,LB=sa.splitlines(True),sb.splitlines(True); st=[0]*len(H); cur=0; keys=b''; nx=lambda c:min(c+1,len(H)-1)
    for _ in range(r.randrange(1,30)):
        if not H: break
        k=r.choice('<<>>nnpup][U'+'?')
        if k=='?' : 
            if r.random()<.5: continue
            k='n'
        keys+=k.encode()
        if k in '<>': st[cur]=1 if k=='<' else 2; cur=nx(cur)
        elif k=='n': cur=nx(cur)
        elif k=='p': cur=max(cur-1,0)
        elif k=='u': st[cur]=0
        elif k=='U': st=[0]*len(H)
        else: st=[x or (2 if k==']' else 1) for x in st]
    fin=r.choice([b's',b'qy',b'qn',b'\x1b\r'])
    keys+=fin; keys+=b'q'*3+b'n'*3+b'\x1b'*3
    o=S.run([B,'-c','mcdiff a.txt b.txt'],input=keys,stdout=S.PIPE,stderr=S.STDOUT,timeout=20)
    if o.stdout and b'same' not in o.stdout: print(seed,o.stdout[:900].decode('latin1')); return 1
    def model(side):
        F,G=(LA,LB) if side==0 else (LB,LA); fc=(ca,cb)[side]; out=[]; l=0
        def add(x):
            for y in x:
                if out and not out[-1].endswith('\n'): out[-1]+='\r\n' if fc else '\n'
                out.append(y)
        def cv(x): return [ (y.replace('\r','').replace('\n','\r\n') if fc else y.replace('\r','')) for y in x] if conv else x
        for h,s in zip(H,st):
            p,n,q,m=h if side==0 else (h[2],h[3],h[0],h[1])
            add(F[l:p]); add(cv(G[q:q+m]) if s==side+1 else F[p:p+n]); l=p+n
        add(F[l:]); return ''.join(out)
    ga,gb=open('a.txt','rb').read().decode(),open('b.txt','rb').read().decode()
    if fin==b'qn': wa,wb=sa,sb
    else: wa=model(0) if 1 in st else sa; wb=model(1) if 2 in st else sb
    if ga!=wa or gb!=wb or os.path.exists('mcdiff0.tmp') or os.path.exists('mcdiff1.tmp'):
        print(seed,'DIFF',ga==wa,gb==wb,st,H,keys); shutil.copytree(w,'/tmp/vdbad',dirs_exist_ok=True); return 1
    os.chdir('/'); shutil.rmtree(w); return 0
print('bad',sum(run(int(s)) for s in sys.argv[1:]))
