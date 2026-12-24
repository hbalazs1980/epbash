#!/usr/bin/env python3
"""Broken music and sound files: `play FILE` of the host build (address sanitizer: SAN=path) must never crash or hang.
musfuzz.py DIR_OF_mkmus N [seed]"""
import os, random, subprocess, sys, tempfile
D, N = sys.argv[1], int(sys.argv[2]); r = random.Random(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
B = os.environ.get('SAN', os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/hostbash')
F = [f for f in sorted(os.listdir(D)) if f.split('.')[-1] in ('ym', 'vtx', 'stc', 'psg', 'pt3', 'ay', 'wav', 'epa')]
w = tempfile.mkdtemp(); bad = 0
for k in range(N):
    f = r.choice(F); d = bytearray(open(D + '/' + f, 'rb').read()[:40000]); m = r.random()
    if m < .3: d = d[:r.randrange(len(d))]
    else:
        for _ in range(r.choice([1, 2, 5, 30])):
            d[min(int(r.random() ** 3 * len(d)), len(d) - 1)] = r.choice([0, 255, 128, r.randrange(256)])
        if m > .9: d += d[:r.randrange(len(d))]
    p = w + '/x.' + f.split('.')[-1]; open(p, 'wb').write(d)
    try: q = subprocess.run([B, '-c', 'play ' + p + ' >/dev/null'], capture_output=True, timeout=60, stdin=subprocess.DEVNULL); e = q.returncode < 0 or b'Sanitizer' in q.stderr or b'runtime error' in q.stderr
    except subprocess.TimeoutExpired: e = 1; q = None
    if e: bad += 1; os.rename(p, w + '/bad%d_%s' % (k, f)); print(k, f, 'HANG' if q is None else q.stderr[-700:].decode('latin1'))
print(N, 'files,', bad, 'bad', w)
