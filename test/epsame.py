#!/usr/bin/env python3
"""epsame.py RAM SEED N: random tables (sheet) and changes (patch) on the emulated Enterprise and with ./hostbash: the files made must be the same, the disk whole"""
import subprocess, sys, os, re, random, tempfile, csv, io
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
from ep import Emu
import fatcheck
ram, seed, N = map(int, sys.argv[1:4]); R = random.Random(seed); d = tempfile.mkdtemp(); img = d + '/d.img'
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
def sh(*x): subprocess.run(x, check=True)
def ref(r, c): return R.choice(['', '$']) + 'ABCDEFGHIJ'[R.randrange(c)] + str(R.randrange(r) + 1)
def table(r, c):
    T = []
    for y in range(r):
        L = []
        for x in range(c):
            k = R.random()
            if k < .15: t = ''
            elif k < .55: t = R.choice([str(R.randrange(-500, 1000)), '%d.%d' % (R.randrange(200), R.randrange(1, 99))])
            elif k < .7: t = R.choice(['alma', 'a "b"', 'x;y', 'two words', '-'])
            else:
                a, b = sorted(R.randrange(r) for _ in '12'); e, f = sorted(R.randrange(c) for _ in '12'); g = '%s%d:%s%d' % ('ABCDEFGHIJ'[e], a + 1, 'ABCDEFGHIJ'[f], min(b, a + 30) + 1)
                t = R.choice(['=%s+%s*2' % (ref(r, c), ref(r, c)), '=SUM(%s)' % g, '=AVG(%s)/3' % g, '=MAX(%s)-MIN(%s)' % (g, g), '=IF(%s>%s,%s,"n")' % (ref(r, c), ref(r, c), ref(r, c)), '=ROUND(%s/7,2)' % ref(r, c), '=%s&"!"' % ref(r, c), '=COUNT(%s)^2' % g])
            L.append(t)
        T.append(L)
    b = io.StringIO(); csv.writer(b, lineterminator='\n').writerows(T); return b.getvalue().encode()
def lines(n): return [R.choice(['a', 'b', 'cc', '', '  x', 'end', '}']) + (str(R.randrange(90)) if R.random() < .7 else ' some more text here') for _ in range(n)]
def edit(L, k):
    L = list(L)
    for _ in range(k):
        i = R.randrange(len(L) + 1); c = R.random()
        if c < .4: L[i:i] = lines(R.randrange(1, 4))
        elif c < .7: del L[i:i + R.randrange(1, 4)]
        elif i < len(L): L[i] += 'x'
    return L
sh('mformat', '-C', '-i', img, '-f', '1440', '::'); sh('mcopy', '-i', img, H + '/build/BASH.COM', '::'); kind = []
for i in range(N):
    w = d + '/w%d' % i; os.mkdir(w); nl = lambda L: ('\n'.join(L) + '\n').encode()
    if R.random() < .5:
        r = R.choice([2, 8, 30, 30, 80 if ram > 200 else 20, 300 if ram > 500 else 20]); open(w + '/a.csv', 'wb').write(table(r, R.randrange(1, 9))); c = 'sheet -v a.csv >v.txt; sheet a.csv | cat >c.txt; echo $? >rc'
    else:
        A = lines(R.choice([5, 40, 200, 800 if ram > 200 else 100])); B = edit(A, R.choice([1, 4, 12])); C = edit(A, R.choice([0, 1, 3])); fm = R.choice(['-u', '-u', '-c', '-U1'])
        open(w + '/a', 'wb').write(nl(A)); open(w + '/b', 'wb').write(nl(B)); open(w + '/p', 'wb').write(subprocess.run(['diff', fm, 'a', 'b'], cwd=w, capture_output=True).stdout); open(w + '/f.txt', 'wb').write(nl(C))
        c = 'patch -N -b f.txt p >o.txt; echo $? >rc; patch f.txt p -R -N >o2.txt; echo $? >>rc'
    open(w + '/t.sh', 'w').write(c + '\n'); sh('mcopy', '-s', '-i', img, w, '::'); kind.append(c[:5]); subprocess.run([H + '/hostbash', 't.sh'], cwd=w, capture_output=True, timeout=60)
e = Emu(d, ram, disk=img, fio=False); e.boot('bash.com', wait=2500 if ram < 200 else 3500, sym=sym); e.w(200); e.dseg = e.peek(sym['_dseg'])[0]; assert e.ready(sym['_ed_on'])
for i in range(N):
    e.type('cd /w%d; sh t.sh 2>err; sync\n' % i)
    if not e.ready(sym['_ed_on'], 40000): print('NOT READY', i, kind[i]); e.shot(d + '/hang.png'); break
e.w(200); e.shot(d + '/end.png'); e.close(); bad = 0
got = d + '/got'; os.mkdir(got); subprocess.run(['mcopy', '-s', '-n', '-i', img, '::/W*', got + '/'], capture_output=True)
for i in range(N):
    g = {f.lower(): open(p + '/' + f, 'rb').read() for p in [got + '/w%d' % i, got + '/W%d' % i] if os.path.isdir(p) for f in os.listdir(p)}; w = {f.lower(): open(d + '/w%d/%s' % (i, f), 'rb').read() for f in os.listdir(d + '/w%d' % i)}; er = g.pop('err', b'')
    df = [k for k in sorted(set(g) | set(w)) if g.get(k) != w.get(k)]
    if df: bad += 1; print('DIFF w%d %s %s %s' % (i, kind[i], df, er[:200]))
p = fatcheck.check(img)[0]
if p: bad += 1; print('DISK', p)
print('%d KB seed %d: %d cases, %d bad (%s)' % (ram, seed, N, bad, d))
