"""gen.py SEED N: scripts for the rewritten commands (format of epdiff.py)"""
import random,sys
r=random.Random(int(sys.argv[1])); N=int(sys.argv[2]); R=r.randint; C=r.choice
W=['-x','-e','--','a','b c','-n','','*','--x','-','0','-1','7']
q=lambda s:"'%s'"%s
def setup(): return "printf 'alpha\\nbeta\\n-x dash\\n-e two\\n\\nalpha beta\\n' >-x; cp ./-x f1; seq %d | tr '\\n' %s >long; echo >>long; seq 3 >>long"%(R(200,900),q(C([' ',',','x'])))
def dash():
    return C([lambda:"cat -- -x",lambda:"grep -- -x -x",lambda:"grep -c -- -e f1",lambda:"grep -n -- %s f1"%C(['-x','alpha','-e']),lambda:"head -n %d -- -x"%R(1,5),lambda:"tail -n %d -- -x f1"%R(1,3),
     lambda:"wc -l <f1 | tr -d ' '",lambda:"sort -r -- -x",lambda:"cp -- -x -y; cat ./-y; rm -- -y; ls ./-y 2>/dev/null; echo $?",lambda:"sed -- s/a/A/ -x",lambda:"sed -n -- 2p -x",lambda:"sed -e 1d -- -x",lambda:"cut -c%d- -- -x"%R(1,4),
     lambda:"echo a-x | tr -- -x +y",lambda:"echo aabb | tr -d -- a",lambda:"set -- %s %s %s; echo $# \"$1\" \"$2\"; shift; echo \"$@\""%tuple(q(C(W)) for _ in 'abc'),lambda:"printf -- %s"%q('-%s\\n')+" "+q(C(W)),lambda:"echo -- %s"%q(C(W)),lambda:"test -- = -- && echo eq",
     lambda:"seq -- -2 2",lambda:"f(){ echo f $# \"$@\"; }; f -- %s"%q(C(W)),lambda:"mkdir -- -d; cd -- -d && echo in; cd ..; rmdir -- -d",lambda:"rm -f -- -zz; echo $?",lambda:"uniq -- f1",lambda:"cmp -- -x f1; echo $?",lambda:"diff -- -x f1; echo $?",
     lambda:"for i in -- -x; do echo \"$i\"; done",lambda:"ls -- -x | tr -d ./",lambda:"grep -A 1 -- -x f1",lambda:"grep -e alpha -- -x",lambda:"basename -- a/-b",lambda:"dirname -- /a/b",lambda:"command -- echo hi",lambda:"eval -- echo ho",lambda:"expr 5 + 2",lambda:"unset -- v; echo \"[$v]\"",lambda:"read -r -- v w <f1; echo $v",lambda:"tee -- -q <f1 | wc -l; rm -- -q",lambda:"touch -- -t; ls -- -t | tr -d ./; rm -- -t",lambda:"xargs -- echo Z <f1 2>/dev/null | head -n 1"])()
def expr():
    a=C(['abcdef','lengthy','ind','sub','x','lis','s','12','hello world','l'])
    return C([lambda:"expr length %s"%q(a),lambda:"expr index %s %s"%(q(a),q(C(['c','xyz','l','d2']))),lambda:"expr substr %s %d %d"%(q(a),R(-1,6),R(-1,9)),lambda:"expr %s : %s"%(q(a),q(C(['.*','\\(..\\)','[a-c]*','x']))),lambda:"expr %d %s %d"%(R(-9,99),q(C('+-*/%<>=')),R(1,9)),
     lambda:"expr length %s + %d"%(q('abc'),R(1,9)),lambda:"expr %s %s %s"%(q(C(['','0','a','1'])),q(C('|&=')),q(C(['','0','a','1']))),lambda:"expr \\( %d + %d \\) \\* %d"%(R(1,9),R(1,9),R(1,9)),lambda:"expr index abc \\( bc \\)",lambda:"expr %s"%q(C(['lis','s','(x','']))])()+"; echo $?"
def prt():
    return C([lambda:"printf '%%%d%s|' %s | wc -c"%(R(1,C([30,900,4000])),C('sd'),R(0,999)),lambda:"printf '%%-%ds|\\n' %s | cut -c1-9"%(R(1,2000),q('ab')),lambda:"printf '%%%dd|%%s\\n' 5 a 6 b | tr -d ' '"%R(1,700),lambda:"printf -v v '%%%ds' x; echo ${#v}"%R(1,900),lambda:"printf '%%b|' 'a\\tb\\c' zz; echo",lambda:"printf '%%0%dd\\n' 42 | cut -c1-20"%R(1,300),lambda:"printf '%%*d|%%.3s|%%x\\n' %d 7 abcdef 255"%R(1,9),
     lambda:"printf '%%s-' $(seq %d) | tail -c 30; echo"%R(1,300)])()
