#!/usr/bin/env python3
"""mc only reads and draws again what may have changed: after random work the panels must look as they do after CTRL+R (everything read and drawn).
mcsame.py SEED N RAM [sd.img]     sd.img: a card image with /nagy on its first partition (EPHX: a runner with SD card)"""
import sys, os, re, random, subprocess, tempfile, shutil
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
import ep; from ep import *
seed, n, ram = (int(x) for x in sys.argv[1:4]); sd = sys.argv[4] if len(sys.argv) > 4 else None
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
R = random.Random(seed); d = tempfile.mkdtemp()
fs = ['%s%d.%s' % (R.choice(['alma', 'barack', 'citrom', 'dio', 'eper', 'fuge']), i, R.choice(['txt', 'sh', 'dat', 'inc'])) for i in range(45)]
w = d + '/nagy'; os.makedirs(w + '/al'); os.makedirs(w + '/ures')
for i, f in enumerate(fs): open(w + '/' + f, 'wb').write(b'echo %d\n' % i * R.randrange(1, 90)); shutil.copy(w + '/' + f, w + '/al') if i % 5 == 0 else 0
if sd:
    os.environ['EP_SD'] = d + '/sd.img'; subprocess.run(['cp', '--sparse=always', sd, d + '/sd.img'], check=True); img = d + '/sd.img@@1048576'
else:
    img = d + '/a.img'; subprocess.run(['mformat', '-C', '-i', img, '-f', '1440', '::'], check=True)
