"""records the demo: r.raw (changed frames), r.wav, r.json (marks)"""
import sys,os,re,json,subprocess
sys.path.insert(0,'/root/w/bash/test'); os.environ['EPHX']='/root/w/vid/ephv'
import ep; from ep import Emu
W='/root/w/vid'; d=W+'/d'; os.makedirs(d,exist_ok=True); os.system('cp /mnt/project-files/epbash/epbash.img %s/d.img'%d)
sym={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open('/root/w/bash/build/bash.map').read(),re.M)}
e=Emu(d,512,disk=d+'/d.img',fio=False); M=[]
json.dump([int(x) for x in e.c('pal')[0].split()],open(W+'/pal.json','w'))
def pos(): return [int(x) for x in e.c('pos')[0].split()]
def mark(k,v=None): M.append([k,v]+pos()); 
def cap(s): mark('cap',s); print(pos()[0],s,flush=True)
def rdy():
    g=e.peek(sym['_dseg'])[0]
    return e.speek(g,sym['_ed_on']&0x3FFF,1)==[1]
def busy(n=4000,norm=100,fast=8,t=None):
    """wait for the shell (or t()); after norm frames it goes faster"""
    t=t or rdy; i=0; f=False; q=0
    while i<n:
        e.w(2); i+=2
        q=q+1 if t() else 0
        if q>=4: break
        if i>=norm and not f: f=True; mark('speed',fast)
    if f: mark('speed',1)
    if i>=n: print('TIMEOUT'); e.shot(W+'/to%d.png'%len(M))
    return i
def ty(s): e.type(s,gap=2)
def run(s,after=90,**k): ty(s); e.w(12); ty('\n'); e.w(6); busy(**k); e.w(after)
def ff(n,sp): mark('speed',sp); e.w(n); mark('speed',1)
e.c('rec '+W+'/r.raw')
exec(open(sys.argv[1]).read())
mark('end'); e.c('recend'); e.c('wav '+W+'/r.wav'); e.close()
json.dump(M,open(W+'/r.json','w'),ensure_ascii=False)
