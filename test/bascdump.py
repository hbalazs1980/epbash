# screens of compiled programs (needs eprun.py of the EPBA repo and two compilers, HB): old = 1.27.1, new = this one
"""dump(text, which, frames, keys) -> 24 rows of text after the run; which = old/new"""
import sys,os; A_=sys.argv; sys.argv=['x']; os.environ.setdefault('EPHX','/tmp/bc/ephx'); sys.path.insert(0,os.environ.get('EPBA_TEST','/tmp/epbas/test')); import eprun,tempfile,subprocess,shutil
sys.argv=A_
def pk(e,seg,a,n): return bytes(int(x,16) for l in e.c('speek %x %x %x'%(seg,a,n)) for x in l.split() if len(x)==2)
HB={'old':os.environ.get('HB_OLD','/tmp/scr/hb_old'),'new':os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/hostbash'}
def pix(e,a):
    k=min(720,0x4000-(a&0x3fff)); p=pk(e,0xfc+(a>>14),a&0x3fff,k)
    return p if k==720 else p+pk(e,0xfd+(a>>14),0,720-k)
def dump(t,which='old',frames=400,keys=None,shot=None,ram=128):
    wd=tempfile.mkdtemp(dir='/tmp/bc/w'); open(wd+'/p.bas','wb').write(t.replace('£','#').encode('latin1'))
    r=subprocess.run([HB[which],'-c','basc p.bas'],cwd=wd,capture_output=True,text=True); f=[x for x in os.listdir(wd) if x.lower()=='p.com']
    if not f: shutil.rmtree(wd); return ['COMPILE '+r.stdout+r.stderr]
    os.rename(wd+'/'+f[0],wd+'/P.COM'); e=eprun.Emu(wd,ram); e.w(300); e.key(eprun.special['SPACE']); e.w(100); e.type('load "FILE:P.COM"\n')
    if keys:
        for k in keys:
            if isinstance(k,int): e.w(k)
            elif k[0]=='<': e.key(eprun.special[k[1:-1]])
            else: e.type(k)
    e.w(frames); sg=pk(e,0xff,0x3900,28*16); o=[]
    for i in range(1,25):
        l=sg[i*16:i*16+16]; a=l[4]+256*l[5]; W=2*(l[9]&63)
        if l[1]==8: b=pk(e,0xfc+(a>>14),a&0x3fff,40); o.append(''.join(chr(c&127) if 31<(c&127)<127 else '<%02X>'%(c&127) for c in b).rstrip()+(' ~'+''.join('01'[c>>7] for c in b) if any(c>>7 for c in b) else ''))
        elif l[1]==0x12:
            import hashlib; p=pix(e,a); t=''; o.append(t+(' ~'+hashlib.md5(p).hexdigest()[:6] if p and any(p) else ''))
        else: o.append('mode %02X %02X%02X'%(l[1],l[5],l[4]))
    o.append(e.c('pc')[0])
    if shot:
        from PIL import Image
        e.c('shot '+wd+'/s.ppm'); Image.open(wd+'/s.ppm').crop((0,40,768,560)).save(shot)
    e.close(); shutil.rmtree(wd); return o
