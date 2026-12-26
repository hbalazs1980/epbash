from f1 import *
from f2 import L
def run(name,old,fill_free,keys,ram=1600):
    s=M({'t.txt':old},ram=ram)
    import subprocess
    r=subprocess.run(['mdir','-i',s.img,'::'],capture_output=True,text=True).stdout; free=int(re.search(r'([\d ]+) bytes free',r)[1].replace(' ',''))
    s.e.close(); 
    open(s.d+'/fill','wb').write(b'x'*(free-fill_free)); subprocess.run(['mcopy','-i',s.img,s.d+'/fill','::/'],check=True)
    s.e=Emu(s.d,ram,disk=s.img,fio=False); s.e.boot('bash.com',wait=3500,sym=sym); s.idle()
    s.e.type('mcedit t.txt\n',gap=5); s.e.w(100); s.idle()
    for k in keys: E(s,[k]); s.idle()
    s.shot('/tmp/me/f_%s.png'%name); t=s.st(); x=s.text(t); s.e.w(100); s.e.close(); g=s.get('t.txt')
    print(name,'mem',len(x),'old',g==old,'new',g==x,'len',len(g or b''),subprocess.run(['mdir','-b','-i',s.img,'::'],capture_output=True,text=True).stdout.split(),subprocess.run(['fsck.fat','-n',s.img],capture_output=True,text=True).stdout[-60:].strip(),flush=True)
C=[('fa',L[:30000],20000,['Q','{F2}\n']),('fb',L[:30000],40000,['Q','{F2}\n']),
('fc',L[:8000],3000,['{F3}{ESC}>{F3}','{F5}','{F2}\n']),('fd',L[:8000],0,['Q','{F2}\n']),('fe',L[:8000],0,['{ESC}{F2}','uj.txt\n']),('ff',L[:8000],3000,['Q','{ESC}{F2}','uj.txt\n'])]
run(*C[int(sys.argv[1])])
