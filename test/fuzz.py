import random,subprocess,sys,os,tempfile,shutil
H='/root/w/bash'; seed0=int(sys.argv[1]); N=int(sys.argv[2]); kinds=sys.argv[3].split(',') if len(sys.argv)>3 else None
R=random
W=['a','foo','bar baz','x.txt','*.txt','','a=b','12','-n','007','A:B:C','héj','  sp  ','tab\there','q"q',"it's",'\\','$x','[ab]','{','}','~','#h','a/b/c.d.e','!','-','--','%d','100%']
V=['a','b','c','d']
def lit():
    w=R.choice(W); k=R.randrange(3)
    if k==0: return "'"+w.replace("'","'\\''")+"'"
    if k==1: return '"'+w.replace('\\','\\\\').replace('"','\\"').replace('$','\\$').replace('!','!')+'"'
    return ''.join('\\'+ch if ch in ' \t"\'\\$*[]{}~#!&;|<>()=' else ch for ch in w) or "''"
def pat(): return R.choice(['*','?','a*','*a','*.','.*','[a-c]','[!a]','*[0-9]','??','*:','/*','*/','o','b*z','[[:alpha:]]','[[:space:]]*','"*"',"'?'",'\\*','$b','*b*','%%'[:1],'[]a]','[a-]'])
def num(d=0):
    k=R.randrange(12 if d<3 else 3)
    if k<2: return str(R.randrange(0,60))
    if k==2: return R.choice(['i','j','n','0x1F','010','2#101','$i','${n}'])
    o=lambda:num(d+1)
    if k==3: return '('+o()+')'
    if k==4: return R.choice(['-','~','!','+'])+' '+o()
    if k==5: return '%s ? %s : %s'%(o(),o(),o()) if d==0 else '(%s ? %s : %s)'%(o(),o(),o())
    if k==6: return R.choice(['i++','++j','n--','--i','(i+=%s)'%o(),'(j=%s)'%o(),'(n-=2)','(i,j)'])
    if k==7: return '%s %s %s'%(o(),R.choice(['<<','>>']),R.randrange(0,5))
    if k==8: return '%s %s %d'%(o(),R.choice(['/','%']),R.randrange(1,9))
    if k==9: return '%s ** %d'%(R.randrange(0,6),R.randrange(0,5))
    return '%s %s %s'%(o(),R.choice(['+','-','*','<','>','<=','>=','==','!=','&','|','^','&&','||','+','-']),o())
def exp():
    v=R.choice(V); k=R.randrange(22)
    if k==0: return '${%s%s%s}'%(v,R.choice([':-','-',':+','+',':=','=']),R.choice(['z','x y','"p q"',"$c",'"$d"','','${b:-k}']))
    if k==1: return '${%s%s%s}'%(v,R.choice(['#','##','%','%%']),pat())
    if k==2: return '${%s%s%s/%s}'%(v,R.choice(['/','//','/#','/%']),pat().replace('/','\\/'),R.choice(['X','','[&]' if 0 else 'yy','$c','"$c"','\\/']))
    if k==3: return '${%s:%s}'%(v,R.choice(['1','2',' -2','0:1','1:3','1:-1',' -3:2','i','i:2','$i:1','9']))
    if k==4: return '${#%s}'%v
    if k==5: return '${%s%s}'%(v,R.choice(['^','^^',',',',,']))
    if k==6: return '$((%s))'%num(1)
    if k==7: return '$(echo %s)'%word(1)
    if k==8: return '${arr[%s]}'%R.choice(['0','1','2','-1','i','$i','1+1','9'])
    if k==9: return R.choice(['${arr[@]}','${arr[*]}','${#arr[@]}','${!arr[@]}','${arr[@]:1}','${arr[@]:1:1}','${#arr[1]}','${arr[@]/a/Z}','${arr[*]#?}','${arr[@]%%?}','${arr[@]^^}'])
    if k==10: return R.choice(['$#','$1','$2','$@','$*','${@:2}','${*:1:1}','$?','${10}','${#@}','${1:-u}'])
    if k==11: return '${!r}'
    if k==12: return '`echo %s`'%R.choice(['x','"a  b"','$a','"$b"',"'q'"])
    if k==13: return '${m[%s]}'%R.choice(['k','"k k"','$a','zz'])
    return '$'+v if k&1 else '${%s}'%v
