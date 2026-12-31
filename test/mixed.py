"""vegyes.py SEED STEPS: one long random session: the five programs start each other and come back, files are edited and copied between, at random moments. After every step the shell has to be there and answer
(a file with the number of the step). HAMAR=1: keys come before the programs are there, only hangs and damage count; at the end the files of the card, fsck, the free memory and the times of the first and the last third are compared. env as in ep.py. A fault: pictures and registers in /tmp/vegyes"""
import sys, os, random, hashlib; sys.path.insert(0,'/root/w/epsuite/test'); os.chdir('/root/w/epsuite'); from ep import *
SCR = b'''x=$(seq 200)
n=$(echo "$x" | wc -l); echo "a $n" >o1
patch -o n1 old.txt p.dif >/dev/null; cmp n1 new.txt && echo "p ok" >>o1
diff -u old.txt new.txt | tail -n +3 >p2.dif; tail -n +3 p.dif | cmp p2.dif && echo "d ok" >>o1
cut -d: -f2 old.txt | tr a-z A-Z | head -n 2 >>o1
grep -cE '(line|x)+ [0-9]*7' old.txt >>o1
y=; for i in 1 2 3 4 5; do y=$y$(printf '%300s' $i); done; echo ${#y} >>o1; y=; x=
f() { local a=$1; [ $a -gt 0 ] && { f $((a-1)); }; echo -n $a; }; f 6 >>o1; echo >>o1
awk -F: '{s+=$1} END {print s}' old.txt >>o1; sed -n 's/^3:/x/p' old.txt >>o1; sort -t: -k1n -r old.txt | head -n 1 >>o1
zip -q z.zip old.txt new.txt; unzip -p z.zip new.txt | cmp new.txt && echo "z ok" >>o1; rm z.zip n1 p2.dif
echo "end $1" >>o1
'''
OLD = b''.join(b'%d:line %d\n' % (i, i * 7 % 23) for i in range(60)); NEW = OLD.replace(b'5:line 12\n', b'5:changed\n').replace(b'40:', b'40:new\n40:')
import subprocess as _s; open('/tmp/vg/o', 'wb').write(OLD); open('/tmp/vg/n', 'wb').write(NEW); PD = _s.run(['diff', '-u', '/tmp/vg/o', '/tmp/vg/n'], capture_output=True).stdout
WANT = b'a 200\np ok\nd ok\nLINE 0\nLINE 7\n%d\n1500\n0123456\n%d\n' % (sum(l.split(b':')[1].split()[1].endswith(b'7') or b'7' in l.split(b':')[1] for l in OLD.split()and OLD.splitlines()), sum(range(60)))
SEED, N = int(sys.argv[1]), int(sys.argv[2]); r = random.Random(SEED); RAM = int(os.environ.get('RAM', '1600')); O = '/tmp/vegyes'; os.makedirs(O, exist_ok=True); TAG = '%d_%s%d%s' % (SEED, 'de' if os.environ.get('KB') else '', RAM, os.environ.get('EP_EXOS', '')[4:6])
f = tree('/tmp/vg/k'); f['BASH.COM'] = open(os.environ['SHELL_COM'], 'rb').read(); f['BASH.MAN'] = open('/root/w/bash/build/BASH.MAN', 'rb').read(); f['BASHEN.MAN'] = open('/root/w/bash/build/BASHEN.MAN', 'rb').read(); f['SCR.SH'] = SCR; f['OLD.TXT'] = OLD; f['NEW.TXT'] = NEW; f['P.DIF'] = PD; f['EXDOS.INI'] = b'LOAD BASH.COM\r\n'
f['A.ASM'] = b'   ORG 100h\r\n   LD B,5\r\nc:   LD A,B\r\n   ADD A,48\r\n   PUSH BC\r\n   RST 30h\r\n   DB 7\r\n   POP BC\r\n   DJNZ c\r\n   RET\r\n'
f['B.BAS'] = b'10 FOR I=1 TO 5\r\n20 PRINT I*I\r\n30 NEXT\r\n40 PRINT "vege"\r\n'; f['T.TXT'] = b'one\r\ntwo\r\nthree\r\n'; f['DIR1/X.TXT'] = b'x'
f['BASH.RC'] = f['BASH.RC'].rstrip() + b'\r\nPATH=".;f:/bin;f:/epsuite"\r\nSAVER=0\r\n'
c = Card('/tmp/vegy_%s' % TAG, f, (31,)); e = T(c); bad = []; notes = []; times = {}; log = []; own_ = set(); M = dict(f); PPM = c.wd + '/s.ppm'
off = offs(c.img)[0][0]
def pic():
    global black; e.c('shot ' + PPM); b = open(PPM, 'rb').read(); black = max(b[100:]) < 40; return hashlib.md5(b).digest()        # black: something is being loaded
