import subprocess,random,os,fnmatch
r=random.Random(5); H='/root/w/bash/hostbash'
print(subprocess.run([H,'-c','locate -u'],stdout=-1,text=True).stdout)
al=[]
for d,s,f in os.walk('.'): al+=[(d+'/'+x,x) for x in s+f if x!='locate.db']
bad=0
for k in range(400):
    p=''.join(r.choice('abcxyz') for _ in range(r.randint(1,3)))
    m=r.random()
    if m<.3: p+=r.choice(['*','?','*.com','*'+r.choice('abc')])
    elif m<.5: p='*'+p+'.txt'
    elif m<.7: p=r.choice('abcdefg')+str(r.randint(0,9))+'/'+p
    elif m<.8: p='*/'+p+'*'
    w=any(c in p for c in '*?'); full='/' in p
    e=sorted(a+('/' if os.path.isdir(a) else '') for a,n in al if (fnmatch.fnmatchcase(a if full else n,p) if w else p in (a if full else n)))
    g=sorted(subprocess.run([H,'-c','locate "$2"','x',p],stdout=-1,text=True).stdout.split('\n')[:-1])
    g=[x for x in g if 'locate.db' not in x]
    if g!=e: bad+=1; print(p,len(e),len(g),sorted(set(e)^set(g))[:3]) if bad<9 else 0
print('bad',bad,len(al))
