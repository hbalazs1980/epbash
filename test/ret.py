"""ret.py ram tag prog keys... : own disk with /GAMES/prog ; ! shot, %n wait, = wait until the line editor or mc waits"""
import sys,re,subprocess,os
sys.path.insert(0,'/root/w/bash/test'); from ep import Emu
sym={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open('/root/w/bash/build/bash.map').read(),re.M)}
ram=int(sys.argv[1]); tag=sys.argv[2]; d='/tmp/r/R_'+tag; os.makedirs(d,exist_ok=True)
open(d+'/bash.rc','w').write(os.environ.get('RC','alias g="cd games"\n'))
subprocess.run(['/root/w/pr/mkimg.sh',d+'/d.img','/root/w/bash/build/BASH.COM',d+'/bash.rc'],check=True)
subprocess.run('mmd -i d.img ::GAMES; mcopy -i d.img %s ::GAMES'%sys.argv[3].replace(',',' '),shell=True,cwd=d,check=True)
if os.environ.get('BIN'): subprocess.run('mmd -i d.img ::BIN ::WORK; mcopy -i d.img ::BASH.COM b.tmp; mdel -i d.img ::BASH.COM; mcopy -i d.img b.tmp ::BIN/BASH.COM; rm b.tmp',shell=True,cwd=d,check=True)
e=Emu(d,ram,disk=d+'/d.img',fio=False); e.boot('bin\\bash.com' if os.environ.get('BIN') else 'bash.com',wait=2500 if ram<200 else 3500); e.w(200)
def rdy(n=150):
    for i in range(n):
        e.dseg=e.peek(sym['_dseg'])[0]
        if e.peek(sym['_kf']-0,1) and e.ready(sym['_ed_on'],1): return True
    return False
print('start',rdy()); n=0
for k in sys.argv[4:]:
    if k=='!': n+=1; e.shot('/tmp/r/R_%s_%d.png'%(tag,n))
    elif k=='=': print('back',rdy())
    elif k=='RST': print(e.speek(0xFF,0x3FF8,2),bytes(e.speek(e.c('pages')[0] and int(e.c('pages')[0].split()[1],16),0x60,8)).hex())
    elif k=='RESET': e.c('reset')
    elif k=='D':
        for g in range(0xF8,0x100) if ram<200 else range(0xFB,0x98,-1):
            b=bytes(e.speek(g,0,0x4000)); p=b.find(b'BASHR\x05BASIC')
            if p>0 and b[p+20:p+22]==b'CD'or b[p:p+40].find(b'CD ')>0: print(hex(g),b[p:p+1100].rstrip(b'\0').decode('latin1')); break
    elif k[0]=='%': e.w(int(k[1:]))
    else: e.type(k)
e.close()