def word(d=0):
    s=''
    for _ in range(R.choice([1,1,1,2,2,3])):
        k=R.randrange(8)
        if k<2: s+=lit()
        elif k<5 and d<2: s+='"'+R.choice(['','a ','-'])+exp()+R.choice(['',' z','.'])+'"'
        elif k<7 and d<2: s+=exp()
        else: s+=R.choice(['a','{a,b}','x{1..3}','{b..e}','{3..1}','{01..03}','{a,{b,c}}y','t.*','*.txt','$\'\\t\\x41\'','~nouser','{a}','a,b','{x,}'])
    return s
def cond(d=0):
    k=R.randrange(9)
    if k==0: return '[ %s = %s ]'%('"%s"'%exp0(),'"%s"'%exp0())
    if k==1: return '[[ %s == %s ]]'%(exp(),pat())
    if k==2: return '[[ %s != %s ]]'%('$'+R.choice(V),pat())
    if k==3: return '(( %s ))'%num(1)
    if k==4: return '[ %s %s %s ]'%(R.randrange(9),R.choice(['-eq','-ne','-lt','-gt','-le','-ge']),R.choice(['$i','$j','4']))
    if k==5: return '[ %s "%s" ]'%(R.choice(['-n','-z']),exp0())
    if k==6: return '[[ $%s =~ %s ]]'%(R.choice(V),R.choice(['^a','b$','^[a-z]+$','(.)(.)','o{2}','a|b','[0-9]+','^$','^(.*)\\.(.*)$']))
    if k==7 and d<2: return '! '+cond(d+1)
    if d<2: return cond(d+1)+R.choice([' && ',' || '])+cond(d+1)
    return R.choice(['true','false'])
def exp0():
    while 1:
        e=exp()
        if '"' not in e and "'" not in e: return e
def cmd(d=0):
    k=R.randrange(24 if d<3 else 7)
    ind='\n'
    if k<4: return 'p '+' '.join(word() for _ in range(R.randrange(1,4)))
    if k==4: return '%s=%s'%(R.choice(V),word())
    if k==5: return R.choice(['i','j','n'])+'=$(( %s ))'%num(1)
    if k==6: return 'echo "%s"'%exp0()
    if k in(7,8): return 'if %s; then\n%s\nelif %s; then\n%s\nelse\n%s\nfi'%(cond(),block(d+1),cond(),block(d+1),block(d+1))
    if k in(9,10): return 'for %s in %s; do\n%s\n%s\ndone'%(R.choice(['a','b','v']),' '.join(word() for _ in range(R.randrange(1,3))),block(d+1),R.choice(['','break','continue','[ $i -gt 5 ] && break','p "$v"']))
    if k==11: return 'case %s in\n%s) %s;;\n%s|%s) %s%s\n*) p dflt;;\nesac'%(word(),pat(),block(d+1),pat(),pat(),block(d+1),R.choice([';;',';&',';;&']))
    if k==12: return 'k%d=0; while [ $((k%d++)) -lt %d ]; do\n%s\ndone'%(d,d,R.randrange(1,4),block(d+1))
    if k==13: return '(%s)'%block(d+1)
    if k==14: return '{ %s; } | %s'%(block(d+1),R.choice(['cat','wc -l','sort','tr a-z A-Z','sed "s/a/<&>/g"','while read -r x y; do p "$x" "$y"; done','head -2','uniq -c | sed "s/^ *//"']))
    if k==15: return 'IFS=%s; p %s; IFS=$OI'%(R.choice([':','","',"''",'" :"','a']),' '.join(R.choice([exp,word])() for _ in range(2)))
    if k==16: return 'arr%s'%R.choice(['=(%s)'%word(),'+=(%s)'%word(),'[%d]=%s'%(R.randrange(5),word()),'[i%4]=q','[1]+=z'])
    if k==17: return 'set -- %s'%' '.join(word() for _ in range(2))
    if k==18: return 'f() { local a=%s; %s; return %d; }; f %s; p $? "$a"'%(word(),block(d+1),R.randrange(4),word())
    if k==19: return 'read %s %s <<< %s; p "$a" "$b"'%(R.choice(['','-r','-r']),R.choice(['a','a b','a b c']),word())
    if k==20: return 'cat <<%s\nx %s y\n$a `echo z` \\$b\nE'%(R.choice(['E',"'E'",'"E"']),exp0())
    if k==21: return 'printf "%s\\n" %s'%(R.choice(['%s','[%5s]','[%-6s]','%03d','%x','%q','%c','%.2s','%b','%s-%s','%%','%+d','%o','%X|%i']),word() if R.random()<.6 else str(R.randrange(-50,300)))
    if k==22: return 'unset %s'%R.choice(V+['arr[1]','m[k]'])
    if k==23: return cond()+R.choice([' && ',' || '])+cmd(3)
