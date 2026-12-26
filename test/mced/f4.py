from f1 import *
from f2 import L
mn={'mcedit.mnu':open('/root/w/bash/demo/MCEDIT.MNU','rb').read()}
t=dict(mn); t['t.txt']=b'c\na\nb\nzz\n'
B=['{S-DOWN}{S-DOWN}{S-DOWN}','{S-F8}']
CC='{ESC}{DOWN}'
J=[
('ms',t,'t.txt',B+['s'],'a\nb\nc\nzz\n'),('mu',t,'t.txt',B+['u'],'C\nA\nB\nzz\n'),('mn',t,'t.txt',B+['n'],None),('mc',t,'t.txt',B+['c'],None),('md',t,'t.txt',['{S-F8}','d'],None),
('stat',{'t.txt':L[:60000]},'t.txt',['{F4}dog{TAB}xxxxxxxxxxxxx\n','a','\n'],None),
('abort',{'t.txt':L[:60000]},'t.txt',['{F7}qqqq\n'],None),
('mcf4',{'t.txt':b'ab\n'},'t.txt',['{S-F2}','EDITOR=mcedit\n','mc\n','{DOWN}{DOWN}{F4}'],None),
('emptyc',{'t.txt':b'abc\n\nabcdef\n'},'t.txt',['{RIGHT}{RIGHT}',CC,CC,'{ESC}{RIGHT}','{ESC}{RIGHT}','{F8}'],'ab\n\nabef\n'),
('dyn',{'t.txt':b''},'t.txt',['{S-F1}og','{DOWN} \n','one two three four five '*5,'{UP}','{UP}{C-RIGHT}inserted '],None),
('nofile',{},'nincs.txt',['x','{F2}\n'],'x',None,1600,0,'nincs.txt'),
('nodir',{},'nincs/a.txt',['x','{F2}\n'],None),
('savmode',{'t.txt':b'ab\n'},'t.txt',['{S-F1}om','{DOWN}{DOWN} '],None),
('backup',{'t.txt':b'ab\n'},'t.txt',['{S-F1}om','{DOWN}{DOWN} \n','x','{F2}\n'],'ab\n',None,1600,0,'t.bak'),
]
if __name__=='__main__':
    k=int(sys.argv[1]); n=int(sys.argv[2]); sel=sys.argv[3].split(',') if len(sys.argv)>3 else None
    for i,j in enumerate(J):
        if (sel and j[0] in sel) or (not sel and i%n==k):
            j=list(j)+[None,1600,0,None][len(j)-5:]; j[7]=0 if j[8] else 1
            T1(*j)
