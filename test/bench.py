import sys,re,os,time,tempfile,subprocess
# bench.py RAM [name...]: how long the commands take (EPHX = the emulator with the SD card, IMG = a card image with BASH.COM, /sok = 180 files, /demo)
T0=os.path.dirname(os.path.abspath(__file__)); H=os.environ.get('BB',os.path.dirname(T0)); sys.path.insert(0,T0)
from ep import *
ram=int(sys.argv[1]); only=sys.argv[2:] 
d=tempfile.mkdtemp(dir='/tmp/sp'); subprocess.run(['cp','--sparse=always',os.environ['IMG'],d+'/sd.img']); I=d+'/sd.img@@1048576'
S='/tmp/sp/f'; os.makedirs(S,exist_ok=True)
if not os.path.exists(S+'/BIG.TXT'):
    import random; r=random.Random(5); W=[''.join(r.choice('abcdefghijklmnoprstuvz') for _ in range(r.randrange(2,9))) for _ in range(900)]
    open(S+'/BIG.TXT','w').write(''.join('%d %s\n'%(i,' '.join(r.choice(W) for _ in range(r.randrange(3,10)))) for i in range(2400)))
    open(S+'/S.TXT','w').write(''.join('%s %d %s\n'%(r.choice(W),r.randrange(9999),r.choice(W)) for i in range(800)))
    open(S+'/L.SH','w').write('i=0; while [ $i -lt 500 ]; do i=$((i+1)); done; echo $i\n')
    open(S+'/F.SH','w').write('f() { local a=$1; r=$((a*2)); }\nfor i in {1..300}; do f $i; done; echo $r\n')
    open(S+'/V.SH','w').write('s=\nfor i in {1..200}; do s=${s}ab$i; t=${s#ab}; u=${#s}; done; echo $u\n')
    open(S+'/C.SH','w').write('for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do x=$(echo $i | tr 0-9 a-j); done; echo $x\n')
    open(S+'/R.SH','w').write('n=0; while read a b; do n=$((n+a)); done < s2.txt; echo $n\n'); open(S+'/S2.TXT','w').write(''.join('%d sor\n'%i for i in range(300)))
subprocess.run('mmd -i %s ::B; mcopy -o -i %s %s/build/BASH.COM ::; mcopy -o -i %s %s/* ::B'%(I,I,H,I,S),shell=True)
os.environ['EP_SD']=d+'/sd.img'
sym={m[2]:int(m[1],16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)',open(H+'/build/bash.map').read(),re.M)}
e=Emu(d,ram,fio=False)
def ed(): return e.speek(e.dseg,sym['_ed_on']&0x3FFF,1)==[1] and not (e.speek(e.dseg,sym['_mc_on']&0x3FFF,1)==[1])
def wt(t,lim=9000):
    n=0; q=0
    while n<lim:
        e.w(1); n+=1
        if t(): 
            q+=1
            if q>=3: break
        else: q=0
    return n-3
# boot from the SD card by itself
n=0
while n<9000:
    e.w(25); n+=25
    if n%500==0: e.key(0x46)
    g=e.peek(sym['_dseg'])[0]
    if g and g>8: 
        e.dseg=g
        if e.speek(g,sym['_ed_on']&0x3FFF,1)==[1]: break
e.w(100)
T=[('cd f:/b',),('empty',':'),('while 500','sh l.sh'),('func 300','sh f.sh'),('strings 200','sh v.sh'),('$( | ) 20','sh c.sh'),('read 300','sh r.sh'),
('ls 180','ls /sok'),('ls -l 180','ls -l /sok'),('cat 100K','cat big.txt'),('head','head -20 big.txt'),('tail','tail -5 big.txt'),('grep 100K','grep zzz big.txt'),('grep re','grep "a.*b.*c.*z$" big.txt | wc -l'),('wc','wc big.txt'),
('sed s///','sed s/ab/XY/g big.txt >o'),('awk sum',"awk '{s+=$1} END {print s}' big.txt"),('sort 800','sort s.txt >o'),('sort -n','sort -n -k2 s.txt >o'),('uniq','cut -c1 s.txt | sort | uniq -c | wc -l'),('seq 2000','seq 2000 >o'),
('cp 100K','cp big.txt o'),('cmp','cmp big.txt o'),('zip','zip o.zip big.txt'),('unzip','unzip -o o.zip'),('diff','diff s.txt big.txt >o'),('find','find / -name "*.pt3"'),('du','du /'),('rm','rm o o.zip'),('man','man -h'),('asm','asm /demo/rajz.asm'),('tr','tr a-z A-Z <big.txt >o'),('hexdump','xxd s.txt >o'),('rev/tac','tac s.txt >o'),('locate','locate dizzy')]
for x in T:
    if len(x)==1: e.type(x[0]+'\n'); wt(ed); e.w(30); continue
    if only and x[0] not in only: continue
    e.type('clear\n'); e.w(30); wt(ed); e.type(x[1]); e.w(5); e.c('down 3E','wait 2'); e.c('up 3E'); n=0
    while ed() and n<20: e.w(1); n+=1
    n=wt(ed)
    print('%-12s %7.2f s'%(x[0],n/50),flush=True); e.shot('/tmp/sp/%d_%s.png'%(ram,re.sub(r'\W','_',x[0])))
e.close(); os.remove(d+'/sd.img')