def block(d): return '\n'.join(cmd(d) for _ in range(R.choice([1,1,2])))
def shell():
    return 'p() { printf "<%%s>" "$@"; echo; }\nOI=$IFS; i=%d j=%d n=%d r=b\na=%s b=%s c=%s\narr=(%s %s %s)\ndeclare -A m; m[k]=v1; m["k k"]="v 2"\nset -- one "two 2" three\n%s\np "$a" "$b" "$c" "$d" $i $j $n "${arr[@]}"'%(R.randrange(9),R.randrange(9),R.randrange(20),lit(),lit(),lit(),lit(),lit(),lit(),block(0)+'\n'+block(0)+'\n'+block(0))
# text tools
def data(): return "printf %b "+"'"+''.join(' '.join(R.choice(['foo','bar','a','b','ab','aab','12','7','-3','x:y','Foo','3.5','','zz','hello','a.b','100']) for _ in range(R.randrange(0,5)))+R.choice(['\\n','\\n','\\n','\\n','']) for _ in range(R.randrange(1,9)))+"\\n'"
def re_(b=True):
    return ''.join(R.choice(['a','b','o','.','[a-f]','[^a]','[0-9]','x','l','.*','a*','^' if 0 else '',' ','[[:digit:]]','\\.','o\\{2\\}' if b else 'o{2}','\\(a\\)' if b else '(a|b)','b*','\\w' if 0 else 'f']) for _ in range(R.randrange(1,4)))
def rex(b=True): return R.choice(['^','','','',''])+re_(b)+R.choice(['$','','','',''])
def addr(): return R.choice(['','','%d'%R.randrange(1,5),'$','/%s/'%(rex()),'%d,%d'%(R.randrange(1,4),R.randrange(1,6)),'/%s/,/%s/'%(rex(),rex()),'%d,/%s/'%(R.randrange(1,3),rex()),'1~2','%d!'%R.randrange(1,4),'/%s/!'%rex(),'2,$','/%s/,+1'%rex()])
def sedc():
    k=R.randrange(16)
    if k<6: return addr()+'s/%s/%s/%s'%(rex(),R.choice(['X','<&>','','[&&]','\\n','q\\&']),R.choice(['','g','2','p','gI','i','2g']))
    return addr()+R.choice(['d','p','=','y/abc/xyz/','q','n','N','h','H','G','x','D','P','g','a\\\nQQ' ,'i\\\nII','c\\\nCC','{p;p}','{s/a/b/;h;x}','l'])
