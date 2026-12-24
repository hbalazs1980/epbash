#!/usr/bin/env python3
"""zip changes a ZIP: random add, replace, delete; also ZIPs of Python (long names, sizes behind the data, comments, extra fields). Everything is compared with a model and with zipfile.
zipfuzz.py SEED ..."""
import random, subprocess as S, sys, os, shutil, tempfile, zipfile, io
B = os.path.abspath(os.path.dirname(__file__) + '/../hostbash')
class NoSeek(io.RawIOBase):               # so that zipfile writes the sizes behind the data
    def __init__(s, f): s.f = f
    def writable(s): return True
    def write(s, b): return s.f.write(b)
def run(seed):
    r = random.Random(seed); w = tempfile.mkdtemp(); os.chdir(w); model = {}
    def data(): return r.choice([lambda n: r.randbytes(n), lambda n: (b'%d egy ketto harom\n' % r.randrange(99) * (n // 10 + 1))[:n]])(r.choice([0, 1, 3, 4, 100, r.randint(0, 9000), r.randint(0, 60000)]))
    def ep(*a): return S.run([B, '-c', ' '.join(a)], stdout=S.PIPE, stderr=S.STDOUT, text=True)
    if r.random() < .6:
        f = open('t.zip', 'wb'); ns = r.random() < .5
        with zipfile.ZipFile(NoSeek(f) if ns else f, 'w') as z:
            for i in range(r.randrange(1, 12)):
                n = r.choice(['long name %d.text', 'dir/sub/F%d.TXT', 'f%d.txt', 'd1/f%d.txt', 'aaaaaaaaaaaa%d.b']) % r.randrange(20)
                if n in model or n.lower() in [k.lower() for k in model]: continue
                zi = zipfile.ZipInfo(n, (2020, 1, 2, 3, 4, 6)); zi.compress_type = r.choice([0, 8]); zi.extra = r.choice([b'', b'\xfe\xca\x04\x00abcd']); zi.external_attr = 0o644 << 16; model[n] = data(); z.writestr(zi, model[n])
            if r.random() < .3: z.writestr('empty/', b''); model['empty/'] = b''
        f.close()
    log = []
    for k in range(r.randrange(3, 12)):
        x = r.random(); old = open('t.zip', 'rb').read() if os.path.exists('t.zip') else None
        if x < .65 or not model:
            fs = {}; pre = r.choice(['', '', 'd1', 'dir/sub', 'uj'])
            for i in range(r.randrange(1, 5)): n = r.choice(['f%d.txt', 'g%d.bin']) % r.randrange(20); fs[n] = data(); open(n, 'wb').write(fs[n])
            if r.random() < .2:
                os.makedirs('x/y', exist_ok=True); open('x/y/k.txt', 'wb').write(b'k%d' % k); names = list(fs) + ['x']; ex = {'x/': b'', 'x/y/': b'', 'x/y/k.txt': b'k%d' % k}
            else: names = list(fs); ex = {}
            log.append(['zip', '-q', *(['-p', pre] if pre else []), 't.zip', *names]); o = ep(*log[-1]); 
            for n in fs: os.remove(n)
            shutil.rmtree('x', ignore_errors=True); new = {(pre + '/' if pre else '') + n: d for n, d in {**fs, **ex}.items()}
            if o.returncode or o.stdout: print(seed, log[-1], o.returncode, o.stdout); return 1
            low = {n.lower() for n in new}; model = {n: d for n, d in model.items() if n.lower() not in low}; model.update(new)
        elif x < .9:
            n = r.choice(list(model)); 
            if ' ' in n or len(n) > 12: continue
            c = n.rstrip('/'); log.append(['zip', '-dq', 't.zip', c]); o = ep(*log[-1])
            if o.returncode or o.stdout: print(seed, log[-1], o.returncode, o.stdout); return 1
            z = c.lower() + '/'; model = {m: d for m, d in model.items() if m.lower() != c.lower() and not m.lower().startswith(z)}
        elif x < .95:
            o = ep('zip', '-dq', 't.zip', 'nincs.x'); 
            if o.returncode != 12 or open('t.zip', 'rb').read() != old: print(seed, 'nincs', o.returncode); return 1
        elif old:                              # damaged: must be refused, not changed
            b = bytearray(old); i = b.find(b'PK\1\2')
            if i < 0: continue
            b[i] = 0; open('t.zip', 'wb').write(b); open('q.txt', 'w').write('q'); o = ep('zip -q t.zip q.txt')
            if not o.returncode or open('t.zip', 'rb').read() != b: print(seed, 'damaged', o.returncode, o.stdout); return 1
            open('t.zip', 'wb').write(old); os.remove('q.txt')
        if [f for f in os.listdir('.') if f != 't.zip']: print(seed, 'left behind', os.listdir('.')); return 1
        z = zipfile.ZipFile('t.zip'); got = {n: z.read(n) for n in z.namelist()}
        if len(z.namelist()) != len(set(z.namelist())) or got != model or z.testzip(): print(seed, log[-1], 'DIFF', set(got) ^ set(model), [n for n in got if got[n] != model.get(n)]); return 1
        z.close()
        if shutil.which('unzip') and S.run(['unzip', '-tq', 't.zip'], stdout=S.PIPE, stderr=S.STDOUT).returncode > (1 if not model else 0): print(seed, 'unzip -t'); return 1
        o = ep('unzip -t t.zip')
        if model and o.returncode: print(seed, 'own unzip', o.stdout[-300:]); return 1
    os.chdir('/'); shutil.rmtree(w); return 0
bad = sum(run(int(s)) for s in sys.argv[1:]); print('bad', bad); sys.exit(bad > 0)