subprocess.run(['mcopy', '-o', '-i', img, H + '/build/BASH.COM', '::/'], check=True); subprocess.run(['mcopy', '-o', '-s', '-i', img, w, '::/pr'], check=True)
e = Emu(d, ram, disk=None if sd else img, fio=False)
def rd(): return e.speek(e.peek(sym['_dseg'])[0], sym['_ed_on'] & 0x3FFF, 1) == [1]
def idle(m=9000):
    q = 0
    for i in range(m // 2):
        e.w(2); q = q + 1 if rd() else 0
        if q >= 8: return True
    e.shot(d + '/hang.png'); raise SystemExit('seed %d: hangs after %s (%s)' % (seed, log[-4:], d))
log = []
if sd: e.w(330); e.key(0x46)
else: e.boot('bash.com', wait=2500 if ram < 200 else 3500, sym=sym)
idle(); e.type('cd /pr; mc /pr /pr/al\n'); e.w(20); idle()
def k(s, wait=True):
    e.type(s); wait and idle()
    if os.environ.get('SHOTS'): log2.append(s); e.shot(d + '/s%03d.png' % len(log2))
log2 = []
def hold(c, t, *m): e.c(*['down %02X' % x for x in m] + ['down %02X' % special[c], 'wait %d' % t, 'up %02X' % special[c]] + ['up %02X' % x for x in m]); idle()
def cmd(s): k(s); k('\n'); k(' ')
ops = {
 'down': lambda: hold('DOWN', R.randrange(4, 90)), 'up': lambda: hold('UP', R.randrange(4, 90)), 'pgdn': lambda: hold('RIGHT', R.randrange(4, 60)), 'pgup': lambda: hold('LEFT', R.randrange(4, 60)),
 'home': lambda: k('{C-UP}'), 'end': lambda: k('{C-DOWN}'), 'tab': lambda: k('{TAB}'), 'f2': lambda: (k('{F2}'), k('{ESC}')), 'f1': lambda: (k('{F1}'), k(' ')),
 'f3': lambda: (k('{C-DOWN}'), k('{F3}'), k('{ESC}')), 'sort': lambda: (k('{ESC}'), k('t'), k('{DOWN}' * R.randrange(6)), k('\n')), 'echo': lambda: cmd('echo a'), 'new': lambda: cmd('echo x >uj%d.txt' % R.randrange(20)),
 'rm': lambda: cmd('rm uj*.txt'), 'cd': lambda: cmd('cd /pr/' + R.choice(['', 'al', 'ures'])), 'enter': lambda: (k('{C-UP}'), k('{DOWN}'), k('\n'), k('{ESC}'), k('{ESC}')), 'swap': lambda: k('{C-u}'), 'same': lambda: k('{C-e}'),
 'qv': lambda: (k('{C-q}'), hold('DOWN', 20), k('{C-q}')), 'copy': lambda: (k('{C-UP}'), k('{DOWN}{DOWN}{DOWN}'), k('{INS}{INS}{INS}'), k('{F5}'), k('{ESC}'), k('*'), k('*'), k('-'), k('*\n')),
 'copy2': lambda: (k('{C-DOWN}'), k('{F5}'), k('\n'), k('y'), k('{ESC}'), k('{ESC}')), 'mkdir': lambda: (k('{F7}'), k('uj%d' % R.randrange(9)), k('\n'), k('{ESC}'), k('{ESC}')), 'f8': lambda: (k('{C-DOWN}'), k('{F8}'), k(R.choice('dnt')), k('{ESC}'), k('{ESC}')),
 'menu': lambda: (k('{S-F1}'), k('{RIGHT}' * R.randrange(6)), k('{DOWN}' * R.randrange(5)), k('{ESC}'), k('{ESC}')), 'bar': lambda: (k('{ESC}'), k(','), k('{C-r}')), 'hid': lambda: (k('{ESC}'), k('.'), k('{C-r}')),
 'mark': lambda: hold(R.choice(['UP', 'DOWN']), R.randrange(4, 60), SHIFT), 'unmark': lambda: k('*') if R.random() < .5 else (k('-'), k('*\n')), 'filt': lambda: (k('{S-F1}'), k('{LEFT}' * R.randrange(6)), k('{ESC}'), k('{ESC}')),
 'hist': lambda: (k('{ESC}'), k('h'), k('{DOWN}\n'), k('{ESC}'), k('{ESC}')), 'hot': lambda: (k('{C-x}'), k('h'), k('\n'), k('{C-r}')), 'cdq': lambda: (k('{ESC}'), k('c'), k(R.choice(['/pr', 'al', '..', 'nincs']) + '\n'), k('{ESC}'), k('{ESC}')),
 'back': lambda: (k('{ESC}'), k('y')), 'odir': lambda: (k('{ESC}'), k('o')), 'mid': lambda: (k('{ESC}'), k(R.choice('grj'))), 'out': lambda: (k('{C-o}'), k(' ')), 'ren': lambda: (k('{C-DOWN}'), k('{S-F5}'), k('uj%d.txt\n' % R.randrange(20)), k('{ESC}'), k('{ESC}')),
 'chmod': lambda: (k('{C-DOWN}'), k('{C-x}'), k('c'), k('r'), k('e')), 'dsize': lambda: (k('{ESC}'), k('{ESC}')), 'info': lambda: (k('{C-x}'), k('i'), hold('DOWN', 20), k('{C-x}'), k('i')), 'pre': lambda: (k('{ESC}'), k('p'), k('{ESC}'), k('p'), k('{ESC}'), k('{ESC}')),
 'find': lambda: (k('{C-f}'), k('{ESC}')), 'quick': lambda: (k('{C-s}'), k(R.choice('abcdefu')), k('{ESC}')) }
from PIL import Image, ImageChops
bad = 0
for i in range(n):
    o = R.choice(list(ops)); log.append(o); ops[o](); e.w(240)          # (an ESC lives for 3 seconds)
    if i % 2 or i == n - 1:
        k('-'); k('*\n'); e.shot(d + '/a.png'); k('{C-r}'); e.w(6); e.shot(d + '/b.png')
        a, b = (Image.open(d + x).convert('RGB') for x in ('/a.png', '/b.png'))
        if ImageChops.difference(a, b).getbbox(): bad += 1; a.save(d + '/bad%da.png' % i); b.save(d + '/bad%db.png' % i); print('seed %d: differs after %s: %s/bad%da.png' % (seed, log[-3:], d, i), flush=True)
e.close(); print('seed %d ram %d%s: %d steps, %d bad  %s' % (seed, ram, ' sd' if sd else '', n, bad, d))
