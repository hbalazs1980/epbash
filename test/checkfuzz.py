"""check: images made by mkfs.fat and mtools, good ones and ones damaged in known ways; the copies and the sizes of a directory against Python. checkfuzz.py seed ..."""
import random,subprocess as S,sys,os,shutil,tempfile,struct,re,collections
B=os.path.abspath(os.path.dirname(__file__)+'/../hostbash')
def sh(*a): return S.run(a,stdout=S.PIPE,stderr=S.STDOUT,text=True)
def ck(*a): return sh(B,'-c','check '+' '.join(a))
class Fat:
    def __init__(s,f):
        s.f=f; b=s.b=bytearray(open(f,'rb').read()); g=lambda o:struct.unpack_from('<H',b,o)[0]
        s.spc=b[13]; s.res=g(14); s.nf=b[16]; s.ents=g(17); s.spf=g(22); tot=g(19) or struct.unpack_from('<I',b,32)[0]
        s.root=s.res+s.nf*s.spf; s.data=s.root+(s.ents+15)//16; s.n=(tot-s.data)//s.spc; s.f16=s.n>=4085 or b[54:59]==b'FAT16'; s.max=s.n+2
    def get(s,c):
        o=s.res*512
        if s.f16: return struct.unpack_from('<H',s.b,o+2*c)[0]
        v=struct.unpack_from('<H',s.b,o+c*3//2)[0]; return v>>4 if c&1 else v&0xFFF
    def put(s,c,v,both=True):
        for k in range(s.nf if both else 1):
            o=(s.res+k*s.spf)*512
            if s.f16: struct.pack_into('<H',s.b,o+2*c,v&0xFFFF)
            else:
                p=o+c*3//2; w=struct.unpack_from('<H',s.b,p)[0]; w=(w&0xF)|(v&0xFFF)<<4 if c&1 else (w&0xF000)|v&0xFFF; struct.pack_into('<H',s.b,p,w)
    def eof(s): return 0xFFFF
    def chain(s,c):
        r=[]
        while 2<=c<s.max: r.append(c); c=s.get(c)
        return r
    def files(s):                       # path, offset of the entry
        def rd(o,n,p):
            for i in range(o,o+n,32):
                e=s.b[i:i+32]
                if not e[0]: return
                if e[0] in (0xE5,46) or e[11]&8: continue
                nm=e[:8].decode('latin1').strip()+('.'+e[8:11].decode('latin1').strip() if e[8]!=32 else ''); q=p+'/'+nm.lower(); c=struct.unpack_from('<H',e,26)[0]
                yield q,i,bool(e[11]&16),c,struct.unpack_from('<I',e,28)[0]
                if e[11]&16:
                    for x in s.chain(c): yield from rd((s.data+(x-2)*s.spc)*512,s.spc*512,q)
        return list(rd(s.root*512,s.ents*32,''))
    def save(s): open(s.f,'wb').write(s.b)
def tree(r,base,n):
    ds=[base]; model={}
    for i in range(n):
        if r.random()<.15 and len(ds)<14:
            d=r.choice(ds)+'/d%d'%i
            if d.count('/')-base.count('/')<6: os.mkdir(d); ds.append(d); continue
        p=r.choice(ds)+'/f%d.%s'%(i,r.choice(['txt','com','bas','a','']))
        p=p.rstrip('.')
        if model and r.random()<.3: data=model[r.choice(list(model))]; data=data if r.random()<.7 or not data else data[:-1]+bytes([data[-1]^1])
        else: data=r.randbytes(r.choice([0,1,512,513,2048,r.randint(0,30000),r.choice([3000,9000]),r.randint(0,90000)]))
        open(p,'wb').write(data); model[p]=data
    return model
def run(seed):
    r=random.Random(seed); w=tempfile.mkdtemp(); os.chdir(w); i='t.img'; os.mkdir('t'); model=tree(r,'t',r.randrange(5,70))
    def bad(*a): print(seed,*a); return 1
    # ---- copies and sizes
    o=ck('-d','t').stdout; g=collections.defaultdict(list)
    for p,d in model.items():
        if d: g[d].append(p)
    want={frozenset(v) for v in g.values() if len(v)>1}; got=set(); cur=[]
    for l in o.splitlines():
        m=re.match(r'^ *(\d+) KB  (.*)',l); q=re.match(r'^ {13}(\S.*)',l)
        if m: cur=[m[2]]
        elif q: cur.append(q[1]); 
        else:
            continue
        if q: got.discard(frozenset(cur[:-1])); got.add(frozenset(cur))
    got={frozenset(os.path.relpath(x,w) for x in v) for v in got}
    if want!=got: return bad('COPIES',want^got,o)
    waste=sum(len(d)*(len(v)-1) for d,v in g.items())
    if want and 'Without the copies %d KB'%((waste+1023)//1024) not in o: return bad('WASTE',waste,o)
    o=ck('-s','t').stdout; big=sorted((len(d) for d in model.values() if d),reverse=True)[:10]
    m=re.search(r'The biggest files:\n((?: .*\n)*)',o); l=[int(x.split()[0]) for x in m[1].splitlines()] if m else []
    if l!=[(x+1023)//1024 for x in big]: return bad('BIG',l,big,o)
    if '%d files'%len(model) not in o or ' %d KB'%((sum(map(len,model.values()))+1023)//1024) not in o.splitlines()[-1]: return bad('SUM',o)
    dz=collections.Counter()
    for p,d in model.items():
        q=os.path.dirname(p)
        while q!='t': dz[q]+=len(d); q=os.path.dirname(q)
    m=re.search(r'The biggest directories:\n((?: .*\n)*)',o); l=[int(x.split()[0]) for x in m[1].splitlines()] if m else []
    if l!=[(x+1023)//1024 for x in sorted((x for x in dz.values() if x),reverse=True)[:10]]: return bad('DIRS',l,dz,o)
    # ---- disks
    kb,opt=r.choice([(20000,['-F','16','-s','4']),(5000,['-F','16','-s','1']),(32000,['-F','16','-s','1']),(8000,['-F','12','-s','8']),(720,['-F','12','-s','2']),(1440,['-F','12','-s','1','-r','224']),(32000,['-F','16','-s','4']),(32448,['-F','12','-s','16','-a'])])
    S.run(['truncate','-s','%dK'%kb,i]); sh('mkfs.fat',*opt,i); 
    for x in sorted(os.listdir('t')): sh('mcopy','-s','-i',i,'t/'+x,'::')
    o=ck('-f',i)
    if o.returncode or 'no damage' not in o.stdout: return bad('GOOD',o.stdout)
    clean=open(i,'rb').read()
    for k in range(12):
        open(i,'wb').write(clean); f=Fat(i); fl=f.files(); fs=[x for x in fl if not x[2] and x[4]]; ex=[]
        if not fs: break
        x=r.choice(fs); c=f.chain(x[3]); kind=r.randrange(9); cb=f.spc*512
        if kind==0 and len(c)>1:        # the chain is cut
            n=r.randrange(1,len(c)); f.put(c[n-1],0xFFFF); ex=[x[0]+': only','belongs to no file']
        elif kind==1: f.put(r.choice(c),0); ex=[x[0]+': the file is broken'] 
        elif kind==2:                   # cross-linked
            y=r.choice(fs)
            if y[0]==x[0]: continue
            f.put(c[-1],f.chain(y[3])[0]); f.save(); ex=['another file uses the same clusters']
        elif kind==3: f.put(c[-1],c[0]); ex=[x[0]+': another file uses the same clusters, or its chain runs in a circle']
        elif kind==4: struct.pack_into('<H',f.b,x[1]+26,f.max+r.randrange(0,50) if f.max<65000 else 65535); ex=[x[0]+': its data begin outside']
        elif kind==5: struct.pack_into('<I',f.b,x[1]+28,len(c)*cb+1); ex=[x[0]+': only']
        elif kind==6 and len(c)>1: struct.pack_into('<I',f.b,x[1]+28,(len(c)-1)*cb-r.randrange(0,cb-1)); ex=[x[0]+':','more are taken'] 
        elif kind==7: f.put(r.randrange(2,f.max),0x123,False); ex=['two copies of the FAT are different'] 
        elif kind==8:
            fr=[c for c in range(2,min(f.max,60000)) if not f.get(c)]; q=r.sample(fr,min(len(fr),r.randrange(1,30)))
            for c in q: f.put(c,0xFFFF)
            ex=[' %d KB belongs to no file'%((len(q)*cb+1023)//1024)]
        else: continue
        f.save(); o=ck('-f',i).stdout
        for e in ex:
            if e not in o: return bad('DAMAGE',kind,e,o)
        if kind!=8 and 'nothing was changed' not in o: return bad('NODMG',kind,o)
        if open(i,'rb').read()!=bytes(f.b): return bad('WRITTEN')
    for k in range(12):                 # random bytes in the system area: it must not crash or hang
        b=bytearray(clean); f=Fat(i)
        for _ in range(r.randrange(1,40)): b[r.randrange(0 if r.random()<.2 else 512,(f.data+40)*512)]=r.randrange(256)
        open(i,'wb').write(b)
        try: o=S.run([B,'-c','check -f t.img'],stdout=S.PIPE,stderr=S.STDOUT,timeout=20)
        except S.TimeoutExpired: shutil.copy(i,'/tmp/hang.img'); return bad('HANG')
        if b'runtime error' in o.stdout or b'Sanitizer' in o.stdout: shutil.copy(i,'/tmp/crash.img'); return bad('CRASH',o.stdout.decode('latin1')[:900])
    os.chdir('/'); shutil.rmtree(w); return 0
print('bad',sum(run(int(s)) for s in sys.argv[1:]))
