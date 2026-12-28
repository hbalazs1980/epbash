"""EP side: start(files, ram) -> e, img; screen text is read from the characters? shots only"""
import sys,os,re,subprocess,tempfile
sys.path.insert(0,'/root/w/bash/test'); from ep import *
H='/root/w/bash'
sym={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open(H+'/build/bash.map').read(),re.M)}
DE=os.environ.get('DE')      # the German machine: what is where on its keyboard (needs EP_EXOS, EP_BRD, EP_EXDOS too)
if DE:
    old=dict(km); km.clear(); km[' ']=old[' ']
    for i,c in enumerate("nbcvxzhgdfsauqyrtew716453289-0^jk;l:]m,.io@p["):
        km["nbcvxyhgdfsauqzrtew716453289~0'jk|l{#m,.io}p+"[i]]=(old[c][0],False); km["NBCVXYHGDFSAUQZRTEW/!&$%@\"()?=`JK\\L[^M;:IO]P*"[i]]=(old[c][0],True)
    km['>']=(1,False); km['<']=(1,True); km['-']=(0x43,False); km['_']=(0x43,True)
class S:
    def __init__(s,files,ram=1600,extra=()):
        s.d=tempfile.mkdtemp(dir='/tmp/me/ep'); s.img=s.d+'/a.img'
        subprocess.run(['mformat','-C','-i',s.img,'-f','1440','::'],check=True)
        subprocess.run(['mcopy','-i',s.img,H+'/build/BASH.COM','::/'],check=True)
        for f,b in files.items():
            open(s.d+'/'+f,'wb').write(b); subprocess.run(['mcopy','-i',s.img,s.d+'/'+f,'::/'],check=True)
        s.e=Emu(s.d,ram,disk=s.img,fio=False); s.e.boot('bash.com',wait=2500 if ram<200 else 4500 if DE else 3500,sym=sym); s.idle()
    def rd(s): 
        e=s.e; return e.speek(e.peek(sym['_dseg'])[0],sym['_ed_on']&0x3FFF,1)==[1]
    def idle(s,m=6000,q0=6):
        q=0
        for i in range(m//2):
            s.e.w(2); q=q+1 if s.rd() else 0
            if q>=q0: return True
        s.shot('hang'); print('HANG',s.d); return False
    def k(s,t): s.e.type(t); return s.idle()
    def shot(s,n): s.e.shot(s.d+'/%s.png'%n if '/' not in n else n)
    def get(s,f):
        r=subprocess.run(['mcopy','-n','-i',s.img,'::/'+f,'-'],capture_output=True); return r.stdout if r.returncode==0 else None
from PIL import Image
import io
W0=(64,64,8,18)
CY=[]; YC=[]      # the cells of a block; the cursor (yellow)
def cells(img):
    """rows of 80 cells as byte masks"""
    im=img.convert('RGB'); px=im.load(); out=[]; CY.clear(); YC.clear()
    for r in range(24):
        L=[]
        for c in range(80):
            x0,y0=64+c*8,64+r*18
            v=[px[x0+x,y0+y] for y in range(0,18,2) for x in range(8)]
            bg=(0,0,170) if (0,0,170) in v else (0,255,255) if (0,255,255) in v else v[0]
            if (255,255,0) in v[:8] or v.count((255,255,0))>40: YC.append((r,c))
            cy=[p for p in v if p[0]<40 and p[1]>150 and p[2]>150]; 
            if cy: bg=cy[0]; 0<r<23 and CY.append((r,c))
            L.append(bytes(0 if p==bg else 1 for p in v))
        out.append(L)
    return out
import pickle
GF='/tmp/me/glyph.pkl'
G=pickle.load(open(GF,'rb')) if os.path.exists(GF) else {}
class M(S):
    def grab(s):
        s.e.c('shot %s/_.ppm'%s.d); return Image.open(s.d+'/_.ppm').crop((0,40,768,560))
    def scr(s):
        return [''.join(G.get(c,'?') for c in L) for L in cells(s.grab())]
    def mem(s,a,n): return bytes(s.e.speek(s.seg,a&0x3FFF,n))
    def st(s):
        s.seg=s.e.peek(sym['_dseg'])[0]; me=int.from_bytes(s.mem(sym['_me'],2),'little')
        if not me: return None
        b=s.mem(me+231,64); g=lambda o:b[o]|b[o+1]<<8
        r=dict(sg=b[:4],ns=b[4],size=g(5),gs=g(7),gl=g(9),cu=g(11),ls=g(13),tp=g(15),cl=g(17),tl=g(19),nl=g(21),cc=g(23),left=g(27),m1=g(29),m2=g(31),mk=b[33])
        r['me']=me; return r
    def text(s,t=None):
        t=t or s.st(); out=b''; raw=b''.join(bytes(s.e.speek(x,0,0x4000)) for x in t['sg'][:t['ns']])
        return raw[:t['gs']]+raw[t['gs']+t['gl']:t['size']+t['gl']]
