#!/usr/bin/env python3
"""compose on the machine: random keys against a model; the PT3 is read by a parser of its own, then compose reads it back and must write the same file.
comptest.py SEED RAM"""
import sys, os, re, random, tempfile, shutil, subprocess
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test'); from ep import *
seed, ram = int(sys.argv[1]), int(sys.argv[2]); r = random.Random(seed)
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
d = tempfile.mkdtemp(); A = d + '/a.img'; subprocess.run(['mformat', '-C', '-i', A, '-f', '1440', '::'], check=True); subprocess.run(['mcopy', '-i', A, H + '/build/BASH.COM', '::'], check=True)
def got(n): q = subprocess.run(['mcopy', '-n', '-i', A, '::' + n, '-'], capture_output=True); return q.stdout if not q.returncode else None
e = Emu(d, ram, disk=A, fio=False); e.boot('bash.com', wait=2500, sym=sym); e.w(100); e.ready(sym['_ed_on'])
v8 = lambda n: e.speek(e.dseg, sym[n] & 0x3FFF, 1)[0]
def idle(n=8000):
    i = q = 0
    while i < n:
        e.w(3); i += 3; q = q + 1 if v8('_ed_on') == 1 and not v8('_keysw') else 0
        if q >= 3: return
    e.shot('/tmp/comptest.png'); sys.exit('seed %d: it hangs, /tmp/comptest.png' % seed)
def parse(b):
    delay, npos, loop = b[100], b[101], b[102]; order = [x // 3 for x in b[201:201 + npos]]; assert b[201 + npos] == 255
    t = b[103] | b[104] << 8; pats = []
    for p in range(max(order) + 1):
        rows = {}
        for c in range(3):
            a = b[t + p * 6 + c * 2] | b[t + p * 6 + c * 2 + 1] << 8; row = 0; sk = 1; s = o = 0; vol = None
            while b[a]:
                x = b[a]; a += 1
                if x == 0xB1: sk = b[a]; a += 1
                elif x > 0xD0: s = x - 0xD0
                elif 0xC0 < x < 0xD0: vol = x - 0xC0
                elif 0x40 <= x < 0x50: o = x - 0x40
                elif x in (0xD0, 0xC0) or 0x50 <= x < 0xB0:
                    if x == 0xC0: rows[row, c] = 'off'
                    elif x != 0xD0: rows[row, c] = (x - 0x50, s, vol, o)
                    row += sk
                else: raise ValueError(hex(x))
            rows['n', c] = row
        pats.append(rows)
    return delay, loop, order, pats
nk = 'zsxdcvgbhnjmq2w3er5t6y7u'; NP = 10 if ram < 200 else 24
pat = [{} for _ in range(NP)]; order = [0]; pos = row = ch = 0; oc, ins, vol, orn, step, rows, delay, loop = 3, 1, 15, 0, 1, 64, 6, 0; cop = None; undo = None
e.type('compose t.pt3\n'); e.w(150); idle()
ks = []
def k(s): ks.append(s)
def note(n): global row; pat[order[pos]][row, ch] = n
def snap_(): global undo; undo = (order[pos], dict(pat[order[pos]]))
def down():
    global row
    if step: row = (row + step) % rows
N = 260
for it in range(N):
    x = r.random(); P = order[pos]
    if x < .5: c = r.randrange(24); n = (oc - 1) * 12 + c; k(nk[c]); 
    if x < .5:
        if n < 96: snap_(); note((n, ins, vol, orn)); down()
    elif x < .54: k('a'); snap_(); note('off'); down()
    elif x < .58: k('{TAB}'); ch = (ch + 1) % 3
    elif x < .62: k('{UP}'); row = row - 1 if row else rows - 1
    elif x < .66: k('{RIGHT}'); ch = (ch + 1) % 3
    elif x < .70: k('i'); ins = ins % 12 + 1
    elif x < .73: k('o'); orn = (orn + 1) % 10
    elif x < .76: k('k'); vol = vol % 15 + 1
    elif x < .78: k('.'); oc = min(7, oc + 1)
    elif x < .80: k(','); oc = max(1, oc - 1)
    elif x < .82: k('4'); step = 0 if step == 8 else step * 2 if step else 1
    elif x < .85:
        k('f'); new = max(order) + 1
        order.insert(pos + 1, new if new < NP else 0); pos += 1; row = 0
        if loop >= pos: loop += 1
    elif x < .87:
        k('<'); pos = max(0, pos - 1)
    elif x < .89: k('8'); cop = dict(pat[P])
    elif x < .91:
        k('9')
        if cop is not None: snap_(); pat[P] = dict(cop)
    elif x < .93: k('{F6}'); loop = pos
    elif x < .95: k('{F3}'); delay = min(20, delay + 1)
    elif x < .97:
        k('+'); snap_()
        for q in range(rows):
            v = pat[P].get((q, ch))
            if v and v != 'off' and v[0] < 95: pat[P][q, ch] = (v[0] + 1,) + v[1:]
    elif x < .985:
        k('{F8}')
        if undo: q, o = undo; undo = (q, dict(pat[q])); pat[q] = o
    else: k('p'); order[pos] = (P + 1) % NP
for i in range(0, N, 10): e.type(''.join(s if s != '{' else s for s in ks[i:i + 10]), gap=12); idle()
e.type('{F2}'); e.w(60); idle(); e.shot('/tmp/comptest%d.png' % seed); e.type('{ESC}'); e.w(20); idle()
e.type('cp t.pt3 old.pt3\n'); e.w(100); idle()
e.type('compose t.pt3\n'); e.w(150); idle(); e.type('{F4}{F3}' if delay > 2 else '{F3}{F4}', gap=8); idle(); e.type('{F2}'); e.w(60); idle(); e.type('{ESC}'); e.w(20); idle()
e.type('play t.pt3\n'); e.w(200); e.type('{ESC}'); idle(); e.type('echo ok > ok.txt\n'); e.w(60); idle(); e.w(300); e.close(); bad = []
f = got('old.pt3'); g = parse(f)
if got('t.pt3') != f: bad.append('it is not the same after reading it back')
if not got('ok.txt'): bad.append('the shell does not answer')
if g[:3] != (delay, loop, [order.index(p) and 0 for p in ()] or g[2]): bad.append('speed or loop: %s, it should be %s' % (g[:2], (delay, loop)))
if len(g[2]) != len(order): bad.append('order %s, it should be like %s' % (g[2], order))
else:
    m = {}
    for p, q in zip(order, g[2]):
        if m.setdefault(p, q) != q: bad.append('order')
    for p, q in m.items():
        a = {x: y for x, y in pat[p].items() if y}; b = {x: y for x, y in g[3][q].items() if x[0] != 'n'}
        if a != b: bad.append('pattern %d: %s' % (p, [(x, a.get(x), b.get(x)) for x in sorted(set(a) | set(b)) if a.get(x) != b.get(x)][:4]))
        if any(g[3][q]['n', c] != rows for c in range(3)): bad.append('length of the pattern %d' % p)
print('seed %d, %d KB, %d bytes, %d positions: %s' % (seed, ram, len(f), len(order), '; '.join(bad) or 'ok')); shutil.rmtree(d) if not bad else print(d)
