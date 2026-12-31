"""drvkey.py TAG BASH.COM RAM SEED N: a letter pressed for a short time at a random moment of the list of the drives (mc, CTRL+L) must choose. Needs EPSUITE's test/ep.py"""
import sys,os,random; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite')
from ep import *; from eprun import km; from PIL import Image
tag,com,ram,seed,n=sys.argv[1:6]; R=random.Random(int(seed))
c=Card('/tmp/dk_'+tag,{'BASH.COM':open(com,'rb').read(),'EXDOS.INI':b'LOAD BASH.COM\r\n'},(31,)+(16,)*6+(31,)*4+(16,))
e=T(c,ram=int(ram)); e.w(1000); e.key(eprun.special['SPACE']); e.w(1500); e.type('mc\n'); e.w(500); bad=[]; last='f'
def shot():
    p='/tmp/dk_%s.png'%tag; e.shot(p); return Image.open(p).convert('RGB')
pic={}
for i in range(int(n)):
    k=R.choice([x for x in 'fghijklmnopq' if x!=last]); d=R.choice([R.randrange(2,60),R.randrange(60,500)]); h=R.randrange(3,16)
    e.type('{C-l}'); e.w(d); e.key(km[k][0],hold=h); e.w(130 if int(ram)>200 else 400); im=shot(); a=im.crop((84,82,104,100)).tobytes(); box=im.getpixel((500,130))==(0,255,255)
    if box: bad.append((k,d,h,'list open')); e.key(eprun.special['ESC']); e.w(600); im.save('/tmp/dk_%s_bad.png'%tag); continue
    if pic.setdefault(k,a)!=a or sum(1 for v in pic.values() if v==a)>1: bad.append((k,d,h,'other drive')); im.save('/tmp/dk_%s_bad.png'%tag)
    last=k
im.save('/tmp/dk_%s_end.png'%tag); print(tag,n,'bad',len(bad),bad[:6]); e.close()
