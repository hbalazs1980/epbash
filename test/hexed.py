#!/usr/bin/env python3
"""hexedit on the machine: hexed.py [RAM]. The changes, undo, search, the end of the file; then the file and the FAT are compared on the PC."""
import sys,re,os,subprocess,tempfile,random; H=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,H+'/test'); from ep import Emu
ram=int(sys.argv[1]) if len(sys.argv)>1 else 1600; d=tempfile.mkdtemp(); A=d+'/a.img'
random.seed(3); D=bytearray(random.randrange(256) for i in range(5000)); D[3000:3006]=b'Hello!'; D[4096:4099]=b'\x3e\x05\xc9'
open(d+'/x.bin','wb').write(D); open(d+'/n.bin','wb').write(b'')
subprocess.run(['mformat','-C','-i',A,'-f','1440','::'],check=True); subprocess.run(['mcopy','-i',A,H+'/build/BASH.COM',d+'/x.bin',d+'/n.bin','::'],check=True)
sym={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open(H+'/build/bash.map').read(),re.M)}
e=Emu(d,ram,disk=A,fio=False); e.boot('bash.com',wait=2500, sym=sym); e.w(200); e.dseg=e.peek(sym['_dseg'])[0]; e.ready(sym['_ed_on'])
def k(*a):
    for x in a:
        e.type(x,gap=14); e.w(25); e.ready(sym['_ed_on'],100)
k('hexedit x.bin{ENTER}'); e.w(100)
k('12','{DOWN}','{LEFT}','ab','{TAB}','Z','{TAB}'); D[0]=0x12; D[16]=0xAB; D[17]=ord('Z'); e.shot(d+'/1.png')
k('{F7}','"Hello{ENTER}'); e.w(50); k('4a'); D[3000]=0x4A
k('{F7}','3e 5 c9{ENTER}'); e.w(50); k('{RIGHT}','07'); D[4097]=7
k('{F5}','=4999{ENTER}'); e.w(50); k('ff'); D[4999]=0xFF; k('{RIGHT}','ee'); D[4999]=0xEE
k('{F5}','200{ENTER}'); e.w(50); k('55','{F8}'); e.w(30); e.shot(d+'/2.png')
k('{F2}'); e.w(300); k('{F5}','0{ENTER}'); e.w(50); k('99','{ESC}','n'); e.w(150); e.shot(d+'/3.png')
k('hexedit n.bin{ENTER}'); e.w(100); k('12','{DOWN}','{F7}','11{ENTER}',' ','{ESC}'); k('ls -l; hexedit nix{ENTER}'); e.w(150); e.shot(d+'/4.png'); e.close()
subprocess.run(['mcopy','-n','-i',A,'::x.bin',d+'/r.bin']); R=open(d+'/r.bin','rb').read(); k=R==bytes(D)
print(ram,'SAME' if k else 'DIFFERENT '+str([(i,R[i:i+1].hex(),'%02x'%D[i]) for i in range(5000) if R[i:i+1]!=D[i:i+1]][:9]),d)
f=subprocess.run([sys.executable,H+'/test/fatcheck.py',A],capture_output=True,text=True); print(f.stdout.strip()[-300:]); sys.exit(not k or f.returncode)
