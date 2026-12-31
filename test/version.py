"""version.py TAG RAM: -v / --version of the programs and epsuite --all-versions on a card with 12 partitions (shell and programs on Q:).
SHELL_COM = BASH.COM, CARD = an unpacked EPSUITE card, SUITE = the EPSUITE directory of the package. One picture: /tmp/ver_TAG.png"""
import sys,os,subprocess,shutil; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; from PIL import Image
tag,ram=sys.argv[1:3]; E=os.environ; B=E.get('SHELL_COM','/root/w/bash/build/BASH.COM'); K=E.get('CARD','/tmp/vv'); S=E['SUITE']
wd='/tmp/ver_'+tag; shutil.rmtree(wd,ignore_errors=True); os.makedirs(wd)
def d(n,f):
    p=wd+'/'+n; os.makedirs(p)
    for a,b in f.items():
        os.makedirs(os.path.dirname(p+'/'+a),exist_ok=True)
        if isinstance(b,bytes): open(p+'/'+a,'wb').write(b)
        else: shutil.copy(b,p+'/'+a)
    return n+':31.7:'+p
D=open(K+'/BIN/EPDIAG.COM','rb').read()
P={'BIN/'+x:K+'/BIN/'+x for x in ('EPVI.COM','EPZ80.COM','EPBA.COM','EPDIAG.COM')}
P.update({'BASH.COM':B,'BASH.RC':b'PATH=".;q:/bin;q:/epsuite"\r\n','OLD/EPSUITE.COM':D,
  'V.SH':b'for p in epvi epz80 epba epdiag epsuite bash epbash; do echo "$p: $($p -v) $($p --version) $?"; done\r\n'})
for r,_,F in os.walk(S):
    for f in F: P['EPSUITE/'+os.path.relpath(r+'/'+f,S)]=r+'/'+f
parts=[d('UTIL',{'EXDOS.INI':b'Q:\r\nLOAD BASH.COM\r\n'})]+['P%d:16'%i for i in range(1,7)]+[d('DEMO-1',{'A/B/C/X.TXT':b'x\r\n','EPVI.COM':K+'/BIN/EPVI.COM','BIN/EPINFO.COM':D,'BIN/BASH.COM':B}),'DEMO-2:16','MEDIA-1:16','MEDIA-2:16',d('FREE',P)]
class C: pass
c=C(); c.wd=wd; c.img=wd+'/card.img'; subprocess.run([sys.executable,'/root/w/bash/test/mksd.py',c.img]+parts,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
e=T(c,ram=int(ram)); e.w(1000); e.key(eprun.special['SPACE']); e.w(1800); Q=[]
def s(): e.shot('/tmp/ver_%s_%d.png'%(tag,len(Q))); Q.append(Image.open('/tmp/ver_%s_%d.png'%(tag,len(Q))).convert('RGB'))
def t(x,w): e.type(x+'\n'); e.w(w)
t('cd m:/a/b/c',150)
for p in ('epvi -v','epz80 --version','epba -v','epdiag --version','epsuite -v','bash -v','epbash --version','q:/bash.com -v','epvi -v | wc -c'): t(p,250)
s(); t('clear;bash q:/v.sh',1200); t('q:/old/epsuite --all-versions;echo $?',900); t('epsuite ver;echo $?',300); t('epsuite --all-versions x',200); t('epnincs -v',200); s()
k=1 if ram!='128' else 2
e.type('clear;date;epsuite --all-versions;date\n'); e.w(60); s(); e.w(900*k); s()
t('epsuite --all-versions > q:/lista;wc q:/lista;rm q:/bin/epba.com;epsuite --all-versions | grep -i epba',1500*k); s()
t('mc',700 if ram!='128' else 1500); t('epvi -v',500); e.type('{C-o}'); e.w(300); s(); e.type('{C-o}'); e.w(300); s()
o=Image.new('RGB',(1536,520*((len(Q)+1)//2))); [o.paste(p,(i%2*768,i//2*520)) for i,p in enumerate(Q)]; o.save('/tmp/ver_%s.png'%tag); e.close()
