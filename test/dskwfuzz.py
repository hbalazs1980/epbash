"""random dsk add / rm / mkdir on images: compared with a model, checked by fsck.fat and mtools. dskwfuzz.py seed ..."""
import random,subprocess as S,sys,os,shutil,tempfile
B=os.path.abspath(os.path.dirname(__file__)+'/../hostbash')
def run(seed):
    r=random.Random(seed); w=tempfile.mkdtemp(); os.chdir(w); i='t.img'
    def sh(*a): return S.run(a,stdout=S.PIPE,stderr=S.STDOUT,text=True)
    def ep(*a): return sh(B,'-c',' '.join(a))
    kind=r.randrange(7)
    if kind<3: ep('dsk new t.img',['360','720','1440'][kind])
    else:
        kb,opt=[(20000,['-F','16','-s','4']),(5000,['-F','16','-s','1']),(8000,['-F','12','-s','8']),(720,['-F','12','-s','2'])][kind-3]
        S.run(['truncate','-s','%dK'%kb,i]); sh('mkfs.fat',*opt,i)
    model={}; dirs=['']; log=[]
    def pre(d): return [k for k in model if k.startswith(d+'/')]
    for k in range(45):
        x=r.random(); d=r.choice(dirs); n='f%d.%s'%(r.randrange(25),r.choice(['txt','a','bin']))
        if x<.6:
            data=r.randbytes(r.choice([0,1,511,512,513,1024,r.randint(0,20000),r.randint(0,200000)])); open(n,'wb').write(data)
            o=ep('dsk add',*(['-d',d] if d else []),i,n); p=(d+'/' if d else '')+n; os.remove(n)
            if 'full' in o.stdout: model.pop(p,None) if p in model and sh('mdir','-i',i,'::'+p).returncode else None
            elif o.returncode or 'dsk' in o.stdout: print(seed,'add',p,o.stdout); return 1
            else: model[p]=data
        elif x<.75 and len(dirs)<12:
            p=(d+'/' if d else '')+'d%d'%r.randrange(30)
            if p in dirs or p.count('/')>4: continue
            o=ep('dsk mkdir',i,p)
            if 'full' in o.stdout: continue
            if o.returncode: print(seed,'mkdir',p,o.stdout); return 1
            dirs.append(p)
        elif x<.95 and model:
            p=r.choice(list(model)); o=ep('dsk rm',i,p)
            if o.returncode: print(seed,'rm',p,o.stdout); return 1
            del model[p]
        elif len(dirs)>1 and r.random()<.5:
            p=r.choice(dirs[1:]); o=ep('dsk rm',i,p)
            if o.returncode: print(seed,'rm',p,o.stdout); return 1
            for q in pre(p): del model[q]
            dirs=[q for q in dirs if q!=p and not q.startswith(p+'/')]
    f=sh('fsck.fat','-n',i)
    if f.returncode: print(seed,'FSCK',kind,f.stdout); return 1
    os.mkdir('o'); sh('mcopy','-s','-n','-i',i,'::*','o'); got={}
    for d,dd,ff in os.walk('o'):
        for q in ff: got[os.path.relpath(d+'/'+q,'o').lower()]=open(d+'/'+q,'rb').read()
    os.mkdir('u'); u=ep('unzip -qo t.img -d u')
    for d,dd,ff in os.walk('u'):
        for q in ff:
            if got.get(os.path.relpath(d+'/'+q,'u'))!=open(d+'/'+q,'rb').read(): print(seed,'unzip',q); return 1
    if got!=model: print(seed,'DIFF',kind,set(got)^set(model),[k for k in got if got[k]!=model.get(k)]); return 1
    os.chdir('/'); shutil.rmtree(w); return 0
bad=sum(run(int(s)) for s in sys.argv[1:]); print('bad',bad)
