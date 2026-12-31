#!/usr/bin/env python3
"""The disks after the special ways out of the shell and after disk images: every scenario is typed on the emulated Enterprise, then both disks go
through fatcheck.py and the named files must have the given content.  fatscen.py ram EPVI.COM [name]"""
import subprocess, sys, os, re, shutil, tempfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
import fatcheck
from ep import Emu
RAM = int(sys.argv[1]); VI = sys.argv[2]; ONLY = sys.argv[3:]
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
sh = lambda *x: subprocess.run(x, check=True, stdout=subprocess.DEVNULL)
seq = lambda n: ''.join('%d\n' % i for i in range(1, n + 1)).encode()
# name: (lines (a number = frames to wait; '=' = until the prompt), {file: content or None (must not exist)})
S = {
 'trash': (['seq 900 >b1; seq 500 >b2; mkdir k k/l; seq 300 >k/l/c; seq 20 >b3', '=', 'trash b1 b2 k b3; trash -r 1 3', '=', 'trash -r b3; seq 100 >b2; trash b2; trash -l', '=', ': | trash -e', '='],
   {'/b1': seq(900), '/b2': None, '/k/l/c': seq(300), '/b3': seq(20)}),
 'dsk': (['seq 3000 >s; mkdir k; seq 700 >k/t; dsk new i.img 360; dsk add i.img s k', '=', 'dsk mkdir i.img n; dsk add -d n i.img s; dsk rm i.img s; dsk add i.img k/t', '=', 'rm i.img; dsk new z.img 360; dsk add z.img s k; dsk write -y z.img b:', '=', 1500, 'cd /; dsk read b: q.img; cmp z.img q.img && echo same >same', '='],
   {'/same': b'same\n', '/s': seq(3000), 'b:/s': seq(3000), 'b:/k/t': seq(700)}),
 'epvi': (['exec 3>o1; seq 700 >&3; seq 50 >p', '=', 'epvi p', 900, ':q!', 900, '=', 'seq 60 >r; echo x >>r', '='], {'/o1': seq(700), '/p': seq(50), '/r': seq(60) + b'x\n'}),
 'basic': (['exec 3>o1; seq 700 >&3; seq 50 >p', '=', 'basic', 600, '10 PRINT 1', 'SAVE "T.BAS"', 300, ':bash', 1500, '=', 'seq 60 >r', '='], {'/o1': seq(700), '/p': seq(50), '/r': seq(60)}),
 'ext': (['exec 3>o1; seq 700 >&3; :foo; echo x >&3; echo y >>o1; exec 3>&-; echo z >>o1', '='], {'/o1': seq(700) + b'x\ny\nz\n'}),
 'lines': (['exec 3>o1', '=', 'seq 700 >&3', '=', ':foo', '=', 'echo x >&3', '=', 'ls', '=', 'exec 3>&-', '='], {'/o1': seq(700) + b'x\n'}),
 'stop': (['exec 3>o1', '=', 'seq 700 >&3', '=', 'cat', 100, '{STOP}', '=', 'seq 60 >r', '=', '{ echo a; echo ${x:?no}; } >f', '='], {'/o1': seq(700), '/r': seq(60), '/f': b'a\n'}),
 'self': (['cp epvi.com bash.com; rm bash.com; echo x >bash.com; mv bash.com q.com; rm q.com', '=', 'cp epvi.com bas.com; seq 60 | sort -r | tail -n 2 >r; expr 3 + 4 >>r', '='], {'/r': b'10\n1\n7\n', '/q.com': None, '/bash.com': None} if RAM > 1000 else {'/r': b'10\n1\n7\n', '/q.com': open(H + '/build/BASH.COM', 'rb').read()}),
 'exit': (['exec 3>o1; seq 700 >&3; seq 50 >p; exit', 1200], {'/o1': seq(700), '/p': seq(50)}),
 'nested': (['exec 3>o1; seq 700 >&3', '=', '/bash.com', 3500, 'seq 60 >r; cat o1 >o3; rm o1; seq 90 >o2; exit', 1500], {'/o1': None, '/o3': seq(700), '/o2': seq(90), '/r': seq(60)}),
 'bg': (['seq 3000 >s; for i in 1 2 3 4 5 6; do cat s; done | uniq | tee u | wc -l >w', '=', 'ls /*.tmp'], {'/u': seq(3000) * 6, '/w': b'18000\n'}),
}
bad = 0
for name, (lines, want) in S.items():
    if ONLY and name not in ONLY: continue
    d = tempfile.mkdtemp(); A, B = d + '/a.img', d + '/b.img'
    sh('mformat', '-C', '-i', A, '-f', '2880' if name == 'dsk' else '1440', '::'); sh('mformat', '-C', '-i', B, '-f', '360', '::'); sh('mcopy', '-i', A, H + '/build/BASH.COM', VI, '::')
    os.environ['EP_DISKB'] = B; e = Emu(d, RAM, disk=A, fio=False); e.boot('bash.com', wait=2500 if RAM < 200 else 3500, sym=sym); e.w(200)
    def rdy(n=4000):
        for _ in range(n):
            e.dseg = e.peek(sym['_dseg'])[0]
            if e.ready(sym['_ed_on'], 1): return 1
        return 0
    rdy(); msg = []
    for i, l in enumerate(lines):
        if l == '=':
            if not rdy(): msg.append('no prompt after %r' % lines[i - 1])
        elif type(l) == int: e.w(l)
        else: e.type(l + '\n'); e.w(60)
    e.w(200); e.shot(d + '/end.png'); e.close(); fs = {}
    for im, pre in ((A, ''), (B, 'b:')):
        p, fl, ds = fatcheck.check(im); msg += ['%s: %s' % (im[-5], x) for x in p]; fs.update({pre + k: v for k, v in fl.items()}); msg += [k + ' is left' for k in fl if k.endswith('.tmp')]
    for k, v in want.items():
        if fs.get(k) != v: msg.append('%s: %s, should be %s' % (k, 'none' if fs.get(k) is None else len(fs[k]), 'none' if v is None else len(v)))
    print(RAM, name, 'ok' if not msg else 'BAD %s\n  %s' % (d, '\n  '.join(msg))); bad += bool(msg); sys.stdout.flush()
    if not msg: shutil.rmtree(d)
print('%d bad' % bad)
