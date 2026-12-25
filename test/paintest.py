#!/usr/bin/env python3
"""paint on the machine: random drawing with keys against a model, in every mode; the saved pictures are compared point by point.  paintest.py SEED RAM"""
import sys, os, re, random, tempfile, shutil, subprocess
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test'); from ep import *
seed, ram = int(sys.argv[1]), int(sys.argv[2]); r = random.Random(seed)
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
d = tempfile.mkdtemp(); A = d + '/a.img'; subprocess.run(['mformat', '-C', '-i', A, '-f', '1440', '::'], check=True); subprocess.run(['mcopy', '-i', A, H + '/build/BASH.COM', '::'], check=True)
def got(n): q = subprocess.run(['mcopy', '-n', '-i', A, '::' + n, '-'], capture_output=True); return q.stdout if not q.returncode else None
e = Emu(d, ram, disk=A, fio=False); e.boot('bash.com', wait=2500, sym=sym); e.w(100); e.ready(sym['_ed_on'])
v8 = lambda n: e.speek(e.dseg, sym[n] & 0x3FFF, 1)[0]
def idle(n=4000):
    i = q = 0
    while i < n:
        e.w(3); i += 3; q = q + 1 if v8('_ed_on') == 1 and not v8('_keysw') else 0
        if q >= 3: return
    e.shot('/tmp/paintest.png'); sys.exit('seed %d: it hangs, /tmp/paintest.png' % seed)
