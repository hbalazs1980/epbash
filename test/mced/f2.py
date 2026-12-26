from f1 import *
L=b''.join(b'%04d the quick brown fox\tjumps over the lazy dog %d\n'%(i,i*7) for i in range(1300))
W=b'x'*70+b'0123456789'*5+b'\nab\n'+b'y'*150+b'\n'
J=[
('big',{'t.txt':L[:62000]},'t.txt',['{ESC}>','Z','{ESC}<','Q'],None,1),
('bigsave',{'t.txt':L[:62000]},'t.txt',['Q','{F2}\n'],'Q'+L[:62000].decode(),None,1600,0,'t.txt'),
('bigrepl',{'t.txt':L[:40000]},'t.txt',['{F4}quick{TAB}slow\n','a','\n'],L[:40000].decode().replace('quick','slow')),
('biggrow',{'t.txt':L[:40000]},'t.txt',['{F4}o{TAB}12345678901234567890\n','a','\n'],None),
('toobig',{'t.txt':L+L[:20000]},'t.txt',['\n'],None),
('long',{'t.txt':W},'t.txt',[('RIGHT',ALT),'{LEFT}Z'],None,120),
('longcol',{'t.txt':W},'t.txt',[('RIGHT',ALT)]+['{ESC}{LEFT}']*3+['{ESC}{DOWN}','{ESC}{DOWN}','{F8}'],None),
('bm',{'t.txt':b'a\nb\nc\nd\ne\n'},'t.txt',['{DOWN}','{ESC}k','{DOWN}{DOWN}','{ESC}k','{ESC}<','{ESC}j','{ESC}j','Z','{ESC}i','Y'],'a\nYb\nc\nZd\ne\n'),
('numbers',{'t.txt':b'a\nb\n'},'t.txt',['{ESC}n','x'],'xa\nb\n'),
('umenu',{'t.txt':b'b\na\nc\n','mcedit.mnu':b'+ ! f x\ns   Sort\n\tsort %f > /tmp\nd   Date\n\techo hello\n'},'t.txt',['{S-F8}'],None),
('hist',{'t.txt':b'ab\n','u.txt':b'uuu\n'},'t.txt',['{ESC}{ESC}','mcedit u.txt\n','{ESC}E'],None),
('open',{'t.txt':b'ab\n','u.txt':b'uuu\n'},'t.txt',['{S-F1}fo','u.txt\n','k'],'kuuu\n'),
('opts',{'t.txt':b'ab\n'},'t.txt',['{S-F1}og'],None),
('shell',{'t.txt':b'ab\n'},'t.txt',['{C-o}','echo hi; ls\n'],None),
('m128',{'t.txt':b'ab\n'},'t.txt',[],None,None,128),
('m256',{'t.txt':A.encode()},'t.txt',['{F4}alma{TAB}dio\n','a','\n','{F2}\n','{S-DOWN}','{F5}'],'dio korte\ndio korte\nszilva dio\n  barack\ndio\n',None,256),
('m256b',{'t.txt':L[:40000]},'t.txt',['{ESC}>','Q'],None,None,256),
('m512',{'t.txt':L[:60000]},'t.txt',['{ESC}>','Q','{F2}\n'],None,None,512),
('dirarg',{'t.txt':b'a'},'.',[],None),
('two256',{'t.txt':b'ab\n','u.txt':b'uuu\n'},'t.txt u.txt',['1','{ESC}w','2'],'2ab\n',None,256),
('savefull',{'t.txt':L[:50000]},'t.txt',['{ESC}{F2}','C:\\q.txt\n'],None),
('unsaved2',{'t.txt':b'ab\n','u.txt':b'uuu\n'},'t.txt u.txt',['1','{ESC}w','2','{S-F2}'],None),
]
if __name__=='__main__':
    k=int(sys.argv[1]); n=int(sys.argv[2]); sel=sys.argv[3].split(',') if len(sys.argv)>3 else None
    for i,j in enumerate(J):
        if (sel and j[0] in sel) or (not sel and i%n==k):
            j=list(j)+[None,1600,0,None][len(j)-5:]; j[7]=1
            if j[8]: j[7]=0
            T1(*j)