def tr():
    S=['a-c','\\055x','[:lower:]','\\n','a\\-c','0-9','\\141-\\143','xyz','[:upper:]','\\\\n','\\x','a']
    S=[s for s in S if s!='\\x']; a,b=C(S),C(S)
    if a in('[:lower:]','[:upper:]') or b in('[:lower:]','[:upper:]'): a,b='[:lower:]','[:upper:]'
    return C([lambda:"printf 'a-b\\\\c x1n9\\nAbz\\n' | tr %s %s"%(q(a),q(b)),lambda:"printf 'a-b\\\\c xx119\\nAbz\\n' | tr -d %s"%q(a),lambda:"printf 'aab--cc  xx\\n\\n' | tr -s %s"%q(C([a,'a-c -'])),lambda:"cat long | tr -c '0-9\\n' %s | tail -c 40"%q(C(['_',' ']))])()
def lng():
    n=C([R(1,30),R(200,500),R(500,2500)])
    return C([lambda:"cut -c%d-%d long | tail -n 4"%(n,n+R(0,40)),lambda:"cut -c%d long f1"%n,lambda:"grep -c %d long"%R(1,99),lambda:"grep -o '%d.%d' long | head -n 3"%(R(1,99),R(1,99)),lambda:"grep -vc 9 long f1",lambda:"grep -l %d long f1"%n,lambda:"grep -q %d long; echo $?"%n,lambda:"grep -n '^[12]$' long",lambda:"wc -c <long | tr -d ' '",lambda:"cmp long f1 | wc -l | tr -d ' '",lambda:"cmp -s long <long; echo $?",lambda:"cmp - f1 <f1; echo $?",lambda:"cmp f1 <f1; echo $?",
     lambda:"paste -d%s f1 long | tail -n 3 | cut -c1-30"%C([',','\\;']),lambda:"paste -s -d+ f1",lambda:"paste - - <f1",lambda:"paste f1 f1 - <long | tail -n 3",lambda:"sed 's/1/<&>/%d' long | tail -c 50"%R(1,20),lambda:"fold -w %d long | tail -n 3"%R(5,80),lambda:"rev f1",lambda:"tac f1",lambda:"nl f1"])()
def tst():
    return C([lambda:"v%d=(a b); [ -v v%d ]; echo $?"%(R(1,2),R(1,2)),lambda:"a=(1 '' 3); for k in 0 1 2 3; do [[ -v a[$k] ]]; echo -n $?; done; echo",lambda:"declare -A m; m[k]=1; [[ -v m[%s] ]]; echo $?"%C('kj'),lambda:"[ f1 -ef ./f1 ]; [ f1 -ef f1 ]; echo $?",lambda:"[ f1 -nt none ]; echo $?; [ none -ot f1 ]; echo $?; [ none -nt f1 ]; echo $?",lambda:"[[ abc < abd && -z '' ]]; echo $?",lambda:"[ -v nix ]; echo $?",lambda:"[ \"$z\" ]; echo $?",
     lambda:"[[ %s =~ ^(a+)+(b|c)?$ ]]; echo $? ${BASH_REMATCH[1]}"%('a'*R(1,40)+C(['','b','d']))])()
def longline():
    k=R(8,60); s=[]
    for i in range(k): s.append(C(["x%d=%s"%(i%9,'k'*R(1,60)),"[ %d = %d ] && echo m%d"%(R(1,3),R(1,3),i),"case %d in 1) echo one;; 2) echo two;; *) :;; esac"%R(1,3),"for i in 1 2; do echo -n $i; done","echo ${#x%d}"%R(0,8),"{ false || echo F; }","(echo s%d)"%i,"g(){ echo g $1; }","g %d 2>/dev/null"%i,"y=$(echo %d); echo $y"%i,"if [ -n \"$y\" ]; then echo Y; else echo N; fi","echo 'quo;ted ; %d'"%i,"cat <<<'%s'"%('h'*R(1,50))]))
    return '; '.join(s)
def big(): return "; ".join(["b=$(seq %d)"%R(500,900)]*C([0,1])+["b=$(seq %d); echo ${#b}"%R(100,700),"c=$b; b=; echo ${#c}","c=; unset b"][:R(1,3)])
K=[dash,dash,expr,prt,tr,lng,lng,tst,longline,big]
def case():
    L=[setup()]
    for _ in range(R(7,13)): L.append(C(K)())
    if r.random()<.2: L.insert(R(1,len(L)),'set -e')
    return '\n'.join(L)
print('\n###\n'.join(case() for _ in range(N)))
