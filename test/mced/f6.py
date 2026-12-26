from f1 import *
from f2 import L
FILL=1440*1024-(700*1024)
J=[
('full',{'t.txt':L[:30000],'fill':b'x'*(1457664-689000-30000-20000)},'t.txt',['Q','{F2}\n'],None,None,1600,1),
('full2',{'t.txt':L[:30000],'fill':b'x'*(1457664-689000-30000-20000)},'t.txt',['Q','{F2}\n','\n','{S-F2}n'],L[:30000].decode(),None,1600,0,'t.txt'),
('fullq',{'t.txt':L[:3000],'fill':b'x'*(1457664-689000-30000-2000)},'t.txt',['{ESC}{F2}{HOME}' if 0 else '{F3}{ESC}>{F3}','{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}{F5}','{F2}\n'],None,None,1600,1),
('stop',{'t.txt':L[:60000]},'t.txt',['{F4}o{TAB}0\n','a','{C-c}'],None,None,1600,1),
('stop2',{'t.txt':L[:60000]},'t.txt',['{ESC}u','while true; do echo a; done\n','{C-c}'],None,None,1600,1),
('oom',{'t.txt':L[:30000]},'t.txt',['{ESC}u','for i in 1 2 3 4 5 6; do cat t.txt; done\n'],None,None,1600,1),
('oom2',{'t.txt':L[:30000]},'t.txt',['{S-DOWN}{S-DOWN}']+['{C-INS}']+['{S-INS}']*3,None,None,256,1),
('win',{'%d.txt'%i:b'file %d\n'%i for i in range(9)},'0.txt 1.txt 2.txt 3.txt 4.txt 5.txt 6.txt 7.txt 8.txt',['{ESC}w'],None,None,1600,1),
('win2',{'%d.txt'%i:b'file %d\n'%i for i in range(9)},'0.txt 1.txt 2.txt 3.txt 4.txt 5.txt 6.txt 7.txt 8.txt',['{ESC}w'],None,None,256,1),
('nest',{'t.txt':b'ab\n'},'t.txt',['{C-o}','mcedit t.txt\n'],None,None,1600,1),
('nestmc',{'t.txt':b'ab\n'},'t.txt',['{C-o}','mc\n'],None,None,1600,1),
('com',{'t.txt':b'ab\n'},'t.txt',['{C-o}','bash.com\n'],None,None,1600,1),
]
if __name__=='__main__':
    k=int(sys.argv[1]); n=int(sys.argv[2]); sel=sys.argv[3].split(',') if len(sys.argv)>3 else None
    for i,j in enumerate(J):
        if (sel and j[0] in sel) or (not sel and i%n==k): T1(*j)
