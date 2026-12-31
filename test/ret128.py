# ret128.py TAG SHELL [RAM]: frames from the exit key of a program until the prompt is there
import sys,os; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; import shutil,subprocess; from PIL import Image
tag,sh=sys.argv[1:3]; ram=int(sys.argv[3]) if len(sys.argv)>3 else 128
c=Card('/tmp/rt_'+tag,{'X':b'x'},(31,)); shutil.copy('/tmp/hg2/g.img',c.img); subprocess.run(['mcopy','-o','-i',c.img+'@@1M',sh,'::/BASH.COM'],check=True,stderr=subprocess.DEVNULL)
e=T(c,ram=ram); e.boot(); e.w(1300)
def until():
    S=[]
    for k in range(60):
        p='/tmp/rt_%s.png'%tag; e.w(40); e.shot(p); S.append(open(p,'rb').read())
    k=len(S)-1
    while k and S[k-1]==S[-1]: k-=1
    return (k+1)*40/50
R=[]
for prog,keys in (('epvi x',[':','q','\n']),('epdiag',['{ESC}']),('epvi x',[':','q','\n'])):
    e.type(prog+'\n'); e.w(900); [e.type(k) for k in keys]; R.append(until()); e.w(300)
print(tag,ram,R); e.close(); os.remove(c.img)
