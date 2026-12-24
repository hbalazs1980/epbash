#!/usr/bin/env python3
"""Runs the test cases on the emulated Enterprise and compares with the real bash (REF=host: with ./hostbash, for the commands Linux does not have: v110.txt).
epdiff.py ram cases.txt [first last]"""
import subprocess, sys, os, re, shutil, tempfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
from ep import Emu
ram, fn = int(sys.argv[1]), sys.argv[2]; a, b = (int(sys.argv[3]), int(sys.argv[4])) if len(sys.argv) > 4 else (1, 999)
cases = [(i + 1, c) for i, c in enumerate(open(fn).read().split('\n###\n')) if a <= i + 1 <= b]
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
d = tempfile.mkdtemp(); img = d + '/d.img'; files = [H + '/test/files/' + f for f in os.listdir(H + '/test/files')]
def sh(*x): subprocess.run(x, check=True)
sh('dd', 'if=/dev/zero', 'of=' + img, 'bs=1024', 'count=1440', 'status=none'); sh('mformat', '-i', img, '-f', '1440', '::'); sh('mcopy', '-i', img, H + '/build/BASH.COM', '::')
want = {}
for i, c in cases:
    w = d + '/w%d' % i; os.mkdir(w)
    for f in files:
        if os.path.basename(f) not in ('big.txt', 't.zip', 't.tgz') or os.path.basename(f)[:3 if 'big' in f else 9] in c: shutil.copy(f, w)
    sh('mcopy', '-s', '-i', img, w, '::'); t = d + '/T%d.SH' % i; open(t, 'w').write(c + '\n'); sh('mcopy', '-i', img, t, '::')
    try: p = subprocess.run([H + '/hostbash', '../T%d.SH' % i] if os.environ.get('REF') == 'host' else ['bash', '-O', 'lastpipe', '../T%d.SH' % i], cwd=w, capture_output=True, timeout=20, env={'PATH': '/usr/bin:/bin', 'HOME': '/root', 'LC_ALL': 'C'}, stdin=subprocess.DEVNULL); want[i] = re.sub(rb'(?m)^bash: .*\n', b'', p.stdout) + b'rc=%d\n' % p.returncode
    except subprocess.TimeoutExpired: want[i] = b'timeout'
e = Emu(d, ram, disk=img, fio=False); e.boot('bash.com', wait=2500 if ram < 200 else 3500, sym=sym); e.w(200); e.dseg = e.peek(sym['_dseg'])[0]
assert e.ready(sym['_ed_on'])
def cmd(l, n=3000):
    e.type(l + "\n")
    if not e.ready(sym['_ed_on'], n):
        print('NOT READY', l, e.c('pc')); e.shot(d + '/hang.png'); print(d + '/hang.png')
        e.key(0x38); e.ready(sym['_ed_on'], 200)
for i, c in cases:
    cmd('cd /w%d' % i); cmd('sh ../t%d.sh >../o%d 2>/dev/null' % (i, i)); cmd('echo rc=$? >>../o%d' % i)
e.w(100); e.shot(d + '/end.png'); e.close()
bad = 0
for i, c in cases:
    p = subprocess.run(['mtype', '-i', img, '::O%d' % i], capture_output=True).stdout
    if p != want[i]:
        bad += 1; print('=== #%d\n%s\n--- bash\n%s--- ours\n%s' % (i, c, want[i].decode('latin1')[:1500], p.decode('latin1')[:1500]))
k = subprocess.run(['fsck.fat', '-n', img], capture_output=True, text=True).stdout        # the shell must not leave a broken disk behind
if 'Reclaimed' in k or 'share' in k or 'chain' in k: bad += 1; print('=== DISK\n' + k)
print('%d cases, %d differ (%s)' % (len(cases), bad, d))
