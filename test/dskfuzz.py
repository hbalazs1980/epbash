import random,subprocess as S,sys,os,shutil
r=random.Random(int(sys.argv[1])); i='t.img'
def sh(*a): return S.run(a,stdout=S.PIPE,stderr=S.STDOUT)
kb,opt=r.choice([(720,['-F','12','-s','2']),(1440,['-F','12','-s','1']),(360,['-F','12','-s','2']),(20000,['-F','16','-s','4']),(9000,['-F','16','-s','1']),(31000,['-F','16','-s','4']),(8000,['-F','12','-s','8'])])
if os.path.exists(i): os.remove(i)
S.run(['truncate','-s','%dK'%kb,i]); sh('mkfs.fat',*opt,i)
shutil.rmtree('w',1); os.mkdir('w'); dirs=['']
for k in range(r.randint(0,6)): d=r.choice(dirs)+'D%d/'%k; dirs.append(d); sh('mmd','-i',i,'::'+d.rstrip('/'))
fs=[]
for k in range(60):
    if fs and r.random()<.35: f=fs.pop(r.randrange(len(fs))); sh('mdel','-i',i,'::'+f); continue
    f=r.choice(dirs)+'F%d.%s'%(k,r.choice(['TXT','','A','BIN'])); f=f.rstrip('.')
    open('q','wb').write(r.randbytes(r.choice([0,1,511,512,513,2048,r.randint(0,30000),r.randint(0,60000)])))
    x=sh('mcopy','-i',i,'q','::'+f)
    if x.returncode==0: fs.append(f)
    elif k<4: print(f,x.stdout.decode()[:200])
shutil.rmtree('w'); os.mkdir('w'); sh('mcopy','-s','-n','-i',i,'::*','w')
shutil.rmtree('x',1); os.mkdir('x'); o=S.run(['/root/w/bash/hostbash','-c','unzip -q t.img -d x; unzip -t t.img | grep -vc OK'],stdout=S.PIPE,stderr=S.STDOUT,text=True)
for d,_,ff in os.walk('w',topdown=False):
    for f in ff+_: 
        if f!=f.lower(): os.rename(d+'/'+f,d+'/'+f.lower())
x=S.run(['diff','-r','x','w'],stdout=S.PIPE,text=True); print(sys.argv[1],kb,opt,len(fs),o.stdout.strip(),'DIFF' if x.stdout else 'same',x.stdout[:300])