def settle(m=1500, mn=0, q=40):         # until the picture stands still, mn at least; when it changed for the last time
    a = pic(); t = last = 0
    while t < m + mn:
        e.w(q); t += q; b = pic()
        if a != b: a = b; last = t
        elif t >= mn and t - last >= 2 * q and not black: break
    return last
HAMAR = os.environ.get('HAMAR'); SLOW = {'sysinfo': 900, 'run!': 3200, 'basc': 2600, 'epsuite': 900, 'mc': 900, 'run bas': 1100, 'debug bas': 1100, 'debug asm': 1100, 'esc epsuite': 700}
def k(t, m=1500, lab=None, slow=None):
    log.append(t); e.c('step %d' % r.randrange(1, 60000)); e.type(t, gap=slow or r.choice((3, 3, 4, 7) if HAMAR else (4, 5, 8)), hold=0 if HAMAR else 4)
    x = settle(m, (SLOW.get(lab, 600) * (2 if RAM < 192 else 1)) if lab and (not HAMAR or r.random() < .5) else 0)
    if os.environ.get('FILM'): e.shot('%s/%03d.png' % (os.environ['FILM'], len(log)))     # FILM=directory: a picture after every key
    if lab: times.setdefault(lab, []).append((step, x))
    return x
def heapd():
    r=''
    for t in range(60):
        if e.c('pages')[0].split()[4].upper() in ('FF','FE','FD','FC'): e.c('step %d' % (777+t*211)); r='page 3 is of the system'; continue
        m=[]
        for a in range(0xC000,0x10000,0x1000): m+= [int(x,16) for x in e.c('peek %x 4096'%a)[0].split()]
        M_=bytes(m); W=lambda a: M_[a-0xC000]|M_[a-0xBFFF]<<8 if 0xC000<=a<0xFFFF else 0
        p=0xC7C0; bl={}
        while p<0xF000 and W(p)&0x7FFE: bl[p+2]=W(p); p+=W(p)&0x7FFE
        v=W(VARS); n=0; r='heap end %04X'%p if p!=0xF000 else ''
        while v and n<200 and not r:
            for x in (v,W(v+2),W(v+4)):
                if x and bl.get(x,0)&0x8001!=0x8001: r='variable %04X: block %04X is not used'%(v,x)
            v=W(v); n+=1
        if not r: return
        e.w(7)
    bad.append('MEMORY at step %d after %s: %s'%(step,log[-6:],r))
VARS=int(os.environ.get('VARS','C0C3'),16)
def have(n):
    p = subprocess.run(['mtype', '-i', '%s@@%d' % (c.img, off), '::' + n], capture_output=True); return p.stdout if not p.returncode else None
def shell():                            # is the shell there? it writes a file
    global mark; mark += 1; e.type('echo %d >/ok\n' % mark, gap=4, hold=4)
    for i in range(12):
        e.w(25)
        if (have('OK') or b'').strip() == b'%d' % mark: settle(300, 0 if HAMAR else 60 * (2 if RAM < 192 else 1)); return True  # (the file is there before the prompt: EXDOS still writes, and a key is lost then)
    return False
mark = 0
def home(lab):                          # the shell must be there; else what brings it back
    global e
    if shell(): return True
    settle(1500)
    if shell(): notes.append('%d %s: late' % (step, lab)); return True
    e.shot('%s/%s_%d_a.png' % (O, TAG, step)); rg = e.c('regs')[1:2]
    for t in ('{ESC}', '\n:bash\n', '{ESC}{ESC}:q!\n', 'n{ESC}{ESC}', '\nload "f:\\bash.com"\n', ' ', '{ESC}'):
        e.type(t, gap=5); settle(2500)
        if shell(): notes.append('%d %s: back with %r (keys %s)' % (step, lab, t, log[-9:])); return True
    e.shot('%s/%s_%d_b.png' % (O, TAG, step)); bad.append('HANG at step %d %s keys %s %s %s' % (step, lab, log[-12:], rg, e.c('regs')[1:2])); e.close(); e = T(c); e.boot(); e.w(1300); settle(); return shell()
