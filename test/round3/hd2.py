import subprocess,sys,tempfile,shutil,re
from collections import Counter
H='/root/w/bash/hostbash'; seen=Counter()
for i,c in enumerate(open(sys.argv[1]).read().split('\n###\n'),1):
    o=[]
    for X in (['bash','-O','lastpipe'],[H]):
        w=tempfile.mkdtemp(); open(w+'.sh','w').write(c+'\n')
        try: p=subprocess.run(X+[w+'.sh'],cwd=w,capture_output=True,timeout=20,env={'PATH':'/usr/bin:/bin','HOME':'/root','LC_ALL':'C'},stdin=subprocess.DEVNULL); o.append(re.sub(rb'(?m)^(bash|cmp): .*\n',b'',p.stdout)+(b'ASAN' if b'Sanitizer' in p.stderr else b''))
        except subprocess.TimeoutExpired: o.append(b'timeout')
        shutil.rmtree(w)
    a,b=[dict((int(m[1]),m[2]) for m in re.finditer(rb'(?s)(?:^|\n|(?<=.))#(\d+)\n(.*?)(?=#\d+\n|$)',x)) for x in o]
    for k in a:
        if a[k]!=b.get(k):
            j=c.index('"#%d"; '%k)+len('"#%d"; '%k); cmd=c[j:].split('\necho "#')[0]; key=re.sub(r'\d+','N',cmd)[:22]; seen[key]+=1
            if seen[key]<3: print('#%d %s\n   bash %r\n   ours %r'%(i,cmd,a[k][:160],(b.get(k) or b'-')[:160]))
            if b'ASAN' in b.get(k,b'ASAN'): break
print(seen)