def tool():
    k=R.randrange(16)
    if k<5: c="sed %s'%s'"%(R.choice(['','-n ','-n ','']),'\n'.join(sedc() for _ in range(R.choice([1,1,2,3]))))
    elif k<8: 
        e=R.random()<.4
        c="grep %s '%s'"%(R.choice(['','-v','-c','-n','-i','-o','-w','-x','-in','-vc','-on','-q','-A1','-B1','-C1','-m2','-m1 -A1','-nv'])+(' -E' if e else ''),rex(not e))
    elif k==8: c='sort %s'%R.choice(['','-r','-n','-u','-nr','-k2','-k2n','-k2,2 -k1,1','-t: -k2','-f','-nu','-k1,1r -s','-b -k2'])
    elif k==9: c="tr %s"%R.choice(["a-z A-Z","-d ab","-s ' '","-s ab xy","'[:lower:]' '[:upper:]'","-cd 'a-z\\n'","a-c x","-dc '0-9\\n'","-s '\\n'","'\\n' ' '","-c 'a-z\\n' _","-ds ab o"])
    elif k==10: c="cut %s"%R.choice(["-c1-3","-c2","-d' ' -f1","-d' ' -f2-","-d: -f2","-d' ' -f1,3","-c-2","-d' ' -f2 -s","-c3-","-d' ' -f-2"])
    elif k==11: c=R.choice(['uniq','uniq -c','uniq -d','uniq -u','uniq -i','sort | uniq -c','sort | uniq -dc'])
    elif k==12: c=R.choice(['wc','wc -l','wc -w','wc -c','head -n %d','tail -n %d','head -n -%d','tail -n +%d','head -c %d','tail -c %d','nl','nl -ba','tac','rev','fold -w 5','paste - -','paste -sd,','cat -n','cat -A','cat -b','cat -s','cat -E']).replace('%d',str(R.randrange(1,6)))
    elif k==13: c='sort > s1; %s | sort > s2; %s s1 s2'%(data(),R.choice(['comm','comm -12','comm -3','join','diff','cmp','paste','cat','join -v1','diff -u s1 s2 | tail -n +3; true']))
    else: c="awk '%s'"%awk()
    return data()+' | '+c+'\necho "st ${PIPESTATUS[*]}"' if 'uniq -' not in c or 1 else c
def aex(d=0):
    k=R.randrange(14 if d<3 else 5)
    if k==0: return str(R.choice([0,1,2,3,7,10,2.5]))
    if k==1: return '$%d'%R.randrange(0,5)
    if k==2: return R.choice(['NR','NF','$NF','x','y','n','""','"a b"','"3x"','$(NF-0)'])
    if k in(3,4): return R.choice(['s','x','y'])
    o=lambda:aex(d+1)
    if k==5: return '(%s %s %s)'%(o(),R.choice(['+','-','*']),o())
    if k==6: return '(%s %s)'%(o(),o())
    if k==7: return '(%s %s %s)'%(o(),R.choice(['<','>','==','!=','<=','>=','&&','||']),o())
    if k==8: return R.choice(['length(%s)','toupper(%s)','int(%s)','-(%s)','!(%s)','length(%s)'])%o()
    if k==9: return 'substr(%s,%s,%s)'%(o(),R.randrange(-1,4),R.randrange(0,5))
    if k==10: return 'index(%s,%s)'%(o(),R.choice(['"a"','"o"','$1']))
    if k==11: return '(%s ? %s : %s)'%(o(),o(),o())
    if k==12: return R.choice(['x++','++y','(x+=2)','n--','(y=$1)','A[$1]++','A[x]','($1 in A)'])
    if k==13: return '(%s ~ /%s/)'%(o(),rex(False))