big = RAM >= 256
def F(n=None): [k('{F5}', 200) for i in range(n or r.randrange(1, 8))]
def bas_vi():
    k('epvi b.bas\n', lab='epvi')
    for i in range(r.randrange(1, 3)):
        if r.random() < .6 and RAM >= 192: k(':run\n', 2500, 'run bas'); k(':epvi\n', 2500, 'back to epvi')
        if r.random() < .7: k(':debug\n', 2500, 'debug bas'); F(); k('e', 2500, 'e from epba')
    k(':q\n', 2500, 'q')
def asm_vi():
    k('epvi a.asm\n', lab='epvi')
    for i in range(r.randrange(1, 3)):
        if r.random() < .6: k(':run\n', 2500, 'run asm'); k(' ', 2500, 'back from asm')
        if r.random() < .7: k(':debug\n', 2500, 'debug asm'); F(); k(r.choice(('e', '{ESC}')), 2500, 'e from epz80')
    k(':q\n', 2500, 'q')
def ba(): k('epba b.bas\n', 2500, 'epba b.bas'); F(); k('{ESC}', 800); k('{ESC}', 2500, 'esc epba')
def z8(): k('epz80 a.asm\n', 2500, 'epz80 a.asm'); F(); k('{ESC}', 800); k('{ESC}', 2500, 'esc epz80')
def kod(): k('epba demo/kod.bas\n', 2500, 'epba kod'); [k('{F5}', 300) for i in range(4)]; k('a', 2500, 'epba to epz80'); F(2); k('{ESC}', 2500, 'epz80 to epba'); k('{ESC}', 900); k('{ESC}', 2500, 'esc epba')
def diag(): k('epdiag\n', 900, 'epdiag'); [k('{F%d}' % r.choice((1, 2, 3, 4, 5, 1)), 300) for i in range(r.randrange(4))]; k('{ESC}', 2500, 'esc epdiag')
def mc():
    k('mc\n', 1500, 'mc'); [k(r.choice(('{DOWN}', '{DOWN}', '{UP}', '{TAB}')), 200) for i in range(r.randrange(1, 6))]
    if r.random() < .5: k('{F3}', 1500); k('{ESC}', 1500)
    if big and r.random() < .6: k('{F2}', 400); k('v', 2500); k(':q\n', 2500, 'epvi to mc')
    k('{S-F2}', 1500, 'mc end')
    k('\n', 800)
def suite():
    k('epsuite\n', 2500, 'epsuite')
    if r.random() < .3: k('e', 9000, None); [settle(2500) for i in range(3)]; k('\n', 1500)
    k('{ESC}', 2500, 'esc epsuite')
def run2(): k('epvi b.bas\n', lab='epvi'); k(':run!\n', 4000, 'run!'); k(' ', 2500, 'back from com'); k(':q\n', 2500, 'q'); own_.add('B.COM')
def comp(): k('basc b.bas\n', 2500, 'basc'); own_.add('B.COM'); k('./b.com\n', 1500, 'b.com'); k(' ', 2500, 'back from b.com')
def edit():
    t = 'line%d' % step; k('epvi t.txt\n', lab='epvi'); k('G', 200); k('o' + t, 300); k('{ESC}', 200); k(':wq\n', 2500, 'wq'); M['T.TXT'] += t.encode() + b'\r\n'
def files():
    n = 'C%d.TXT' % (step % 4); k('cp t.txt %s\n' % n.lower(), 800, 'cp'); M[n] = M['T.TXT']
    if r.random() < .5: k('mv %s dir1/\n' % n.lower(), 800, 'mv'); M['DIR1/' + n] = M.pop(n)
    if r.random() < .3: k('cat t.txt | sort | grep line >s.txt\n', 900, 'pipe'); own_.add('S.TXT')
    k('ls -l\n', 900, 'ls')
