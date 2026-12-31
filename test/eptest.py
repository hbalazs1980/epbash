"""eptest.py TAG RAM: the start check of the EPSUITE installer. A shell on N: (OUTER: it types ":eptest" CR on channel 42 for `q:/bash.com :eptest`, made from ret.c for this test) starts
the shell under test (INNER) on Q:, whose bash.rc would start mc. It has to come back by itself to the first shell, and nothing on Q: may change."""
import sys,os,subprocess,shutil,hashlib,struct; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; from PIL import Image
tag,ram=sys.argv[1:3]; O=os.environ.get('OUTER','/tmp/ept/OUT.COM'); I=os.environ.get('INNER','/tmp/ept/IN.COM')
wd='/tmp/ept_'+tag; shutil.rmtree(wd,ignore_errors=True); os.makedirs(wd)
def d(n,f):
    p=wd+'/'+n; os.makedirs(p)
    for a,b in f.items():
        os.makedirs(os.path.dirname(p+'/'+a),exist_ok=True)
        if isinstance(b,bytes): open(p+'/'+a,'wb').write(b)
        else: shutil.copy(b,p+'/'+a)
    return n+':31.7:'+p
rc=b'PATH=".;q:/bin"\r\nBASHRET=1\r\n'
parts=[d('UTIL',{'EXDOS.INI':b'N:\r\nLOAD BASH.COM\r\n'})]+['P%d:16'%i for i in range(1,8)]+[d('OUT',{'BASH.COM':O,'BASH.RC':rc,'A/X.TXT':b'x'}),'M1:16','M2:16',d('FREE',{'BASH.COM':I,'BASH.RC':rc+b'touch q:/rossz\r\nmc\r\n'})]
class C: pass
c=C(); c.wd=wd; c.img=wd+'/card.img'; subprocess.run([sys.executable,'/root/w/bash/test/mksd.py',c.img]+parts,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
A=open(c.img,'rb').read(); q=A.rfind(b'BASH    COM')      # the root directory of Q:, the last partition
e=T(c,ram=int(ram)); e.w(1000); e.key(eprun.special['SPACE']); e.w(1800); Q=[]
def s(): e.shot('/tmp/ept_%s_%d.png'%(tag,len(Q))); Q.append(Image.open('/tmp/ept_%s_%d.png'%(tag,len(Q))).convert('RGB'))
def t(x,w): e.type(x+'\n'); e.w(w)
k=1 if ram!='128' else 3
t('cd a;zz=megvan',200)
for j in range(2):
    t('q:/bash.com :eptest',80)
    for i in range(6): s(); e.w(130*k)
    e.w(1200*k); t('pwd;echo $zz;ls q:/',400*k); s()
e.close(); B=open(c.img,'rb').read()
S=q-(q%512)-512*600; print(tag,ram,'Q: unchanged' if A[S:]==B[S:] else 'Q: CHANGED','card changed at %d sectors'%sum(A[i:i+512]!=B[i:i+512] for i in range(0,len(A),512)))
o=Image.new('RGB',(1536,520*((len(Q)+1)//2))); [o.paste(p,(i%2*768,i//2*520)) for i,p in enumerate(Q)]; o.save('/tmp/ept_%s.png'%tag)