def ast(d=0):
    k=R.randrange(16 if d<2 else 5)
    if k<4: return 'print '+R.choice([aex(),aex()+', '+aex()])
    if k==4: return R.choice(['x','y','s'])+R.choice([' = ',' += ',' = '])+aex()
    if k==5: return 'if (%s) { %s } else { %s }'%(aex(),ast(d+1),ast(d+1))
    if k==6: return 'for (i=1;i<=NF;i++) { %s }'%R.choice(['s = s $i','print i, $i','A[$i]++','if ($i ~ /a/) break'])
    if k==7: return 'sub(/%s/, "%s"); print'%(rex(False),R.choice(['X','<&>','']))
    if k==8: return 'n = gsub(/%s/, "%s", $%d); print n, $0'%(rex(False),R.choice(['X','<&>','','\\\\&']),R.randrange(0,3))
    if k==9: return 'n = split($0, B%s); print n, B[1], B[n]'%R.choice(['',', "o"',', /[a ]/',', " "'])
    if k==10: return '$%d = %s; print; print NF'%(R.randrange(1,6),aex())
    if k==11: return 'printf "%s|%s\\n", %s, %s'%(R.choice(['%s','%5s','%-5s','%d','%05.1f','%x','%c','%.3s','%i','%5d']),R.choice(['%s','%d','%.2f','%e','%g']),aex(),aex())
    if k==12: return 'if (match($0, /%s/)) print RSTART, RLENGTH'%rex(False)
    if k==13: return 'i = 0; while (i++ < 3) { %s; %s }'%(ast(2),R.choice(['if (i==2) continue','','if (i>1) break']))
    if k==14: return R.choice(['next','NF = 2; print','OFS = "-"; $1 = $1; print','exit 3','getline; print','print > "/dev/stderr"','delete A[$1]'])
    return '{ %s; %s }'%(ast(d+1),ast(d+1))
def awk():
    s=''
    if R.random()<.3: s+='BEGIN { %s }\n'%R.choice(['FS=":"','OFS=":"','x=5','FS="o"','FS="[ab]"','ORS="|\\n"','print "beg"','RS=""'])
    for _ in range(R.choice([1,1,2])): s+=R.choice(['','','NR==2 ','/%s/ '%rex(False),'$1 > 5 ','NR%2 ','/a/,/b/ ','!/a/ '])+'{ %s }\n'%'; '.join(ast() for _ in range(R.choice([1,2])))
    if R.random()<.5: s+='END { %s }'%R.choice(['print NR, x, y','print s','for (k in A) c++; print c+0','print $0'])
    return s.replace("'","")
def arith():
    return 'i=3 j=4 n=9\n'+'\n'.join('echo $((%s)) $i $j $n'%num() for _ in range(6))
K={'sh':shell,'tool':tool,'ar':arith}
bad=0;st={}
def one(sd):
    R.seed(sd); k=R.choice(kinds or ['sh','sh','tool','ar']); c=K[k](); r=[]
    for sh in (['bash','-O','lastpipe'],[H+'/hostbash','--leak']):
        d=tempfile.mkdtemp(dir='/dev/shm'); w=d+'/w'; os.mkdir(w)
        open(d+'/T.sh','w').write(c+'\n')
        for f in ('x.txt','t.1','a b.txt'): open(w+'/'+f,'w').write(f+'\n')
        try: p=subprocess.run(sh+['../T.sh'],cwd=w,capture_output=True,timeout=8,env={'PATH':'/usr/bin:/bin','HOME':'/root','LC_ALL':'C'},stdin=subprocess.DEVNULL); r.append((b'\n'.join(l for l in p.stdout.split(b'\n') if l[:6]!=b'bash: '),p.returncode,p.stderr))
        except subprocess.TimeoutExpired: r.append((b'TIMEOUT',99,b''))
        shutil.rmtree(d)
    return k,c,r
for sd in range(seed0,seed0+N):
    k,c,r=one(sd)
    crash=r[1][1]<0 or (b'LEAK' in r[1][0] and not r[0][2]) or r[1][1]==99 and r[0][1]!=99
    if r[0][:2]!=r[1][:2] or crash:
        bad+=1
        if '-q' not in sys.argv: 
            a=r[0][0].decode('latin1').split('\n'); b=r[1][0].decode('latin1').split('\n')
            i=next((i for i in range(min(len(a),len(b))) if a[i]!=b[i]),min(len(a),len(b)))
            print('=== %d %s st %d %d line %d\n%s\n B: %s\n O: %s\n eB %s\n eO %s'%(sd,k,r[0][1],r[1][1],i+1,c if len(sys.argv)>4 else '',a[i:i+2],b[i:i+2],r[0][2].decode('latin1')[:300],r[1][2].decode('latin1')[:300]))
print('N',N,'bad',bad)
