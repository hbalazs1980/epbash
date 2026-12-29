#!/usr/bin/env python3
"""verziok.txt (the newest EPVI, EPZ80, EPBA and EPINFO) -> build/comps.inc: the shell tells at its start if those on the card are older (comps() in src/start.c).
A newer program in kiadas/ corrects its line in verziok.txt. comps.py FILE: does this BASH.COM know what is in verziok.txt?"""
import os, re, sys; os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
F = 'verziok.txt'; NAMES = ('epvi', 'epz80', 'epba', 'epinfo')
lines = open(F, encoding='utf-8').read().splitlines() if os.path.exists(F) else []
known = {}; bad = []
for i, l in enumerate(lines):
    if not l.strip() or l.lstrip()[0] == '#': continue
    m = re.fullmatch(r'\s*(\w+)\s+(\d+(?:\.\d+)*)\s+(?:build\s+)?(\d+)\s*(?:#.*)?', l, re.I)
    if not m or m[1].lower() not in NAMES or len(m[2]) > 7 or not 0 < int(m[3]) < 65536: bad.append('%s, %d. sor: "%s"  (igy jo: epvi 1.20.5 93)' % (F, i + 1, l)); continue
    known[m[1].lower()] = [m[2], int(m[3]), i]
if bad: sys.exit('\n'.join(bad))
at = {}; new = 0
for n in NAMES:                         # what is in kiadas/
    p = next((q for q in ('kiadas/%s.com' % n, 'kiadas/%s.COM' % n.upper()) if os.path.exists(q)), 0)
    m = p and re.search(rb'(\d+\.\d+(?:\.\d+)?)  build (\d+)  git', open(p, 'rb').read())
    if not m: continue
    at[n] = m.start(); v, b = m[1].decode(), int(m[2]); k = known.get(n)
    if k and k[1] > b: print('== FIGYELEM: a %s szerint van %s %s (build %d), a kiadas/ mappaban meg a %s (build %d) van.' % (F, n, k[0], k[1], v, b))
    if k and (k[1] > b or k[:2] == [v, b]): continue
    t = '%s %s %d' % (n, v, b); print('== %s: %s' % (F, t)); new = 1
    if k: lines[k[2]] = t; known[n] = [v, b, k[2]]
    else: lines.append(t); known[n] = [v, b, len(lines) - 1]
if new: open(F, 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
if len(sys.argv) > 1:
    d = open(sys.argv[1], 'rb').read()
    for n in known:
        v, b, _ = known[n]
        if n.encode().ljust(8, b'\0') + v.encode().ljust(8, b'\0') + b.to_bytes(2, 'little') not in d:
            print('== FIGYELEM: a kesz BASH.COM meg nem tud errol: %s %s. Forditas is kell hozza: ./release.sh' % (n, v))
    sys.exit()
t = ''.join('  { "%s", "%s", %d, %d },\n' % (n, *known[n][:2], at.get(n, 0)) for n in NAMES if n in known)
os.makedirs('build', exist_ok=True); o = 'build/comps.inc'
if not os.path.exists(o) or open(o).read() != t: open(o, 'w').write(t)
