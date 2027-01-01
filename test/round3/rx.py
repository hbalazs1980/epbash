import random,subprocess,sys,os,tempfile
r=random.Random(int(sys.argv[1])); N=int(sys.argv[2]); A,B='/root/w/bash/hostbash','/tmp/r3/src1/hostbash'
d=tempfile.mkdtemp(); os.chdir(d)
def atom(k):
    x=r.random()
    if k and x<.45: return '('+alt(k-1)+')'
    return r.choice(['a','b','c','.','[ab]','[^a]','a','b'])
def seq(k):
    s=''
    for _ in range(r.randint(1,4)): s+=atom(k)+r.choice(['','','','*','+','?','{2}','{1,2}','{2,}','{0,3}','*'])
    return s
def alt(k): return '|'.join(seq(k) for _ in range(r.choice([1,1,2,3])))
bad=0
pats=[]; 
for i in range(N):
    p=alt(2)
    if r.random()<.3:p='^'+p
    if r.random()<.5:p=p+'$'
    pats.append(p)
L=[''.join(r.choice('abc') for _ in range(r.randint(0,14))) for _ in range(40)]
open('t','w').write('\n'.join(L)+'\n')
# 40 patterns per script
for j in range(0,N,40):
    s=''.join("echo '#%d'; grep -nE '%s' t; grep -oE '%s' t | tail -n 30; sed -E 's/%s/<\\1&>/' t | tail -n 12\n"%(i,p,p,'()'+p) for i,p in enumerate(pats[j:j+40],j))
    open('s.sh','w').write(s)
    a=subprocess.run([A,'s.sh'],capture_output=True); b=subprocess.run([B,'s.sh'],capture_output=True)
    if a.stderr[:3]==b'===' or b'ERROR' in a.stderr+b.stderr: print('ASAN',(a.stderr+b.stderr)[:1500].decode()); bad+=1
    if a.stdout!=b.stdout: 
        bad+=1; x=a.stdout.split(b'#'); y=b.stdout.split(b'#')
        for u,v in zip(x,y):
            if u!=v: print('MEMO',pats[int(u.split(b'\n')[0])],u[:200],v[:200]); break
    for i,p in enumerate(pats[j:j+40],j):
        g=subprocess.run(['grep','-nE',p,'t'],capture_output=True,env={'LC_ALL':'C'}).stdout
        o=a.stdout.split(b'#%d\n'%i)[1] if b'#%d\n'%i in a.stdout else b'?'
        if not o.startswith(g): bad+=1; print('GNU',p,g[:120],o[:120])
print('bad',bad,d)
