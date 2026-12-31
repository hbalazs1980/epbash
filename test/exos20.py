# x20.py IMG TAG RAM: EXOS from EP_EXOS; from EXDOS.INI and from the BASIC: keys, a program and the way back, ":bash" from the BASIC
import sys,os; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; import shutil,subprocess; from PIL import Image
W=int(os.environ.get("W","1000")); img,tag,ram=sys.argv[1:4]; c=Card('/tmp/x20_'+tag,{'X':b'x'},(31,)); Q=[]
for how in ('ini','bas'):
    shutil.copy(img,c.img)
    if how=='bas': subprocess.run(['mdel','-i',c.img+'@@1M','::/EXDOS.INI'],check=True,stderr=subprocess.DEVNULL)
    e=T(c,ram=int(ram)); e.w(W); e.key(eprun.special['SPACE'])
    if how=='bas': e.w(1500+2*W); e.type('load "bash.com"\n')
    e.w(2500+2*W)
    def s(): p='/tmp/x20_%s_%d.png'%(tag,len(Q)); e.shot(p); Q.append(Image.open(p).convert('RGB'))
    e.type('echo hallo;f:/bin/epz80 -v\n'); e.w(400); s(); e.type('f:/bin/epdiag rep\n'); e.w(1500); s(); e.w(6500); e.type('echo itt\n'); e.w(200); s()
    e.type('exit\n'); e.w(1200); s(); e.type(':bash\n'); e.w(2000); e.type('echo ujra\n'); e.w(200); s(); e.close()
o=Image.new('RGB',(1920,540))
for i,p in enumerate(Q): o.paste(p.resize((384,260)),(i%5*384,i//5*270))
o.save('/tmp/x20_%s.png'%tag)
