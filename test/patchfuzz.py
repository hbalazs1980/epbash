"""patchfuzz.py HOSTBASH SEED N: random files, changes, formats and options: our patch and GNU patch must give the same file, rejects (as a yes or no) and status"""
import sys,random,subprocess,os,tempfile,shutil,difflib
hb,seed,N=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); bad=0; stat={}
def edit(R,L,k):
    L=list(L)
    for _ in range(k):
        i=R.randrange(len(L)+1); c=R.random()
        if c<.35: L[i:i]=[R.choice(W)+str(R.randrange(9)) for _ in range(R.randrange(1,4))]
        elif c<.65: del L[i:i+R.randrange(1,4)]
        elif i<len(L): L[i]=L[i]+'x'
    return L
W=['a','b','cc','','  x','end','}','{']
for q in range(N):
    R=random.Random(seed*100000+q); d=tempfile.mkdtemp(dir='/tmp/pt/w')
    A=[R.choice(W)+(str(R.randrange(30)) if R.random()<.7 else '') for _ in range(R.choice([0,1,3,10,40,40,120]))]
    B=edit(R,A,R.choice([1,1,2,5])); C=edit(R,A,R.choice([0,0,1,2,4])) if R.random()<.7 else B
    nl=lambda L:('\n'.join(L)+('\n' if L and R.random()<.85 else '')).encode()
    a,b=nl(A),nl(B); c=a if C==A and R.random()<.8 else nl(C)
    rev=R.random()<.25
    if rev and R.random()<.8: c=b
    open(d+'/a.txt','wb').write(a); open(d+'/b.txt','wb').write(b)
    fm=R.choice(['-u','-u','-u','-c','','-U1','-U0','-C1']); p=subprocess.run(['diff']+([fm] if fm else [])+['a.txt','b.txt'],cwd=d,capture_output=True).stdout
    old=b if rev else a
    if not p or not c or (old and old[-1:]!=c[-1:]): shutil.rmtree(d); continue         # (we do not mind a missing LF at the end)
    open(d+'/c.txt','wb').write(c); open(d+'/p','wb').write(p); o=(['-R'] if rev else [])+(['-F%d'%R.randrange(4)] if R.random()<.2 else [])
    r={}
    for k in 'go':
        os.mkdir(d+'/'+k); open(d+'/'+k+'/f.txt','wb').write(c)
        cmd=['patch','-N','--posix' if 0 else '-s']+o+['f.txt','../p'] if k=='g' else [hb,'-c','patch -N %s f.txt ../p'%' '.join(o)]
        x=subprocess.run(cmd,cwd=d+'/'+k,capture_output=True,timeout=20); f=d+'/'+k+'/f.txt'
        r[k]=(x.returncode,open(f,'rb').read() if os.path.exists(f) else None,any(n.endswith('.rej') for n in os.listdir(d+'/'+k))); 
        if b'Sanit' in x.stderr or b'runtime' in x.stderr: print('ASAN',d)
        r[k+'t']=(x.stdout+x.stderr).decode('latin1')
    g,o_=r['g'],r['o']
    if g[1] in (None,b'') and o_[1] in (None,b''): g=(g[0],None,g[2]); o_=(o_[0],None,o_[2])
    stat[g[0]]=stat.get(g[0],0)+1
    if g!=o_: bad+=1; print('DIFF',d,fm,o,g[0],o_[0],'file' if g[1]!=o_[1] else '','rej' if g[2]!=o_[2] else '')
    else: shutil.rmtree(d)
print('patch: %d cases, %d differ, status %s'%(N,bad,stat))
