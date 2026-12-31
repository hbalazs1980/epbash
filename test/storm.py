# storm.py IMG TAG RAM CMD SETUP M...
import sys,os; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; import shutil; from PIL import Image
img,tag,ram,cmd,setup=sys.argv[1:6]; c=Card('/tmp/sm_%s'%tag,{'X':b'x'},(31,)); R=[]
for m in sys.argv[6:]:
    shutil.copy(img,c.img); e=T(c,ram=int(ram)); e.boot(); e.w(1100)
    if setup!='-': e.type(setup+'\n'); e.w(120)
    p='/tmp/sm_%s_%s.png'%(tag,m); e.shot(p); a=open(p,'rb').read(); e.type(cmd); e.w(20); e.type('\n'); e.c('storm '+m); e.w(int(os.environ.get('W','150'))); h=e.c('storm 0')[0]; e.w(900); e.shot(p)
    k=Image.open(p).convert('RGB'); R.append((int(m),'dark' if k.convert('L').getextrema()[1]<30 else 'same' if open(p,'rb').read()==a else 'ok',h[5:],e.c('pc')[0],e.c('pages')[0][6:])); e.close()
for r in R: print(tag,*r)
