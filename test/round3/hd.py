"""the same on the PC build"""
import re,subprocess,sys,tempfile,os,shutil
bad=0; H='/root/w/bash/'
for i,c in enumerate(open(sys.argv[1]).read().split('\n###\n'),1):
    o=[]
    for X in (['bash','-O','lastpipe'],[H+'hostbash']):
        w=tempfile.mkdtemp(); open(w+'.sh','w').write(c+'\n')
        try: p=subprocess.run(X+[w+'.sh'],cwd=w,capture_output=True,timeout=20,env={'PATH':'/usr/bin:/bin','HOME':'/root','LC_ALL':'C'},stdin=subprocess.DEVNULL); o.append((re.sub(rb'(?m)^(bash|cmp): .*\n',b'',p.stdout),p.returncode,p.stderr))
        except subprocess.TimeoutExpired: o.append((b'timeout',0,b''))
        shutil.rmtree(w)
    if o[0][:2]!=o[1][:2] or b'Sanitizer' in o[1][2]:
        bad+=1; a,b=o[0][0].split(b'\n'),o[1][0].split(b'\n'); k=next((k for k,(x,y) in enumerate(zip(a,b)) if x!=y),min(len(a),len(b)))
        print('#%d rc %d %d line %d: bash %r ours %r\n   err %r'%(i,o[0][1],o[1][1],k,a[max(0,k-1):k+2],b[max(0,k-1):k+2],o[1][2][-200:]))
print('bad',bad)
