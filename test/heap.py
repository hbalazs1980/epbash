import sys,os,re
sys.path.insert(0,'/root/w/bash/test'); os.environ['EPHX']='/root/w/ephx_sd'
tag=sys.argv[1]; os.environ['EP_SD']='/tmp/r/sd_%s.img'%tag; os.system('cp --sparse=always /tmp/v19.img /tmp/r/sd_%s.img'%tag)
from ep import Emu
S={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open('/root/w/bash/build/bash.map').read(),re.M)}
d='/tmp/r/sdw_'+tag; os.makedirs(d,exist_ok=True)
e=Emu(d,int(os.environ.get('RAM','512')),disk=None,fio=False); e.w(1500); e.key(0x46); e.w(300)
def dump(t):
    D=e.peek(S['_dseg'])[0]; m=e.speek(D,0,0x4000); g=lambda a:m[a&0x3FFF]|m[(a&0x3FFF)+1]<<8
    a=0xC6C0; z=g(S['_hend']) if '_hend' in S else 0xF000
    print('==',t,hex(a),hex(z)); fr=0
    while a<z:
        s=g(a); n=s&0x7FFE
        if n==0: print('BAD',hex(a)); break
        if s&1:
            if fr>200: print(' free',hex(a-fr),fr)
            if 1: print('  used',hex(a),n,'perm' if s&0x8000 else 'temp',''.join(chr(x) if 32<=x<127 else '.' for x in m[(a&0x3FFF)+2:(a&0x3FFF)+2+min(n-2,50)]))
            fr=0
        else: fr+=n
        a+=n
    if fr: print(' free',hex(a-fr),fr)
for k in sys.argv[2:]:
    if k[0]=='#': dump(k)
    elif k[0]=='%': e.w(int(k[1:]))
    else: e.type(k); e.w(60)
e.close()
