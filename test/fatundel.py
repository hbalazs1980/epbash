#!/usr/bin/env python3
"""undelete under the real EXDOS: random files are written and deleted, brought back on the same disk and on another one. Afterwards the disks go through
fatcheck.py, every living file must be as it was, and what came back as "good" must have its old content.  fatundel.py SEED N RAM [sd]"""
import subprocess, sys, os, re, random, shutil, tempfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
import fatcheck
from ep import Emu
S0, N, RAM = (int(x) for x in sys.argv[1:4]); SD = len(sys.argv) > 4
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
sh = lambda *x: subprocess.run(x, check=True, stdout=subprocess.DEVNULL)
def one(seed):
    r = random.Random(seed); d = tempfile.mkdtemp(); A, B = d + '/a.img', d + '/b.img'
    os.makedirs(d + '/t/W/D1'); src = {}
    for k in range(10):
        c = r.randbytes(r.choice([0, 1, 511, 1024, 5000, 9000, 16384, 20000, 33000] + ([200000] if SD else []))); src['F%d.BIN' % k] = c; open(d + '/t/F%d.BIN' % k, 'wb').write(c)
    L = ['cd %s' % ('g:/' if SD else 'b:/')]; live = {}; dead = []; T = 'f:/' if SD else 'a:/'; dirs = ['', 'd1/', 'd2/']; L += ['mkdir d1 d2']; no = 0
    def cp():
        nonlocal no
        s = r.choice(list(src)); q = r.choice(dirs) + 'x%02d.bin' % no; no += 1; L.append('cp %s%s %s' % (T, s.lower(), q)); live[q] = src[s]
    for _ in range(r.randrange(8, 16)): cp()
    for _ in range(r.randrange(2, 12)):
        if r.random() < .5 and live:
            q = r.choice(list(live)); L.append('rm ' + q); dead.append((q, live.pop(q)))
        else: cp()
    for q in r.sample(list(live), min(len(live), r.randrange(3, 7))): L.append('rm ' + q); dead.append((q, live.pop(q)))
    L.append('undelete -a; mkdir %sback' % T); r.shuffle(dead)
    for i, (q, c) in enumerate(dead):
        if i % 3 == 2: L.append('echo "@%d"; undelete -o %sback %s 2>&1' % (i, T, q))
        else: L.append('echo "@%d"; undelete %s 2>&1' % (i, q))
    L.append('check -f %s; check -f %s; sync /dev/null 2>/dev/null; echo END' % (('f:', 'g:') if SD else ('a:', 'b:')))
    open(d + '/t/T.SH', 'w', newline='').write('\r\n'.join(L) + '\r\n')
    if SD:
        os.makedirs(d + '/u'); shutil.copy(H + '/build/BASH.COM', d + '/u'); shutil.copy(H + '/build/BASH.MAN', d + '/u'); os.rename(d + '/t/W', d + '/W'); open(d + '/u/EXDOS.INI', 'w', newline='').write('LOAD BASH.COM\r\n')
        for f in os.listdir(d + '/t'): shutil.copy(d + '/t/' + f, d + '/u')
        sh('python3', H + '/test/mksd.py', d + '/sd.img', 'UTIL:%d:%s/u' % (r.choice([8, 31]), d), 'WORK:%s' % r.choice(['6', '15', '31'])); os.environ['EP_SD'] = d + '/sd.img'
        os.environ['EPHX'] = '/root/w/ephx_sd'; import ep; ep.EPHX = '/root/w/ephx_sd'; e = Emu(d, RAM, fio=False); e.w(1500); e.key(0x46); e.w(500); e.dseg = e.peek(sym['_dseg'])[0]
        # (the first partition is F:, the script works on G:)
    else:
        sh('mformat', '-C', '-i', A, '-f', '1440', '::'); sh('mformat', '-C', '-i', B, '-f', r.choice(['720', '1440']), '::'); sh('mcopy', '-i', A, H + '/build/BASH.COM', *[d + '/t/' + f for f in sorted(os.listdir(d + '/t')) if f != 'W'], '::')
        os.environ['EP_DISKB'] = B; e = Emu(d, RAM, disk=A, fio=False); e.boot('bash.com', wait=2500 if RAM < 200 else 3500, sym=sym); e.w(200)
    e.ready(sym['_ed_on']); e.type('bash %st.sh > %sout.txt\n' % (T if not SD else 'f:/', T if not SD else 'f:/')); n = q = 0
    while n < 90000 and q < 8: e.w(20); n += 20; q = q + 1 if e.speek(e.dseg, sym['_ed_on'] & 0x3FFF, 1) == [1] else 0
    e.shot(d + '/end.png'); e.w(300); e.close(); bad = []
    if SD:
        import struct
        pt = open(d + '/sd.img', 'rb').read(512); o = [struct.unpack('<I', pt[446 + 16 * i + 8:446 + 16 * i + 12])[0] * 512 for i in range(2)]; ck = [fatcheck.check(d + '/sd.img', x) for x in o]
    else: ck = [fatcheck.check(A), fatcheck.check(B)]
    for (p, _, _), s in zip(ck, 'ab'): bad += [s + ': ' + x for x in p]
    fa, fb = ck[0][1], ck[1][1]; out = fa.get('/out.txt', b'').decode('latin1').replace('\r', ''); st = [0, 0, 0]
    if not out.endswith('END\n'): bad.append('the script did not end')
    for q, c in live.items():
        if fb.get('/' + q) != c: bad.append('living file: ' + q)
    for i, (q, c) in enumerate(dead):
        m = re.search(r'@%d\n(.*)' % i, out); t = m.group(1) if m else '-'; g = fa.get('/back/' + q.split('/')[-1]) if i % 3 == 2 else fb.get('/' + q)
        if 'overwritten' in t or 'lost' in t or 'no such deleted' in t: st[1] += 1
        elif g == c: st[0] += 1
        elif 'enough memory to hold' in t and i % 3 != 2 and len(c) > {128: 7168, 256: 65536}.get(RAM, 1 << 30): st[1] += 1
        elif 'between' in t: st[2] += 1
        elif g is not None and len(g) == len(c): st[2] += 1; print('  (seed %d: %s came back with other data)' % (seed, q))
        else: bad.append('%s: %s' % (q, t))
    print('seed %d: %d came back, %d lost, %d doubtful %s' % (seed, *st, 'ok' if not bad else 'BAD %s\n  %s' % (d, '\n  '.join(bad[:10]))), flush=True)
    if not bad and not os.environ.get('KEEP'): shutil.rmtree(d)
    elif not bad: print(d)
    return bool(bad)
n = sum(one(s) for s in range(S0, S0 + N)); print('%d runs, %d bad' % (N, n))
