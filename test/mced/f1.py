"""functions of mcedit, one by one: the text after every step"""
import sys; sys.path.insert(0,'/tmp/me'); from cmp import *
seed=0; ok=bad=0
def T1(name,files,args,keys,want,cu=None,ram=1600,shot=0,f=None):
    global ok,bad
    s=M(files,ram=ram); s.e.type('mcedit %s\n'%args,gap=5); s.e.w(100); s.idle(); m=''
    try:
        for k in keys: 
            E(s,[k]); s.idle()
        t=s.st()
        if t is None: got='(closed)'
        else: got=s.text(t).decode('latin1')
        if shot: s.shot('/tmp/me/f_%s.png'%name)
        if f: s.e.w(100); s.e.close()
        g2=got if f is None else (s.get(f) or b'(none)').decode('latin1')
        good=(want is None or g2==want) and (cu is None or t['cu']==cu)
    except Exception as x: good=False; g2=repr(x); t=None
    print(name,'ok' if good else 'BAD got %r cu %s want %r %s'%(g2[:300],t and t['cu'],repr(want)[:80],s.d),flush=True); s.shot('/tmp/me/f_%s.png'%name) if not good and not f else 0
    f or s.e.close()
A='alma korte\nszilva alma\n  barack\nalma\n'
J=[
('repl1',{'t.txt':A.encode()},'t.txt',['{F4}alma{TAB}dio\n','\n','s','a','\n'],A.replace('alma','dio',1).replace('barack\nalma','barack\ndio')),
('replre',{'t.txt':b'a12b a3b\nxa45by\n'},'t.txt',['{F4}a([0-9]+)b{TAB}<\\1>{TAB}{TAB} \n','a','\n'],'<12> <3>\nx<45>y\n'),
('replback',{'t.txt':A.encode()},'t.txt',['{ESC}>','{F4}alma{TAB}X{TAB}{TAB}{TAB}{TAB}{TAB}{TAB} \n','\n','a','\n'],A.replace('alma','X')),
('replsel',{'t.txt':A.encode()},'t.txt',['{DOWN}{S-DOWN}','{F4}a{TAB}#{TAB}{TAB}{TAB}{TAB}{TAB}{TAB}{TAB} \n','a','\n'],'alma korte\nszilv# #lm#\n  barack\nalma\n'),
('replword',{'t.txt':b'al alma al al.\n'},'t.txt',['{F4}al{TAB}X{TAB}{TAB}{TAB}{TAB}{TAB}{TAB}{TAB}{TAB} \n','a','\n'],'X alma X X.\n'),
('replcase',{'t.txt':b'Al al AL\n'},'t.txt',['{F4}al{TAB}x{TAB}{TAB}{TAB}{TAB}{TAB} \n','a','\n'],'Al x AL\n'),
('hex',{'t.txt':b'abcABC\n'},'t.txt',['{F7}41 42{TAB}{TAB}{TAB} \n'],None,3),
('wild',{'t.txt':b'one two three\n'},'t.txt',['{F7}t*r{TAB}{TAB}{TAB}{TAB} \n'],None,4),
('undorepl',{'t.txt':A.encode()},'t.txt',['{F4}alma{TAB}dio\n','a','\n','{C-u}'],A),
('blkfile',{'t.txt':A.encode()},'t.txt',['{S-DOWN}','{C-f}ki.txt\n'],'alma korte\n',None,1600,0,'ki.txt'),
('insfile',{'t.txt':A.encode(),'b.txt':b'XYZ\n'},'t.txt',['{DOWN}','{S-F5}b.txt\n'],'alma korte\nXYZ\nszilva alma\n  barack\nalma\n'),
('sort',{'t.txt':b'c\na\nb\nzz\n'},'t.txt',['{F3}{DOWN}{DOWN}{DOWN}{F3}','{ESC}t','\n'],'a\nb\nc\nzz\n'),
('sortr',{'t.txt':b'c\na\nb\nzz\n'},'t.txt',['{F3}{DOWN}{DOWN}{DOWN}{F3}','{ESC}t','-r\n'],'c\nb\na\nzz\n'),
('ext',{'t.txt':b'c\n'},'t.txt',['{ESC}u','echo hello; echo w\n'],'hello\nw\nc\n'),
('compl',{'t.txt':b'number numeric nu\nn'},'t.txt',['{ESC}>{END}' if 0 else '{ESC}>',('RIGHT',ALT),'um','{ESC}{TAB}','{DOWN}\n'],'number numeric nu\nnumeric'),
('decl',{'t.asm':b' call foo\n ret\nfoo: ld a,1\n ret\n'},'t.asm',['{C-RIGHT}{C-RIGHT}','{ESC}\n'],None,15),
('declback',{'t.asm':b' call foo\n ret\nfoo: ld a,1\n ret\n'},'t.asm',['{C-RIGHT}{C-RIGHT}','{ESC}\n','{ESC}-'],None,None),
('macro',{'t.txt':b'a\nb\nc\n'},'t.txt',['{C-r}','x{DOWN}','{C-r}','{C-t}','{C-t}'],'xa\nbx\nc\n'),
('crlf',{'t.txt':b'a\r\nb\r\n'},'t.txt',['x','{F2}\n'],'xa\r\nb\r\n',None,1600,0,'t.txt'),
('crmix',{'t.txt':b'a\r\nb\n'},'t.txt',['x','{F2}\n'],'xa\r\nb\n',None,1600,0,'t.txt'),
('saveas',{'t.txt':b'ab\n'},'t.txt',['{ESC}{F2}','uj.txt\n'],'ab\n',None,1600,0,'uj.txt'),
('saveascr',{'t.txt':b'ab\nc'},'t.txt',['{ESC}{F2}','uj.txt{TAB}{TAB}{TAB} \n'],'ab\r\nc',None,1600,0,'uj.txt'),
('new',{'t.txt':b'ab\n'},'',['abc','{F2}','uj.txt\n'],'abc',None,1600,0,'uj.txt'),
('quit',{'t.txt':b'ab\n'},'t.txt',['x','{F10}' if 0 else '{S-F2}','y'],'xab\n',None,1600,0,'t.txt'),
('quitn',{'t.txt':b'ab\n'},'t.txt',['x','{ESC}{ESC}','n'],'ab\n',None,1600,0,'t.txt'),
('line',{'t.txt':b'ab\ncd\nef\n'},'t.txt:3',[],None,6),
('line2',{'t.txt':b'ab\ncd\nef\n'},'+2 t.txt',[],None,3),
('two',{'t.txt':b'ab\n','u.txt':b'uuu\n'},'t.txt u.txt',['1','{ESC}w','2'],'2ab\n'),
('lit',{'t.txt':b'ab\n'},'t.txt',['{C-q}{TAB}'],'\tab\n'),
('esc',{'t.txt':b'ab\n'},'t.txt',['{C-q}{ESC}'],'\x1bab\n'),
('bracket',{'t.txt':b'a(b(c)d)e\n'},'t.txt',['{RIGHT}','{ESC}b'],None,7),
('wrap',{'t.txt':b''},'t.txt',['{S-F1}og','{DOWN} \n','aaaaaaaaa '*8+'bbbb cc'],'aaaaaaaaa aaaaaaaaa aaaaaaaaa aaaaaaaaa aaaaaaaaa aaaaaaaaa aaaaaaaaa\naaaaaaaaa bbbb cc'),
('wrap2',{'t.txt':b''},'t.txt',['{S-F1}og','{DOWN}{DOWN} \n','aaaaaaaaa '*8+'bbbb cc'],None),
('date',{'t.txt':b''},'t.txt',['{S-F1}rd'],None),
('col',{'t.txt':b'abcdef\nghijkl\nmnopqr\n'},'t.txt',['{RIGHT}','{ESC}{RIGHT}','{ESC}{RIGHT}','{ESC}{DOWN}','{F8}'],'adef\ngjkl\nmnopqr\n'),
('colmove',{'t.txt':b'abcdef\nghijkl\nmnopqr\n'},'t.txt',['{RIGHT}','{ESC}{RIGHT}','{ESC}{RIGHT}','{ESC}{DOWN}',('RIGHT',ALT),'{F6}'],'adef\ngjklbc\nmnophiqr\n'),
('colclip',{'t.txt':b'abcdef\nghijkl\nmnopqr\n'},'t.txt',['{RIGHT}','{ESC}{RIGHT}','{ESC}{RIGHT}','{ESC}{DOWN}','{C-INS}','{ESC}<',('LEFT',ALT),'{S-INS}'],'bcabcdef\nhighijkl\nmnopqr\n'),
]
if __name__=='__main__':
    k=int(sys.argv[1]); n=int(sys.argv[2]); sel=sys.argv[3].split(',') if len(sys.argv)>3 else None
    for i,j in enumerate(J):
        if (sel and j[0] in sel) or (not sel and i%n==k): T1(*j)
