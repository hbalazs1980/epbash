#!/usr/bin/env python3
"""Random file operations on two drives of the emulated Enterprise; afterwards the disks go through fatcheck.py and the files are compared with
what ./hostbash made of the same script.  fatfuzz.py seed count [ram] [mode]   mode: '' | stop (the STOP key comes at random moments) | full (small disks that run full)
| sd (two partitions of an SD card) | sd3 (FAT16 partitions, EXDOS 3.0)     SHOW=1 prints the script, KEEP=n runs only the first n operations
ZIPS=1: a third of the operations work on ZIP files (add, replace, delete); every ZIP must be whole at the end"""
import subprocess, sys, os, re, random, shutil, tempfile, zipfile, io
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, H + '/test')
import ep, fatcheck
from ep import Emu
S0, N = int(sys.argv[1]), int(sys.argv[2]); RAM = int(sys.argv[3]) if len(sys.argv) > 3 else 128; MODE = sys.argv[4] if len(sys.argv) > 4 else ''
sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(\S+)', open(H + '/build/bash.map').read(), re.M)}
sh = lambda *x: subprocess.run(x, check=True, stdout=subprocess.DEVNULL)
def gen(r):
    F = ['f%d.%s' % (i, r.choice(['txt', 'dat', 'c'])) for i in range(7)] + ['readme', 'LONGNAME.TXT'.lower()]
    D = ['d1', 'd2', 'd1/e1', 'd1/e2', 'd2/e3', 'd1/e1/g1']
    base = lambda: r.choice(['$A', '$B'])
    d = lambda: base() + r.choice(['', '', '/' + r.choice(D), '/' + r.choice(D)])
    f = lambda: d() + '/' + r.choice(F)
    n = lambda: r.choice([0, 1, 5, 90, 110, 400, 1300, 2500, 4000, 7000] if MODE != 'full' else [1, 90, 3000, 6000, 9000, 9000])
    big = lambda: 'seq %d' % n()
    L = ['mkdir -p $A/d1/e1/g1 $A/d1/e2 $A/d2/e3 $B/d1/e1/g1 $B/d1/e2 $B/d2/e3'] + ['%s > %s' % (big(), f()) for _ in range(6)]
    ZIPS = os.environ.get('ZIPS')
    def op():
        if ZIPS and r.randrange(3) == 0:
            z = '$A/z%d.zip' % r.randrange(2); k = r.randrange(6)
            if k < 3: return 'cd %s; zip -q %s%s %s' % (d(), r.choice(['', '', '-p k/l ', '-j ']), z, ' '.join(r.sample(F, r.randrange(1, 4))))
            if k == 3: return 'cd $B; zip -q %s %s' % (z, r.choice(D))
            return 'zip -dq %s %s' % (z, ' '.join(r.choice(F + ['k', "'d1/*'", "'*.c'", 'd2']) for _ in range(2)))
        k = r.randrange(34)
        if k < 5: return '%s > %s' % (big(), f())
        if k < 7: return '%s >> %s' % (big(), f())
        if k < 10: return 'cp %s %s' % (f(), r.choice([f, d])())
        if k < 12: return 'mv %s %s' % (f(), r.choice([f, d])())
        if k == 12: return 'cp -r %s %s' % (d(), base() + '/n%d' % r.randrange(3))
        if k == 13: return 'mv %s %s' % (base() + '/' + r.choice(D), base() + '/m%d' % r.randrange(3))
        if k < 17: return 'rm -f %s' % f()
        if k == 17: return 'rm -r %s' % (base() + '/' + r.choice(D + ['n0', 'n1', 'm0', 'm1']))
        if k == 18: return 'mkdir -p %s' % (base() + '/' + r.choice(D + ['n0/x', 'm1/y/z']))
        if k == 19: return 'rmdir %s' % (base() + '/' + r.choice(D))
        if k == 20: return "sed -i 's/1/%s/' %s" % (r.choice(['', 'abc', '1']), f())
        if k == 21: return 'x=%s; sort -r $x -o $x' % f()
        if k == 22: return '%s | cat | tee %s | cat > %s' % (big(), f(), f())
        if k == 23: return 'cat %s %s | sort | uniq | cat > %s' % (f(), f(), base() + '/s.tmp')
        if k == 24: return ': > %s' % f()
        if k == 25: return 'cd %s; for i in 1 2 3 4 5 6 7 8 9; do echo $i > q$i; done; rm q[2-7]' % d()
        if k == 26: return 'cd %s; zip -fq $A/z%d.zip %s' % (d(), r.randrange(2), ' '.join(r.sample(F, 3)))
        if k == 27: return 'mkdir -p $B/u; unzip -qo $A/z%d.zip -d $B/u' % r.randrange(2)
        if k == 28: return 'cp %s/* %s' % (d(), d())
        if k == 29: return 'T %s' % f()
        if k == 30: return 'cd %s; split -l %d %s sp; rm -f sp?[c-z]*' % (d(), r.choice([50, 300]), r.choice(F))
        if k == 31: return 'mkdir -p $B/sy; sync -q %s/%s $B/sy' % ('$A', r.choice(['d1', 'd2']))
        if k == 32: return '{ echo a; %s | cat; echo b; } > %s; echo c >> %s' % (big(), f(), f())
        if MODE in ('stop', 'full'):            # the same file twice: Linux does it differently, but the disk must stay whole
            x = f(); return 'exec 3> %s; seq 90 >&3; %s; seq 400 >&3; exec 3>&-' % (x, r.choice(['seq 9 > ' + x, 'seq 9 >> ' + x, 'rm ' + x, 'mv %s %s' % (x, f()), 'rm -r $A/d1 $B/d1', 'cp %s %s' % (f(), x), 'mv $A/d1 $A/m0', 'mv $B/d1 $B/d2']))
        return 'exec 3> %s; echo x >&3; %s > %s; seq 30 >&3; exec 3>&-' % (d() + '/ex.txt', big(), f())
    return L + ['cd $A; ' + op() for _ in range(r.randrange(14, 30))]
