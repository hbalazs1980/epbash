"""path.py TAG RAM: PATH of bash.rc on a card with 12 partitions, the shell and the programs on Q:; epsuite WORD with a stand-in for EPSUITE.COM (EPDIAG with the version 1.14: it writes its report into the file WORD)"""
import sys,os,subprocess,shutil,re; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; from PIL import Image
tag,ram=sys.argv[1:3]; B=os.environ.get('SHELL_COM','/root/w/bash/build/BASH.COM'); K='/tmp/esc/k'
wd='/tmp/pa_'+tag; shutil.rmtree(wd,ignore_errors=True); os.makedirs(wd)
def d(n,f):
    p=wd+'/'+n; os.makedirs(p)
    for a,b in f.items():
        os.makedirs(os.path.dirname(p+'/'+a),exist_ok=True)
        if isinstance(b,bytes): open(p+'/'+a,'wb').write(b)
        else: shutil.copy(b,p+'/'+a)
    return n+':31.7:'+p
D=open(K+'/BIN/EPDIAG.COM','rb').read(); assert D.count(b'1.2.4  build')==1; N=D.replace(b'1.2.4  build',b'1.14   build')
P={'BIN/'+x:K+'/BIN/'+x for x in ('EPVI.COM','EPZ80.COM','EPDIAG.COM')}
rc=(b'PATH=".;q:\\bin;q:/epsuite"\r\n' if ram!='256' else b'PATH=".;q:/bin;q:/epsuite;q:/nincs"\r\n') if tag[0]!='n' else b"alias l='ls -l'\r\n"
P.update({'BASH.COM':B,'BASH.RC':rc,'EPSUITE/EPSUITE.COM':N,'OLDSUITE/EPSUITE.COM':D})
parts=[d('UTIL',{'EXDOS.INI':b'Q:\r\nLOAD BASH.COM\r\n'})]+['P%d:16'%i for i in range(1,7)]+[d('DEMO-1',{'A/B/C/X.TXT':b'x\r\n'}),'DEMO-2:16','MEDIA-1:16','MEDIA-2:16',d('FREE',P)]
class C: pass
c=C(); c.wd=wd; c.img=wd+'/card.img'; subprocess.run([sys.executable,'/root/w/bash/test/mksd.py',c.img]+parts,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
e=T(c,ram=int(ram)); e.w(1000); e.key(eprun.special['SPACE']); e.w(1800); Q=[]
def s(): e.shot('/tmp/pa_%s_%d.png'%(tag,len(Q))); Q.append(Image.open('/tmp/pa_%s_%d.png'%(tag,len(Q))).convert('RGB'))
def t(x,w): e.type(x+'\n'); e.w(w)
s()
if tag[0]!='n':
    t('echo $PATH;cd m:/a/b/c',150); t('which epvi epdiag epsuite',200); t('epsuite ver',8500 if ram=='1600' else 5000); t('ls',150); t('echo $PATH;q:/oldsuite/epsuite ver',300); s()
    e.type('mc\n'); e.w(600); e.type('{C-o}'); e.w(200); t('epsuite ver2',8500 if ram=='1600' else 5000); s(); t('ls',200); s(); t('exit',400)
    e.type('{C-o}'); e.w(150); t('help',400); s(); t('rm -r q:/epsuite',300); t('epdiag ver3',8500 if ram=='1600' else 5000); t('echo $PATH',100); t('epsuite ver',200); s()
o=Image.new('RGB',(1536,520*((len(Q)+1)//2))); [o.paste(p,(i%2*768,i//2*520)) for i,p in enumerate(Q)]; o.save('/tmp/pa_%s.png'%tag); e.close()
