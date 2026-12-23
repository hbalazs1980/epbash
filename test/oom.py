import subprocess,os,sys,shutil,random
from concurrent.futures import ThreadPoolExecutor
a,b=int(sys.argv[1]),int(sys.argv[2]); STEP=int(sys.argv[3]) if len(sys.argv)>3 else 3
C=[l.rstrip('\n') for l in open(os.environ.get('CMDS','/tmp/lk/cmds')) if l.strip()]
bad={}
def one(k):
    c=C[k]; d='/tmp/lk/v%d_%d'%(os.getpid(),k); n=1+k%STEP; out=[]
    while n<1500:
        shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/d/e')
        open(d+'/f','w').write('a b 1\nb a 2\nabc x 3\n'*3); open(d+'/d/g','w').write('x\n'); open(d+'/s.sh','w').write('y=1; echo $1\nfor i in 1 2; do echo $i; done\n'); [shutil.copy('/tmp/lk/'+a,d+'/'+b) for a,b in (('z.zip','z.zip'),('d12.dsk','i.dsk'),('t1.bas','b.bas'))]
        open(d+'/t.sh','w').write('v=1\n%s\n%s\n%s\necho E1\nx=$(echo abc | cat); echo "$x${v}"\nseq 20 | sort -n | tail -1\nq() { local z=5; echo E$z; }\nq\n'%(c,c,c))
        try: r=subprocess.run(['/tmp/lk/hf','t.sh'],cwd=d,capture_output=True,text=True,errors='replace',timeout=20,stdin=subprocess.DEVNULL,env=dict(os.environ,FAILAT=str(n)))
        except subprocess.TimeoutExpired: out.append((n,'TIMEOUT',c)); break
        if 'LeakSan' in r.stderr: pass
        elif r.returncode<0 or 'ERROR:' in r.stderr or 'runtime error' in r.stderr or 'HEAPBAD' in r.stderr or 'DOUBLEFREE' in r.stderr:
            fr=[l.strip()[:110] for l in r.stderr.splitlines() if 'ERROR' in l or 'BAD' in l or 'runtime' in l or 'DOUBLE' in l or l.strip().startswith(('#0','#1','#2','#3','#4'))][:7]
            out.append((n,'CRASH',c,fr)); 
            if len(out)>1: break
        elif 'E5' not in r.stdout and 'q: command not' not in r.stdout+r.stderr and '\n20\n' not in r.stdout and 'exit' not in c and '?no' not in c and 'eval' not in c and '"abc' not in c and '$(ls' not in c and '=(a b;' not in c and 'exec ' not in c: out.append((n,'NOEND',c,r.stdout[-60:],r.stderr[-100:])); 
        if 'out of memory' not in r.stderr+r.stdout: break
        if len(out)>3: break
        n+=STEP
    shutil.rmtree(d,ignore_errors=True)
    return out
with ThreadPoolExecutor(4) as p:
    seen=set()
    for o in p.map(one,range(a,min(b,len(C)))):
        for x in o:
            key=(x[1],str(x[3:])[:200])
            if key in seen: continue
            seen.add(key); print(*x)
