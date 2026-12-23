"""sdr.py tag image script [frames]: runs a script on the SD card, its output comes back from F:out.txt"""
import sys,os,re,subprocess
sys.path.insert(0,'/root/w/bash/test'); import ep; from ep import Emu
tag,img,scr=sys.argv[1:4]; mx=int(sys.argv[4]) if len(sys.argv)>4 else 6000; d='/tmp/r/SR_'+tag; os.makedirs(d,exist_ok=True); os.system('cp --sparse=always %s %s/sd.img'%(img,d))
os.environ['EPHX']='/root/w/ephx_sd'; ep.EPHX='/root/w/ephx_sd'; os.environ['EP_SD']=d+'/sd.img'
S={}
for l in open('/root/w/bash/build/bash.map'):
    m=re.match(r'\s+([0-9A-F]{8})\s+(\S+)',l)
    if m: S[m[2]]=int(m[1],16)
e=Emu(d,int(os.environ.get('RAM','1600')),disk=os.environ.get('FD'),fio=False); e.w(1500); e.key(0x46); e.w(300); D=e.peek(S['_dseg'])[0]
e.type('bash %s > f:/out.txt\n'%scr); n=q=0
while n<mx and q<6:
    e.w(10); n+=10; q=q+1 if e.speek(D,S['_ed_on']&0x3FFF,1)==[1] else 0
e.shot('/tmp/r/SR_%s.png'%tag); e.close(); print(tag,'frames',n)
subprocess.run('mcopy -o -n -i %s/sd.img@@1M ::/out.txt /tmp/r/SR_%s.txt; cat /tmp/r/SR_%s.txt'%(d,tag,tag),shell=True)
