# random comparison of the tools with GNU: grep, sed, tr, cmp, sort, head, tail, wc, xxd-less
import random,subprocess,sys,os,tempfile
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/hostbash'; r=random.Random(int(sys.argv[1])); N=int(sys.argv[2]); d=tempfile.mkdtemp(); os.environ['LC_ALL']='C'
def atom(e,dep=0):
    c=r.random()
    if c<.5: return r.choice('abcxy')
    if c<.6: return '.'
    if c<.75: return r.choice(['[abc]','[^ab]','[a-c]','[[:alpha:]]','[[:digit:]]','[x-z1]'])
    if c<.9 and dep<2: return ('(' if e else r'\(')+pat(e,dep+1)+(')' if e else r'\)')
    return r.choice(['1','ab','ba',' '])
def pat(e,dep=0):
    def seq():
        s=''
        for _ in range(r.randrange(1,4)):
            s+=atom(e,dep)
            c=r.random()
            if c<.15: s+='*'
            elif c<.22: s+='+' if e else r'\+'
            elif c<.3: s+='?' if e else r'\?'
        return s
    s=seq()
    if r.random()<.2: s+=('|' if e else r'\|')+seq()
    if dep==0 and r.random()<.12: s='^'+s
    if dep==0 and r.random()<.12: s+='$'
    return s
bad=0
for i in range(N):
    L=[''.join(r.choice('abcxyABC 1290.,-\t') for _ in range(r.choice([0,1,5,12,30,30,300]))) for _ in range(r.randrange(0,60))]
    nl='\n' if r.random()<.8 else ''
    open(d+'/f','w').write('\n'.join(L)+(nl if L else '')); M=L[:]
    if M and r.random()<.6: k=r.randrange(len(M)); M[k]+=r.choice(['a','',' ']); 
    open(d+'/g','w').write('\n'.join(M)+(nl if M else ''))
    open(d+'/n','w').write(''.join('%s %s %s\n'%(r.choice(['a','b','',' c']),r.choice(['','-','0','00'])+str(r.randrange(200))+r.choice(['','.5','.25']),r.choice('xyzXY')) for _ in range(r.randrange(1,60))))
    e=r.random()<.5; p=pat(e); E='-E ' if e else ''; f=r.choice(['','-i ','-v ','-c ','-n ','-o ','-w ','-x '])
    rep=r.choice(['X','<&>','',r'[\1]' if '(' in p else 'Q'])
    s1,s2=r.choice([('a-c','A-C'),('abc','x'),('[:digit:]','#'),('ab','xy'),(' ','\\n')]); 
    C=["grep %s%s'%s' f"%(E,f,p),"sed %s's/%s/%s/%s' f"%(E,p,rep,r.choice(['','g','2'])),"tr %s '%s' '%s' < f"%(r.choice(['','-s','-c','-cs']),s1,s2),"tr %s '%s' < f"%(r.choice(['-d','-cd','-s','-cs']),s1),
       "cmp f g","cmp f n","wc f","wc -l < f; wc -w f; wc -c f",'head -n %d f'%r.randrange(0,30),'head -c %d f'%r.randrange(0,700),'tail -n %d f'%r.randrange(0,70),'tail -c %d f'%r.randrange(0,900),'cat f | tail -n 3','tail -n +%d f'%r.randrange(1,9),
       'sort %s f'%r.choice(['','-r','-u','-f','-n','-rn']),'sort %s n'%r.choice(['-k2','-n -k2','-k2n','-k2nr','-n -k2 -s','-k3','-k3 -r','-k3,3 -k2n','-t " " -k2','-u -k3','-k2b','-k3f','-s -k3f']),'xxd f']
    for c in C:
        a,b=[subprocess.run([sh,'-c',c],cwd=d,capture_output=True,timeout=60) for sh in ('/tmp/t3/repo/hostbash',H)]
        if 'xxd' in c and a.returncode==127: continue
        if a.stdout!=b.stdout or (a.returncode!=b.returncode):
            pass
            bad+=1; print('SEED',sys.argv[1],i,repr(c),a.returncode,b.returncode,a.stdout[:150],b.stdout[:150],b.stderr[:80]); 
            if bad<9: os.system('cp %s/f /tmp/sp/bad%d.f; cp %s/n /tmp/sp/bad%d.n'%(d,bad,d,bad))
print(N,'bad',bad)
