#!/usr/bin/env python3
"""A monkey in mc: random keys (copy, move, delete, mkdir, zip, edit, panels) on two disks; afterwards the disks go through fatcheck.py, and every
file must have the content of one of the files of the beginning (or have been made by the shell itself).  fatmc.py seed count [ram]"""
import subprocess, sys, os, re, random, shutil, tempfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
import fatcheck
from PIL import Image
from ep import Emu
S0, N = int(sys.argv[1]), int(sys.argv[2]); RAM = int(sys.argv[3]) if len(sys.argv) > 3 else 512
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
sh = lambda *x: subprocess.run(x, check=True, stdout=subprocess.DEVNULL)
def one(seed):
    r = random.Random(seed); d = tempfile.mkdtemp(); A, B = d + '/a.img', d + '/b.img'; orig = set([b''])
    for i in (A, B): sh('mformat', '-C', '-i', i, '-f', '1440' if i == A else r.choice(['720', '1440']), '::')
    sh('mcopy', '-i', A, H + '/build/BASH.COM', '::'); orig.add(open(H + '/build/BASH.COM', 'rb').read())
    for i, dr in ((A, 'abc'), (B, 'xy')):
        for q in dr:
            os.makedirs(d + '/t/%s/%s1' % (q, q))
            for k in range(r.randrange(1, 6)):
                c = r.randbytes(r.choice([0, 1, 300, 512, 1024, 5000, 9000, 20000])); orig.add(c); open(d + '/t/%s/%s%s%d.txt' % (q, r.choice(['', q + '1/']), q, k), 'wb').write(c)
            sh('mcopy', '-s', '-i', i, d + '/t/' + q, '::')
        for k in range(r.choice([3, 25])): c = r.randbytes(r.randrange(8000 if k < 3 else 900)); orig.add(c); open(d + '/t/r%d' % k, 'wb').write(c); sh('mcopy', '-i', i, d + '/t/r%d' % k, '::')
    os.environ['EP_DISKB'] = B; e = Emu(d, RAM, disk=A, fio=False); e.boot('bash.com', wait=2500 if RAM < 200 else 3500, sym=sym); e.w(200); e.dseg = e.peek(sym['_dseg'])[0]; e.ready(sym['_ed_on'])
    rdy = lambda n=300: e.ready(sym['_ed_on'], n)
    e.type('mc a:/ b:/\n'); e.w(200); log = []
    K = [('{DOWN}', 14), ('{UP}', 4), ('{TAB}', 5), ('{INS}', 7), ('{ENTER}', 5), ('{F5}{ENTER}', 9), ('{F6}{ENTER}', 6), ('{F8}{ENTER}', 4), ('{F7}nd%d{ENTER}', 3), ('{F5}{ENTER}{STOP}', 2),
         ('{F3}{ESC}', 2), ('{F2}5{ENTER}', 1), ('{C-r}', 1), ('{ESC}', 3), ('y', 3), ('rm -r nd1{ENTER}{ENTER}', 1), ('cp r0 nd1{ENTER}{ENTER}', 1), ('seq 900 > sq{ENTER}{ENTER}', 1), ('{F4}abc{F2}{ESC}', 1), ('{F8}{ENTER}{ENTER}', 1), ('{F8}d', 2), ('{S-DOWN}', 5), ('{S-F5}cp%d.x{ENTER}', 3), ('{S-F6}rn%d.x{ENTER}', 3), ('{C-x}cre', 1), ('a', 2), ('u', 1), ('o', 1), ('*', 1), ('{S-F1}{RIGHT}{DOWN}{ESC}', 1), ('{ESC}y', 1), ('{ESC}t{DOWN}{DOWN}{ENTER}', 1), ('{C-x}h', 1), ('{C-x}!ls r*{ENTER}', 2), ('{C-x}!find .{ENTER}', 2)]
    for _ in range(r.randrange(30, 60)):
        k = r.choices([x[0] for x in K], [x[1] for x in K])[0]; k = k % r.randrange(4) if '%' in k else k; log.append(k)
        for t in re.findall(r'\{[^}]+\}|[^{]+', k): e.type(t, gap=14); e.w(r.choice([10, 20, 60, 300]) if t != '{ESC}' else 20)
        if os.environ.get('TRACE'): e.shot('%s/k%02d.png' % (d, len(log)))
    e.shot(d + '/last.png'); e.w(14000 if '{F2}5{ENTER}' in log else 3000); e.shot(d + '/last.png')      # (a big ZIP takes minutes)
    msg = ''
    for q in range(14):
        if not rdy(5): e.w(3000)                                    # (still copying)
        if q & 1: e.type('{ESC}'); e.w(100); e.type('n'); e.w(100)       # (n: the hex editor asks if it should save)
        e.type('{ESC}'); e.w(60 + q * 30); e.type('{ESC}'); e.w(100 + q * 60); e.type('exit{ENTER}', gap=14); e.w(300)
        if '_mc_on' in sym and e.speek(e.dseg, sym['_mc_on'] & 0x3FFF, 1) == [0] and rdy(40): break
    else: msg = 'does not come out of mc'
    e.shot(d + '/end.png'); e.close()
    if msg and (255, 0, 0) in {c for _, c in Image.open(d + '/end.png').convert('RGB').getcolors(1 << 20)}: msg = ''    # ENTER on BASH.COM: a new shell, and exit goes to BASIC
    bad = [msg] if msg else []; n = 0
    for im, side in ((A, 'a'), (B, 'b')):
        p, fl, ds = fatcheck.check(im); bad += [side + ': ' + x for x in p]; n += len(fl)
        for k, v in fl.items():
            if v not in orig and not k.endswith(('.zip', '.his', '.lst', '/sq', '.bak', '.ini', '.hot')) and b'abc' not in v[:3] and not (v and all(v[:len(v)] == o[:len(v)] for o in [])): bad.append('%s: %s: %d bytes, unknown content' % (side, k, len(v)))
    print('seed %d: %d keys, %d files %s' % (seed, len(log), n,  'ok' if not bad else 'BAD %s\n  %s\n  %s' % (d, '\n  '.join(bad[:12]), ' '.join(log))), flush=True)
    if not bad and not os.environ.get('TRACE'): shutil.rmtree(d)
    return bool(bad)
n = sum(one(s) for s in range(S0, S0 + N)); print('%d runs, %d bad' % (N, n))