def vers(): k(r.choice(('epvi -v', 'epz80 --version', 'epsuite --all-versions', 'epba -v')) + '\n', 1500, 'vers')
def left(): k('epba\n', 2500, 'epba'); k('\n', 600); k('{ESC}', 800); k('{ESC}', 2500, 'esc epba'); 
def left8(): k('epz80\n', 2500, 'epz80'); k('\n', 600); k('{ESC}', 800); k('{ESC}', 2500, 'esc epz80')
def scr():
    global SC; k('. ./scr.sh %d\n' % step, 2500, 'script'); [e.w(100) for i in range(60) if b'end %d' % step not in (have('O1') or b'')]
    o = have('O1') or b''; i = o.find(b'z ok\nend %d\n' % step)
    if i < 0 or not o.startswith(WANT): bad.append('script at step %d: %r want %r' % (step, o, WANT))
def mccmd():
    k('mc\n', 1500, 'mc'); k('echo m%d >mo.txt\n' % step, 1500); a = have('MO.TXT'); k(' ', 1500); k('{C-O}', 900); k('echo n%d >>mo.txt; ls | wc -l\n' % step, 1500); k('{C-O}', 1500)
    k('cp t.txt mc.txt\n', 1500); k(' ', 1500); k('{S-F2}', 1500, 'mc end'); k('\n', 800); b = have('MO.TXT')
    if b != b'm%d\nn%d\n' % (step, step) and b != b'm%d\r\nn%d\r\n' % (step, step): bad.append('mc command line at step %d: %r %r' % (step, a, b))
def ed():
    k('mcedit t2.txt\n', 1500, 'mcedit'); k('word%d\n' % step, 500); k('{F2}', 900); k('\n', 900); k('{ESC}{ESC}', 900); k('man grep | less\n', 900); k('q', 600)
def many(): k('for i in 1 2 3 4 5 6; do cp old.txt w$i; done; cat w? | sort | uniq -c | wc -l; rm w?\n', 2500, 'many')
own_ |= {'O1', 'MO.TXT', 'MC.TXT', 'T2.TXT'}
acts = [scr, scr, mccmd, mccmd, ed, many, bas_vi, asm_vi, ba, z8, diag, edit, files, vers, mc] + ([kod, run2, comp, left, left8, bas_vi, asm_vi] if big else [])
step = 0; e.boot(); e.w(1300); settle(); home('start'); mems = []
def mem_(): k('sysinfo >/i1.txt\n', 1500, 'sysinfo'); shell(); m = re.search(r'(\d+) KB free, the shell uses (\d+)', (have('I1.TXT') or b'').decode('latin1')); mems.append((step, *m.groups()) if m else (step, '?'))
mem_()
for step in range(1, N + 1):
    a = r.choice(acts); print(step, a.__name__, flush=True); a()
    if a in (left, left8): pass
    ok = home(a.__name__); k('cd /\n', 200); k('clear\n', 300)
    if ok: heapd()
    if not ok: bad.append('no shell after a restart'); break
    if len(bad) > 3: break
    if step % 8 == 0: mem_()
mem_(); e.w(200); e.close(); g = c.read(); 
if c.fsck[0]: bad.append(str(c.fsck))
for x, v in M.items():
    if x in own_ or x == 'BASH.RC' or HAMAR and x in ('A.ASM', 'B.BAS', 'T.TXT', 'DEMO/KOD.BAS') or HAMAR and re.match(r'(DIR1/)?C\d', x): continue
    if g.get(x) != v and not (x == 'BASH.HIS'): bad.append('changed: %s %s' % (x, None if x not in g else (len(v), len(g[x]), g[x][-60:] if len(g[x]) < 3000 else '')))
print('new:', {x: len(v) for x, v in g.items() if x not in M})
print('memory (step, free, the shell uses):', mems)
for l, v in sorted(times.items()):
    x = [t for s_, t in v]; print('  %-18s n %2d  min %4d  max %4d  %s' % (l, len(x), min(x), max(x), x if len(x) < 14 else x[:5] + ['..'] + x[-5:]))
print('notes:', *notes, sep='\n   '); print('vegyes', TAG, 'steps', step, 'BAD' if bad else 'OK', *bad, sep='\n  ' if bad else ' ')
if not bad: shutil.rmtree(c.wd)
sys.exit(1 if bad else 0)
