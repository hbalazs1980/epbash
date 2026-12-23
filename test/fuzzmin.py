"""min.py seed kind : drops lines while the difference stays"""
import sys,subprocess,os,random
sys.argv=[sys.argv[0],'0','0']+sys.argv[1:]
exec(open('/tmp/fz/fz.py').read().split("for sd in range(seed0")[0])
def run(c):
    r=[]
    d=tempfile.mkdtemp(dir='/dev/shm')
    for k,sh in enumerate((['bash','-O','lastpipe'],[H+'/hostbash','--leak'])):
        w=d+'/w%d'%k; os.mkdir(w); open(w+'.sh','w').write(c+'\n')
        for f in ('x.txt','t.1','a b.txt'): open(w+'/'+f,'w').write(f+'\n')
        try: p=subprocess.run(sh+[w+'.sh'],cwd=w,capture_output=True,timeout=3,env={'PATH':'/usr/bin:/bin','HOME':'/root','LC_ALL':'C'},stdin=subprocess.DEVNULL); r.append((b'\n'.join(l for l in p.stdout.split(b'\n') if l[:6]!=b'bash: '),p.returncode,p.stderr))
        except subprocess.TimeoutExpired: r.append((b'TIMEOUT',99,b''))
    shutil.rmtree(d); return r
def bad_(c):
    r=run(c); return r[0][:2]!=r[1][:2] and (not r[0][2] or EB) and b'runtime' not in r[1][2] and r[0][1]!=99 and (r[1][1]!=99 or TO)
for sd in sys.argv[3].split(','):
    R.seed(int(sd)); k=R.choice(sys.argv[4].split(',')); c=K[k]().split('\n')
    r=run('\n'.join(c)); EB=bool(r[0][2]); TO=r[1][1]==99
    n=len(c)//2 or 1
    while n:
        i=0
        while i<len(c):
            t=c[:i]+c[i+n:]
            if t and bad_('\n'.join(t)): c=t
            else: i+=n
        n//=2
    # words
    for i in range(len(c)):
        w=c[i].split(' '); j=0
        while j<len(w):
            t=c[:i]+[' '.join(w[:j]+w[j+1:])]+c[i+1:]
            if bad_('\n'.join(t)): w=w[:j]+w[j+1:]; c=t
            else: j+=1
    r=run('\n'.join(c)); print('#### %s\n%s\n B %r %r\n O %r %r'%(sd,'\n'.join(c),r[0][0][:200],r[0][2][:150],r[1][0][:200],r[1][2][:200]),flush=True)
