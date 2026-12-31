"""epsver.py TAG RAM MODE: epsuite ver on a card with 12 partitions. MODE q: the shell and the programs on Q:, old copies elsewhere; f: everything on F: only; b: LOAD from the BASIC on Q:"""
import sys,os,subprocess,shutil; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; from PIL import Image
tag,ram,mode=sys.argv[1:4]; B=os.environ.get('SHELL_COM','/root/w/bash/build/BASH.COM'); K='/tmp/esc/k'
wd='/tmp/ev_'+tag; shutil.rmtree(wd,ignore_errors=True); os.makedirs(wd)
def d(n,f):
    p=wd+'/'+n; os.makedirs(p)
    for a,b in f.items():
        os.makedirs(os.path.dirname(p+'/'+a),exist_ok=True)
        if isinstance(b,bytes): open(p+'/'+a,'wb').write(b)
        else: shutil.copy(b,p+'/'+a)
    return n+':31.7:'+p
P={'BIN/'+x:K+'/BIN/'+x for x in ('EPVI.COM','EPZ80.COM','EPBA.COM','EPDIAG.COM')}; P.update({'BASH.COM':B,'BASH.RC':K+'/BASH.RC','BASH.MAN':K+'/BASH.MAN'})
if mode=='f': parts=[d('UTIL',dict(P,**{'EXDOS.INI':b'LOAD BASH.COM\r\n'}))]+['P%d:16'%i for i in range(1,7)]+[d('DEMO-1',{'A/B/C/X.TXT':b'x\r\n'})]
else: parts=[d('UTIL',{'EXDOS.INI':b'Q:\r\nLOAD BASH.COM\r\n','BASH.COM':'/tmp/hg/old_bash.com'}),d('GAMES-1',{'BIN/EPVI.COM':'/tmp/t3/repo/kiadas/EPVI.COM'}),d('GAMES-2',{'EPBA.COM':'/mnt/project-files/epba/kiadas_1.0/EPBA.COM'}),d('GAMES-3',{'BIN/EPINFO.COM':'/tmp/ctest/kiadas/EPINFO.COM'}),d('GAMES-4',{'EPZ80.COM':b'\0\5'+bytes(20000)})]+['P%d:16'%i for i in range(5,7)]+[d('DEMO-1',{'A/B/C/X.TXT':b'x\r\n'}),'DEMO-2:16','MEDIA-1:16','MEDIA-2:16',d('FREE',P)]
class C: pass
c=C(); c.wd=wd; c.img=wd+'/card.img'; subprocess.run([sys.executable,'/root/w/bash/test/mksd.py',c.img]+parts,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
e=T(c,ram=int(ram)); e.w(1000); e.key(eprun.special['SPACE']); e.w(1800); Q=[]
def s(): e.shot('/tmp/ev_%s_%d.png'%(tag,len(Q))); Q.append(Image.open('/tmp/ev_%s_%d.png'%(tag,len(Q))).convert('RGB'))
def t(x,w): e.type(x+'\n'); e.w(w)
t('clear;epsuite ver',900); s(); t('cd m:/a/b/c',150); t('clear;epsuite ver',900); s()
e.type('mc\n'); e.w(600); e.type('{C-o}'); e.w(200); t('clear;epsuite ver',900); s(); t('exit',300); e.type('epsuite ver\n'); e.w(900); s()
o=Image.new('RGB',(1536,1040)); [o.paste(p,(i%2*768,i//2*520)) for i,p in enumerate(Q)]; o.save('/tmp/ev_%s.png'%tag); e.close()