def zipc(b):                                          # what is in a ZIP; None: it is broken
    try:
        z = zipfile.ZipFile(io.BytesIO(b)); return sorted((n.lower(), z.read(n)) for n in z.namelist())
    except Exception: return None
def tree(p):
    r = {}
    for b, ds, fs in os.walk(p):
        for x in fs: r[os.path.join(b, x)[len(p):].lower()] = open(os.path.join(b, x), 'rb').read()
    return r, {os.path.join(b, x)[len(p):].lower() for b, ds, fs in os.walk(p) for x in ds}
def one(seed):
    r = random.Random(seed); L = gen(r); K = os.environ.get('KEEP'); L = L[:int(K)] if K else L
    if os.environ.get('SHOW'): print('\n'.join(L))
    d = tempfile.mkdtemp(); body = '\n'.join(L) + '\ncd $A\n'
    h = d + '/h'; os.makedirs(h + '/a/w'); os.makedirs(h + '/b/w')
    open(d + '/h.sh', 'w').write('A=%s/a/w; B=%s/b/w; T() { rm -f "$@"; }\n' % (h, h) + body)
    if MODE not in ('stop', 'full'): subprocess.run([H + '/hostbash', d + '/h.sh'], cwd=h, capture_output=True, stdin=subprocess.DEVNULL, timeout=60)
    sd = MODE[:2] == 'sd'; big = MODE == 'sd3'; os.mkdir(d + '/x'); a, b = ('f:', 'g:') if sd else ('a:', 'b:')
    open(d + '/x/t.sh', 'w').write('mkdir %s/w %s/w; A=%s/w; B=%s/w; T() { trash "$@"; }\n' % (a, b, a, b) + body + 'trash -l\n')
    shutil.copy(H + '/build/BASH.COM', d + '/x')
    if sd: open(d + '/x/EXDOS.INI', 'w').write('LOAD BASH.COM\r\n')
    A, B = d + '/a.img', d + '/b.img'
    if sd:
        z = (100, 40) if big else (31.7, 31.7)      # sd3: FAT16 with EXDOS 3.0 (EP_FLASH, see ephx.cpp)
        subprocess.run([sys.executable, H + '/test/mksd.py', A, 'UTIL:%s:%s' % (z[0], d + '/x'), 'GAMES:%s:%s' % (z[1], d + '/x')], check=True, capture_output=True)
        ep.EPHX = '/root/w/ephx3' if big else '/root/w/ephx_sd'; os.environ['EP_SD'] = A; parts = [(A, 2048 * 512), (A, (2048 + int(z[0] * 2048)) * 512)]; disk = None
        if big: os.environ.setdefault('EP_FLASH', '/root/w/roms/ex3.rom')
    else:
        for i in (A, B): sh('mformat', '-C', '-i', i, '-f', '720' if MODE == 'full' and i == B else '1440', '::')
        sh('mcopy', '-i', A, d + '/x/BASH.COM', d + '/x/t.sh', '::');
        if MODE == 'full':                        # some room only, and little of it in the root of B
            keep = {}
            for i, z in ((A, 1412 - os.path.getsize(H + '/build/BASH.COM') // 1024), (B, 700)): k = r.randrange(20, 160); keep[i] = r.randbytes((z - k) * 1024); open(d + '/fill', 'wb').write(keep[i]); sh('mcopy', '-i', i, d + '/fill', '::')
        os.environ['EP_DISKB'] = B; parts = [(A, 0), (B, 0)]; disk = A
    e = Emu(d, RAM, disk=disk, fio=False)
    if sd: e.w(1500); e.key(0x46); e.w(300)
    else: e.boot('bash.com', wait=2500 if RAM < 200 else 3500, sym=sym)
    e.w(200); D = sym['_dseg']; e.dseg = e.peek(D)[0]; msg = ''
    if not e.ready(sym['_ed_on']): msg = 'no prompt'
    if sd: e.type('f:\n'); e.ready(sym['_ed_on'])
    if MODE == 'stop':
        for _ in range(4):
            e.type('sh /t.sh >/o.txt 2>&1\n'); e.w(r.randrange(50, 2500)); e.key(0x38, hold=6); e.ready(sym['_ed_on'], 900) or e.key(0x38, hold=6)
            if not e.ready(sym['_ed_on'], 900): msg = 'no prompt after STOP'; break
    else:
        e.type('sh /t.sh >/o.txt 2>&1\n'); q = t = 0
        while t < 90000 and q < 5: e.w(20); t += 20; q = q + 1 if e.speek(e.dseg, sym['_ed_on'] & 0x3FFF, 1) == [1] else 0
        if q < 5: msg = 'not ready'
    e.shot(d + '/end.png'); e.close()
    bad = [msg] if msg else []; o = b''
    nf = 0
    for (im, off), side in zip(parts, 'ab'):
        p, fl, ds = fatcheck.check(im, off); nf += len(fl); bad += [side + ': ' + x for x in p]
        if side == 'a': o = fl.get('/o.txt', b'')
        if MODE == 'full' and fl.get('/fill') != keep[im]: bad.append(side + ': another file was damaged')
        if os.environ.get('ZIPS'):
            for k, v in fl.items():                             # (without the ZIP itself its new copy has to be whole)
                if k.endswith('.zip') and zipc(v) is None or re.search(r'/zip\d\.tmp$', k) and (MODE != 'stop' or zipc(v) is None and not any(x.endswith('.zip') for x in fl)): bad.append('%s: %s: %d bytes, not a whole ZIP' % (side, k, len(v)))
        if MODE in ('stop', 'full') or msg: continue
        w = lambda z: {k[2:]: v for k, v in z.items() if k.startswith('/w/')}
        g, gd = w(fl), {k[2:] for k in ds if k.startswith('/w/')}; hf, hd = tree(h + '/' + side + '/w')
        for k in sorted(set(g) | set(hf)):
            if k.endswith('.zip') and k in g and k in hf and zipc(g[k]) == zipc(hf[k]): continue            # (the times are different)
            if g.get(k) != hf.get(k): bad.append('%s: %s: %s bytes, should be %s' % (side, k, len(g[k]) if k in g else 'no file', len(hf[k]) if k in hf else 'no file'))
        for k in sorted(gd ^ hd): bad.append('%s: directory %s only %s' % (side, k, 'here' if k in gd else 'in the model'))
    full = b'full' in o or b'space' in o
    if full and MODE != 'full': bad = [x for x in bad if 'should be' not in x and 'only ' not in x]
    print('seed %d %s %d operations, %d files%s %s' % (seed, MODE, len(L), nf, ' (disk full)' if full else '', 'ok' if not bad else 'BAD %s\n  %s' % (d, '\n  '.join(bad[:12]))), flush=True)
    if bad: open(d + '/o.txt', 'wb').write(o)
    else: shutil.rmtree(d)
    return bool(bad)
n = sum(one(s) for s in range(S0, S0 + N)); print('%d scripts, %d bad' % (N, n))
