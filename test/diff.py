#!/usr/bin/env python3
"""The same snippets in the real bash and in the host build: compare output and status."""
import subprocess, sys, os, tempfile, shutil
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
bad = n = 0
for fn in sys.argv[1:]:
    for i, c in enumerate(open(fn).read().split('\n###\n')):
        r = []
        for sh in (['bash', '-O', 'lastpipe'], [H + '/hostbash', '--leak']):
            d = tempfile.mkdtemp(); open(d + '/T.sh', 'w').write(c + '\n')
            w = d + '/w'; os.mkdir(w)
            for f in os.listdir(H + '/test/files'):
                if f[:2] != 't.' or f in c: shutil.copy(H + '/test/files/' + f, w)
            try: p = subprocess.run(sh + ['../T.sh'], cwd=w, capture_output=True, timeout=20, env={'PATH': '/usr/bin:/bin', 'HOME': '/root', 'LC_ALL': 'C'}, stdin=subprocess.DEVNULL); r.append((p.stdout, p.returncode, p.stderr))
            except subprocess.TimeoutExpired: r.append((b'TIMEOUT', 99, b''))
            shutil.rmtree(d)
        n += 1
        if r[0][:2] != r[1][:2]:
            bad += 1
            print('=== %s #%d\n%s\n--- bash %d\n%s--- ours %d\n%s%s' % (os.path.basename(fn), i + 1, c, r[0][1], r[0][0].decode('latin1'), r[1][1], r[1][0].decode('latin1'), r[1][2].decode('latin1')[:1500]))
print('%d cases, %d differ' % (n, bad))
