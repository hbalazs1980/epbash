import subprocess,os,sys,shutil
from concurrent.futures import ThreadPoolExecutor
C=[l.rstrip('\n') for l in open(os.environ.get('CMDS','/tmp/lk/cmds')) if l.strip()]
def one(k):
    c=C[k]; d='/tmp/lk/w%d_%d'%(os.getpid(),k); shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/d/e')
    open(d+'/f','w').write('a b 1\nb a 2\nabc x 3\n'*20); open(d+'/d/g','w').write('x\n'); open(d+'/s.sh','w').write('y=1; echo $1\nfor i in 1 2; do echo $i; done\n'); [shutil.copy('/tmp/lk/'+a,d+'/'+b) for a,b in (('z.zip','z.zip'),('d12.dsk','i.dsk'),('t1.bas','b.bas'))]
    g='{\n%s\n} >/dev/null 2>&1 < f\n'%c; f='free | tail -1\n'
    open(d+'/t.sh','w').write(g*3+f+g*2+f+g*5+f)
    try: r=subprocess.run(['/tmp/lk/hb','t.sh'],cwd=d,capture_output=True,text=True,timeout=40,stdin=subprocess.DEVNULL)
    except subprocess.TimeoutExpired: return c,'TIMEOUT'
    v=[int(l.split()[1]) for l in r.stdout.splitlines() if l.startswith('Shell:')]
    if len(v)!=3: return c,'?? %s %s'%(v,r.stderr[-300:])
    return c,(v[0]-v[1],v[1]-v[2])
with ThreadPoolExecutor(4) as p:
    for c,r in p.map(one,range(len(C))):
        if r!=(0,0): print(r,c)
