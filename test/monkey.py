#!/usr/bin/env python3
"""monkey.py RAM SEED N sheet|mcview|patch: random keys in the program; it must answer until the end, leave with q/F10, the disk and the heap must be whole. With FULL=1 the disk is full."""
import subprocess, sys, os, re, random, tempfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
from ep import Emu
import fatcheck
ram, seed, N, prog = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]; full = os.environ.get('FULL')
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
A = {'sheet': ['{DOWN}', '{UP}', '{LEFT}', '{RIGHT}', '{C-DOWN}', '{S-DOWN}', '{S-RIGHT}', '12\n', '=A1+B2\n', '=SUM(A1:C9)\n', 'word\n', '=B3*2{TAB}', '{F3}', '{F5}', '{F6}', '{F6}', '{F7}a\n', '{F8}', '{F4}7\n', '{F2}', '{S-F1}', '\n', '{ESC}', '{S-F1}r', '{S-F1}w', '{S-F1}c', '{S-F1}l', '{S-F1}s', '{S-F1}d', '{S-F1}n', '{S-F1}gB9\n', '{F1} ', '{S-F1}i15\n'],
     'mcview': ['{DOWN}', '{UP}', '{LEFT}', '{RIGHT}', '{C-DOWN}', '{C-UP}', ' ', 'b', 'd', 'g', 'G', '{F2}', '{F4}', '{F4}', '{F5}77\n', '{F7}li\n', '/9\n', '?1\n', 'n', 'N', '{F8}', '{S-F1}', '3m', '3r', '{ESC}r', '{C-f}', '{C-b}', '{TAB}', '5', '{F6}', '{F1} ', '\n', '{ESC}']}[prog]
bad = 0
for s in range(seed, seed + N):
    R = random.Random(s); d = tempfile.mkdtemp(); img = d + '/a.img'; sh = lambda *x: subprocess.run(x, check=True, stdout=subprocess.DEVNULL)
    sh('mformat', '-C', '-i', img, '-f', '1440', '::'); sh('mcopy', '-i', img, H + '/build/BASH.COM', '::')
    open(d + '/a.csv', 'w').write(''.join(';'.join(R.choice(['%d' % R.randrange(99), 'txt', '', '=A%d*2' % R.randrange(1, 9), '="q"&B%d' % R.randrange(1, 40)]) for _ in range(R.randrange(1, 9))) + '\n' for _ in range(R.randrange(1, 40))))
    open(d + '/b.txt', 'w').write(''.join('%d a line %s\n' % (i, 'long ' * R.randrange(40)) for i in range(R.randrange(500)))); open(d + '/c.bin', 'wb').write(R.randbytes(R.randrange(9000)))
    for f in ('a.csv', 'b.txt', 'c.bin'): sh('mcopy', '-i', img, d + '/' + f, '::')
    if full:
        free = int(re.search(r'([\d ]+) bytes free', subprocess.run(['mdir', '-i', img], capture_output=True, text=True).stdout)[1].replace(' ', '')); open(d + '/big', 'wb').write(bytes(max(0, free - 512 * R.randrange(4)))); sh('mcopy', '-i', img, d + '/big', '::')
    e = Emu(d, ram, disk=img, fio=False); e.boot('bash.com', wait=2500 if ram < 200 else 3500, sym=sym); e.w(100); e.dseg = e.peek(sym['_dseg'])[0]; assert e.ready(sym['_ed_on'])
    rdy = lambda n=600: e.ready(sym['_ed_on'], n)
    e.type('%s %s\n' % (prog, R.choice(['a.csv', 'a.csv', 'new.csv'] if prog == 'sheet' else ['b.txt', 'c.bin', 'a.csv']))); log = []; msg = ''
    e.w(60)
    for _ in range(R.randrange(20, 70)):
        k = R.choice(A); log.append(k); e.type(k)
        if R.random() < .6 and not rdy(3000): msg = 'hangs'; break
    for q in range(16):
        if msg: break
        if not rdy(3000): msg = 'hangs at the end'; break
        for t in ('{ESC}', '{S-F2}', 'n') if prog == 'sheet' else ('{ESC}', 'n')[:1 + R.randrange(2)]: e.type(t); e.w(60); rdy(1000)
    rdy(1000); e.w(20); e.shot(d + '/end.png')
    if not msg:
        e.type('\n'); e.w(400); rdy(2000); e.type('echo fine >ok\n'); e.w(150 if ram > 200 else 900); rdy(1000)
        # the blocks of the heap must follow each other to the end
        h = bytes(sum((e.speek(e.dseg, a, 0x400) for a in range(0, 0x3000, 0x400)), [])); a = sym['_heap0'] & 0x3FFF if '_heap0' in sym else 0x7C0
        while a < 0x3000:
            n = (h[a] | h[a + 1] << 8) & 0x7FFE
            if n < 4: msg = 'heap broken at %04X' % (a + 0xC000); break
            a += n
    e.close(); p, fl, ds = fatcheck.check(img)
    if p: msg += ' DISK ' + str(p)[:300]
    if not full and not msg and 'a:/ok' not in str(list(fl)) and '/ok' not in str([x.lower() for x in fl]): msg = 'does not come out'
    if [f for f in fl if 'tmp' in f.lower()]: msg += ' scratch file left'
    print('seed %d %s %d KB: %d keys %s' % (s, prog, ram, len(log), 'ok' if not msg else 'BAD %s %s\n %s' % (msg, d, ' '.join(log))), flush=True); bad += bool(msg)
print('%d runs, %d bad' % (N, bad))
