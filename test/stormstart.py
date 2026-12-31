# ss.py IMG TAG RAM ini|bas M...   storm while the shell itself is loaded; M=0: none, prints BFC0 and the memory state
import sys,os; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; import shutil,subprocess,warnings; warnings.simplefilter("ignore"); from PIL import Image
img,tag,ram,how=sys.argv[1:5]; c=Card('/tmp/ss_%s'%tag,{'X':b'x'},(31,))
for m in sys.argv[5:]:
    shutil.copy(img,c.img)
    if how=='bas': subprocess.run(['mdel','-i',c.img+'@@1M','::/EXDOS.INI'],check=True)
    e=T(c,ram=int(ram)); e.w(1000)
    if how=='ini': e.key(eprun.special['SPACE']); e.w(30); e.c('storm '+m); e.w(300)
    else: e.key(eprun.special['SPACE']); e.w(700); e.type('load "bash.com"'); e.w(20); e.type('\n'); e.c('storm '+m); e.w(250)
    h=e.c('storm 0')[0]; e.w(900); e.type('echo hallo\n'); e.w(120); p='/tmp/ss_%s_%s.png'%(tag,m); e.shot(p); k=Image.open(p).convert('RGB'); d=k.convert('L').getextrema()[1]<30
    if m=='0':
        x=e.speek(0xFF,0x3FC0,3); e.type('clear;free;sysinfo\n'); e.w(400); e.shot('/tmp/ss_%s_i.png'%tag); print(tag,'BFC0',bytes(x).hex())
    g=sum(1 for px in k.getdata() if px[1]>200 and px[0]<100 and px[2]<100)
    print(tag,m,'dark' if d else 'ok',g,h,e.c('pc')[0],e.c('pages')[0][6:]); e.close()