W = 150 if ram > 200 else 1500      # (128 KB: the banks come from the floppy)
class Pic:
    def __init__(s, m, w, h): s.m, s.w, s.h = m, w, h; s.p = [[0] * w for _ in range(h)]; s.at = m == 8; s.a = [[(1, 0)] * (w // 8) for _ in range(h)]; s.b = [[0] * w for _ in range(h)]
    def get(s, x, y): return s.p[y][x] if not s.at else s.a[y][x // 8][0 if s.b[y][x] else 1]
    def hl(s, y, a, b, c):
        if a > b: a, b = b, a
        if not 0 <= y < s.h or b < 0 or a >= s.w: return
        a = max(a, 0); b = min(b, s.w - 1)
        if not s.at: s.p[y][a:b + 1] = [c] * (b + 1 - a); return
        for k in range(a // 8, b // 8 + 1):
            ink, pap = s.a[y][k]; m = [x for x in range(k * 8, k * 8 + 8) if a <= x <= b]; o = [x for x in range(k * 8, k * 8 + 8) if x not in m]
            if pap == c: v = 0
            elif ink == c: v = 1
            elif all(s.b[y][x] for x in o): pap = c; v = 0
            else: ink = c; v = 1
            for x in m: s.b[y][x] = v
            s.a[y][k] = (ink, pap)
    def copy(s): t = Pic(s.m if not s.at else 8, s.w, s.h); t.p = [q[:] for q in s.p]; t.a = [q[:] for q in s.a]; t.b = [q[:] for q in s.b]; return t
def load(b, m, w, h):
    np = {16: 8, 4: 4, 2: 2, 8: 8}[m]; per = b[4]; o = 18 if np == 8 else 17; o += np * (h if per else 1); p = []
    if m == 8: a = b[o:o + w // 8 * h]; x = b[o + w // 8 * h:]; return [[(a[y * (w // 8) + i // 8] & 15) if x[y * (w // 8) + i // 8] >> (7 - i % 8) & 1 else a[y * (w // 8) + i // 8] >> 4 for i in range(w)] for y in range(h)]
    pb = {16: 2, 4: 4, 2: 8}[m]; rb = w // pb
    for y in range(h):
        q = []
        for v in b[o + y * rb:o + y * rb + rb]:
            for i in range(pb):
                if m == 16: q.append((v >> (7 - i) & 1) | (v >> (3 - i) & 1) << 1 | (v >> (5 - i) & 1) << 2 | (v >> (1 - i) & 1) << 3)
                elif m == 4: q.append((v >> (7 - i) & 1) | (v >> (3 - i) & 1) << 1)
                else: q.append(v >> (7 - i) & 1)
        p.append(q)
    return p
bad = []; todo = []
for m in (16, 4, 2, 8):
    w, h = r.choice([(48, 24), (80, 40), (32, 17)]); nc = min(m, 16) if m != 8 else 16; P = Pic(m, w, h); x, y = w // 2, h // 2; col = 1; old = None; log = []
    e.type('paint -%d -s %dx%d p%d.pic\n' % (m, w, h, m)); e.w(W)
    def T(s): log.append(s); e.type(s, gap=7)
    def go(dx, dy):
        global x, y
        for a, b, k in ((abs(dx), dx > 0, ('LEFT', 'RIGHT')), (abs(dy), dy > 0, ('UP', 'DOWN'))):
            for z in range(a // 8): T('{S-%s}' % k[b])
            for z in range(a % 8): T('{%s}' % k[b])
        x = min(max(x + dx, 0), w - 1); y = min(max(y + dy, 0), h - 1)
    def fill(P, x, y, c):
        o = P.get(x, y); 
        if o == c: return
        st = [(x, y)]
        while st:
            x, y = st.pop()
            if P.get(x, y) != o: continue
            a = b = x
            while a and P.get(a - 1, y) == o: a -= 1
            while b < P.w - 1 and P.get(b + 1, y) == o: b += 1
            P.hl(y, a, b, c)
            for v in (y - 1, y + 1):
                if 0 <= v < P.h: st += [(u, v) for u in range(a, b + 1) if P.get(u, v) == o]
    for it in range(12):
        z = r.random()
        if z < .35:
            k = r.choice('Rrl'); T(k); T('{SPACE}'); ax, ay = x, y; dx, dy = r.randrange(-12, 13), r.randrange(-9, 10)
            if k == 'l':
                if r.random() < .5: dx = 0
                else: dy = 0
            go(dx, dy); old = P.copy(); T('{SPACE}')
            if k == 'R' or k == 'l':
                for v in range(min(ay, y), max(ay, y) + 1): P.hl(v, ax, x, col)
            else:
                P.hl(ay, ax, x, col); P.hl(y, ax, x, col)
                for v in range(min(ay, y), max(ay, y) + 1): P.hl(v, ax, ax, col); P.hl(v, x, x, col)
            T('d')
        elif z < .5: T('d'); old = P.copy(); T('{SPACE}'); P.hl(y, x, x, col)
        elif z < .65 and m != 8: T('f'); e.w(40); old = P.copy(); fill(P, x, y, col)
        elif z < .72 and old and ram > 200: T('u'); e.w(30); P, old = old, P
        elif z < .8: T('i'); col = P.get(x, y)
        else: T('.'); col = (col + 1) % nc
        go(r.randrange(-10, 11), r.randrange(-8, 9))
    e.shot('/tmp/paintest%d_%d.png' % (seed, m)); e.type('{F2}'); e.w(W); e.type('{ESC}'); e.w(30); idle(); todo.append((m, w, h, P, log))
    e.type('paint p%d.pic\n' % m); e.w(W); e.type('{F3}'); e.w(20 if ram > 200 else 600); e.type('q%d\n' % m, gap=8); e.w(W); e.type('{ESC}'); e.w(30); idle()
e.w(300); e.close()
for m, w, h, P, log in todo:
    f = got('p%d.pic' % m); g = got('q%d.pic' % m)
    if not f or f != g: bad.append('mode %d: it is not the same after reading it back (%s, %s)' % (m, f and len(f), g and len(g)))
    if f:
        q = load(f, m, w, h); D = [(x, y, P.get(x, y), q[y][x]) for y in range(h) for x in range(w) if P.get(x, y) != q[y][x]]
        if D: bad.append('mode %d: %d points of %dx%d are wrong: %s  %s' % (m, len(D), w, h, D[:4], ''.join(log)))
print('seed %d, %d KB: %s' % (seed, ram, '\n  '.join(bad) or 'ok')); shutil.rmtree(d) if not bad else print(d)
