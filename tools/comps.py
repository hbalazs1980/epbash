#!/usr/bin/env python3
"""build/comps.inc: the versions of EPVI, EPZ80 and EPBA in kiadas/. The shell tells at its start if those on the card are older (comps() in src/start.c)"""
import os, re; os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
t = ''
for n in ('EPVI', 'EPZ80', 'EPBA'):
    p = 'kiadas/%s.COM' % n
    if not os.path.exists(p): continue
    m = re.search(rb'(\d+\.\d+(?:\.\d+)?)  build (\d+)  git', open(p, 'rb').read())
    if m: t += '  { "%s", "%s", %d, %d },\n' % (n.lower(), m[1].decode(), int(m[2]), m.start())
os.makedirs('build', exist_ok=True); o = 'build/comps.inc'
if not os.path.exists(o) or open(o).read() != t: open(o, 'w').write(t)
